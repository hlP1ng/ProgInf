#include "safegroundstation.h"
#include "uavsimulator.h"
#include <QtTest>

class StationTests : public QObject {
    Q_OBJECT
private slots:
    void parser()
    {
        QCOMPARE(PacketParser::crc("123456789"), quint16(0x29b1));
        TelemetryPacket packet;
        const auto data = PacketParser::pack(packet);
        QVERIFY(PacketParser::parse(data, packet).isEmpty());
        QVERIFY(!PacketParser::parse(data.left(20), packet).isEmpty());
        for (int i : {0, 1, 2, 8, 24}) {
            auto damaged = data;
            damaged[i] = char(~data.at(i));
            QVERIFY(!PacketParser::parse(damaged, packet).isEmpty());
        }
    }
    void sequenceAndValidation()
    {
        SafeGroundStation station;
        MavlinkManager sender;
        QVERIFY(station.start(0));
        QVERIFY(sender.start(0));
        auto& s = station.source(1);
        QCOMPARE(s.monitor.state(), LinkState::Lost);
        QCOMPARE(s.flight.mode(), FlightMode::Idle);
        TelemetryPacket packet;
        packet.seq = 65533;
        packet.altitudeMm = packet.trueAltitudeMm = 0;
        auto send = [&] { sender.send(PacketParser::pack(packet), station.port()); };
        send();
        packet.seq = 3;
        send();
        send();
        QTRY_COMPARE(s.received, 2u);
        QCOMPARE(s.lost, 5u);
        auto damaged = PacketParser::pack(packet);
        damaged[10] = 0;
        sender.send(damaged, station.port());
        QTRY_COMPARE(station.corrupted(), 1u);
        QCOMPARE(s.received, 2u);
        packet.seq++;
        packet.trueAltitudeMm = packet.altitudeMm = 800000;
        send();
        QSignalSpy rejected(&s.validator, &TelemetryValidator::message);
        QTRY_COMPARE(rejected.count(), 1);
        QCOMPARE(s.telemetry.reference(), 0.0);
        packet.trueAltitudeMm = packet.altitudeMm = 0;
        ++packet.seq;
        send();
        QTRY_COMPARE(s.received, 3u);
        packet.latitudeE7 = INT32_MAX;
        for (int i = 0; i < 3; ++i) {
            ++packet.seq;
            send();
        }
        QTRY_VERIFY(s.validator.blocked());
        packet.latitudeE7 = 0;
        ++packet.seq;
        send();
        QTest::qWait(150);
        QCOMPARE(s.received, 3u);
        QTRY_VERIFY_WITH_TIMEOUT(!s.validator.blocked(), 10500);
        send();
        QTRY_COMPARE(s.received, 4u);
    }
    void fleet()
    {
        SafeGroundStation station;
        QVERIFY(station.start(0));
        UavSimulator first(1), second(2), third(3);
        for (auto plane : {&first, &second, &third}) QVERIFY(plane->start(station.port()));
        auto& s = station.source(1);
        QTRY_VERIFY(s.monitor.isLinkOk());
        const auto port = first.port();
        first.stop();
        QTRY_COMPARE(s.monitor.state(), LinkState::Degraded);
        QSignalSpy confirmation(&station, &SafeGroundStation::confirmationRequired);
        station.request(1, FlightMode::Armed);
        QCOMPARE(confirmation.count(), 1);
        QCOMPARE(s.flight.mode(), FlightMode::Idle);
        QTRY_COMPARE(s.monitor.state(), LinkState::Lost);
        station.request(1, FlightMode::Armed);
        QCOMPARE(s.flight.mode(), FlightMode::Idle);
        QVERIFY(station.source(2).monitor.isLinkOk());
        QVERIFY(station.source(3).monitor.isLinkOk());
        QVERIFY(station.source(2).received > s.received);
        QVERIFY(first.start(station.port(), port));
        QTRY_COMPARE(s.monitor.state(), LinkState::Recovering);
        QTRY_VERIFY(s.monitor.isLinkOk());
    }
    void commands()
    {
        SafeGroundStation station;
        UavSimulator plane(1);
        QVERIFY(station.start(0));
        QVERIFY(plane.start(station.port()));
        auto& s = station.source(1);
        QTRY_VERIFY(s.monitor.isLinkOk());
        station.request(1, FlightMode::Takeoff, 60);
        QCOMPARE(s.flight.mode(), FlightMode::Idle);
        QVERIFY(!s.tracker.pending());
        station.request(1, FlightMode::Armed);
        plane.setAckProbability(0);
        QSignalSpy attempts(&s.tracker, &CommandTracker::sendTakeoff);
        QSignalSpy timeout(&s.tracker, &CommandTracker::timedOut);
        station.request(1, FlightMode::Takeoff, 60);
        s.tracker.acknowledge(42);
        QTRY_COMPARE(timeout.count(), 1);
        QCOMPARE(attempts.count(), 3);
        QCOMPARE(s.flight.mode(), FlightMode::Armed);
        plane.setAckProbability(1);
        station.request(1, FlightMode::Takeoff, 60);
        QTRY_COMPARE(s.flight.mode(), FlightMode::Takeoff);
        QTRY_COMPARE(s.flight.mode(), FlightMode::Cruise);
        plane.failSensor();
        QTRY_COMPARE(s.flight.mode(), FlightMode::Fault);
        station.request(1, FlightMode::Armed);
        QCOMPARE(s.flight.mode(), FlightMode::Fault);
        station.request(1, FlightMode::Land);
        QCOMPARE(s.flight.mode(), FlightMode::Land);
    }
    void filters()
    {
        TelemetryModel model;
        QSignalSpy result(&model, &TelemetryModel::stepResult);
        AltitudeFilter slow(0.05), fast(0.95);
        slow.update(50);
        fast.update(50);
        QVERIFY(slow.update(100) < fast.update(100));
        for (int i = 0; i < 50; ++i) model.update(50, 50, 0.1);
        for (int i = 0; i < 50; ++i) model.update(100, 100, 0.1);
        QCOMPARE(result.count(), 1);
        const auto text = result.first().first().toString();
        qDebug().noquote() << text;
        QVERIFY(text.contains("Калман — 9 отсч., 0.2 с"));
        QVERIFY(text.contains("экспонента — 18 отсч., 1.1 с"));
        QVERIFY(std::abs(model.filtered() - 100) < 0.1);
        QVERIFY(!model.statistics().isEmpty());
    }
};
QTEST_GUILESS_MAIN(StationTests)
#include "tests.moc"
