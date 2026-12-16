#pragma once
#include <QTimer>

class CommandTracker : public QObject {
    Q_OBJECT
public:
    explicit CommandTracker(QObject* parent = nullptr);
    bool pending() const { return m_timer.isActive(); }
    void start(double altitude);
    void cancel();
    void acknowledge(quint16 id);
signals:
    void sendTakeoff(quint16 id, double altitude, int attempt);
    void accepted(double altitude);
    void timedOut();
private:
    QTimer m_timer;
    quint16 m_id = 0;
    int m_attempt = 0;
    double m_altitude = 0;
};
