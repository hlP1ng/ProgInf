#include "commandtracker.h"

CommandTracker::CommandTracker(QObject* parent) : QObject(parent)
{
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (m_attempt == 3) {
            cancel();
            emit timedOut();
        } else {
            emit sendTakeoff(m_id, m_altitude, ++m_attempt);
        }
    });
}
void CommandTracker::start(double altitude)
{
    if (pending()) return;
    ++m_id;
    m_altitude = altitude;
    m_attempt = 1;
    m_timer.start();
    emit sendTakeoff(m_id, altitude, m_attempt);
}
void CommandTracker::cancel() { m_timer.stop(); }
void CommandTracker::acknowledge(quint16 id)
{
    if (!pending() || id != m_id) return;
    cancel();
    emit accepted(m_altitude);
}
