#include "safegroundstation.h"
#include <QDebug>
#include <cmath>

SafeGroundStation::SafeGroundStation(QObject* parent) : QObject(parent)
{
    connect(&m_link, &MavlinkManager::datagramReceived, this, &SafeGroundStation::receive);
    connect(&m_link, &MavlinkManager::message, this, &SafeGroundStation::message);
    connect(this, &SafeGroundStation::message, this, [](const QString& text) { qDebug().noquote() << text; });
    for (int id = 1; id <= 3; ++id) setup(id);
}
void SafeGroundStation::setup(quint8 id)
{
    auto* s = new SourceState(this);
    m_sources.insert(id, s);
    auto log = [this, id](const QString& text) { emit message(QString("БПЛА %1 • %2").arg(id).arg(text)); };
    connect(&s->flight, &FlightStateMachine::message, this, log);
    connect(&s->validator, &TelemetryValidator::message, this, log);
    connect(&s->telemetry, &TelemetryModel::stepResult, this, log);
    connect(&s->validator, &TelemetryValidator::quarantineStarted, &s->monitor, &LinkMonitor::reset);
    connect(&s->monitor, &LinkMonitor::linkStateChanged, this, [s, log](LinkState state) {
        if (state != LinkState::Normal && s->tracker.pending()) {
            s->tracker.cancel();
            log("Ожидание ACK отменено из-за потери связи");
        }
        switch (state) {
        case LinkState::Normal: log("Связь восстановлена"); break;
        case LinkState::Degraded: log("Degraded — требуется подтверждение"); break;
        case LinkState::Lost: log("Lost — команды заблокированы"); break;
        case LinkState::Recovering: log("Recovering — проверка свежести данных"); break;
        }
    });
    connect(&s->tracker, &CommandTracker::sendTakeoff, this,
            [this, id, s, log](quint16 seq, double altitude, int attempt) {
        s->monitor.check();
        if (!s->monitor.isLinkOk() || s->flight.mode() != FlightMode::Armed) return;
        TelemetryPacket packet;
        packet.sysid = id;
        packet.msgid = Takeoff;
        packet.seq = seq;
        packet.altitudeMm = qRound(altitude * 1000);
        m_link.send(PacketParser::pack(packet), s->port);
        log(QString("TAKEOFF, попытка %1").arg(attempt));
    });
    connect(&s->tracker, &CommandTracker::accepted, this, [s, log](double altitude) {
        log("COMMAND_ACK: ACCEPTED");
        s->target = altitude;
        s->flight.requestTransition(FlightMode::Takeoff);
    });
    connect(&s->tracker, &CommandTracker::timedOut, this, [log] { log("Подтверждение не получено"); });
}
void SafeGroundStation::receive(const QByteArray& data, quint16 port)
{
    TelemetryPacket packet;
    const QString error = PacketParser::parse(data, packet);
    if (!error.isEmpty()) {
        ++m_corrupted;
        emit message(error);
        return;
    }
    auto& s = source(packet.sysid);
    if (s.validator.blocked()) return;
    if (packet.msgid == CommandAck) {
        s.monitor.check();
        if (port == s.port && s.monitor.isLinkOk() && packet.altitudeMm > 0 && packet.altitudeMm <= 5000000)
            s.tracker.acknowledge(packet.seq);
        return;
    }
    if (packet.msgid != Position && packet.msgid != SensorFault) return;
    s.monitor.check();
    const bool fresh = !s.port || s.monitor.state() == LinkState::Lost;
    if (!fresh && port != s.port) return;
    const quint16 delta = packet.seq - s.lastSeq;
    if (!fresh && (!delta || delta >= 32768)) return;
    if (!fresh && delta > 1) {
        s.lost += delta - 1;
        emit message(QString("БПЛА %1 • seq %2 → %3, потеряно %4").arg(packet.sysid)
                     .arg(s.lastSeq).arg(packet.seq).arg(s.lost));
    }
    s.lastSeq = packet.seq;
    const int ticks = fresh ? 1 : quint16(packet.seq - s.lastValid);
    if (!s.validator.validate(packet, ticks)) return;
    if (fresh) {
        emit message(QString("БПЛА %1 • 127.0.0.1:%2").arg(packet.sysid).arg(port));
        s.telemetry.reset();
    }
    s.port = port;
    s.lastValid = packet.seq;
    ++s.received;
    s.monitor.onPacketReceived();
    s.telemetry.update(packet.altitudeMm / 1000.0, packet.trueAltitudeMm / 1000.0, ticks * 0.1);
    if (packet.msgid == SensorFault) {
        s.tracker.cancel();
        s.flight.requestTransition(FlightMode::Fault);
    } else if (s.flight.mode() == FlightMode::Takeoff && std::abs(s.telemetry.filtered() - s.target) < 1) {
        s.flight.requestTransition(FlightMode::Cruise);
    } else if (s.flight.mode() == FlightMode::Land && packet.trueAltitudeMm == 0) {
        s.flight.requestTransition(FlightMode::Idle);
    }
}
void SafeGroundStation::request(quint8 id, FlightMode mode, double altitude, bool confirmed)
{
    auto& s = source(id);
    s.monitor.check();
    const auto link = s.monitor.state();
    if (link == LinkState::Lost || link == LinkState::Recovering || s.tracker.pending()) {
        emit message("Команда заблокирована: нет устойчивой связи или ожидается ACK");
        return;
    }
    if (!FlightStateMachine::allowed(s.flight.mode(), mode)) {
        s.flight.requestTransition(mode);
        return;
    }
    if (mode == FlightMode::Takeoff) {
        if (link != LinkState::Normal || !std::isfinite(altitude) || altitude <= s.telemetry.reference() || altitude > 5000) {
            emit message("Для взлёта нужны связь Normal и цель выше текущей высоты, до 5000 м");
            return;
        }
        s.tracker.start(altitude);
        return;
    }
    if (link == LinkState::Degraded && !confirmed) {
        emit confirmationRequired(id, mode);
        return;
    }
    if (s.flight.requestTransition(mode) && mode == FlightMode::Land) {
        TelemetryPacket packet;
        packet.msgid = Land;
        packet.sysid = id;
        m_link.send(PacketParser::pack(packet), s.port);
    }
}
