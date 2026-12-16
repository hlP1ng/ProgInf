#pragma once
#include "mavlinkmanager.h"
#include "packetparser.h"
#include <QTimer>

class UavSimulator : public QObject {
    Q_OBJECT
public:
    explicit UavSimulator(quint8 id, QObject* parent = nullptr);
    bool start(quint16 destination = 14540, quint16 port = 0);
    void stop();
    void setAckProbability(double probability) { m_probability = probability; }
    void skipFive() { m_skip = 5; }
    void corrupt() { m_corrupt = true; }
    void badCoordinates() { m_invalid = 3; }
    void jump() { m_jump = true; }
    void step(double altitude) { m_altitude = m_target = altitude; }
    void failSensor() { m_fault = true; }
    quint16 port() const { return m_link.port(); }
signals:
    void message(const QString& text);
private:
    void tick();
    void onCommand(const QByteArray& data, quint16 port);
    MavlinkManager m_link;
    QTimer m_timer;
    quint8 m_id;
    quint16 m_destination = 0;
    quint16 m_seq = 0;
    double m_altitude = 50, m_target = 50;
    double m_probability = 0.5;
    int m_skip = 0, m_invalid = 0;
    bool m_corrupt = false, m_jump = false, m_fault = false;
};
