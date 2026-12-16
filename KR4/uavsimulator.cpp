#include "uavsimulator.h"
#include <QRandomGenerator>
#include <algorithm>

UavSimulator::UavSimulator(quint8 id, QObject* parent) : QObject(parent), m_id(id)
{
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &UavSimulator::tick);
    connect(&m_link, &MavlinkManager::datagramReceived, this, &UavSimulator::onCommand);
    connect(&m_link, &MavlinkManager::message, this, &UavSimulator::message);
}
bool UavSimulator::start(quint16 destination, quint16 port)
{
    if (!m_link.start(port)) return false;
    m_destination = destination;
    m_timer.start(100);
    return true;
}
void UavSimulator::stop()
{
    m_timer.stop();
    m_link.stop();
}
void UavSimulator::tick()
{
    TelemetryPacket packet;
    packet.sysid = m_id;
    packet.seq = m_seq++;
    if (m_skip) {
        --m_skip;
        return;
    }
    m_altitude += std::clamp(m_target - m_altitude, -1.0, 1.0);
    const double noise = QRandomGenerator::global()->generateDouble() * 2 - 1;
    packet.altitudeMm = qRound(std::clamp(m_altitude + noise, 0.0, 5000.0) * 1000);
    packet.trueAltitudeMm = qRound(m_altitude * 1000);
    if (m_invalid) {
        packet.latitudeE7 = INT32_MAX;
        --m_invalid;
    }
    if (m_jump) packet.altitudeMm = packet.trueAltitudeMm = 800000;
    if (m_fault) packet.msgid = SensorFault;
    auto data = PacketParser::pack(packet);
    if (m_corrupt) data[7] = char(~data.at(7));
    m_jump = m_corrupt = m_fault = false;
    m_link.send(data, m_destination);
}
void UavSimulator::onCommand(const QByteArray& data, quint16 port)
{
    TelemetryPacket packet;
    if (port != m_destination || !PacketParser::parse(data, packet).isEmpty() || packet.sysid != m_id) return;
    if (packet.msgid == Land) {
        m_target = 0;
        return;
    }
    if (packet.msgid != Takeoff || packet.altitudeMm <= 0 || packet.altitudeMm > 5000000) return;
    if (QRandomGenerator::global()->generateDouble() >= m_probability) return;
    m_target = packet.altitudeMm / 1000.0;
    packet.msgid = CommandAck;
    m_link.send(PacketParser::pack(packet), m_destination);
}
