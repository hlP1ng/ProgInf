#include "telemetrymodel.h"
#include <cmath>

void TelemetryModel::Response::measure(double value, int sample)
{
    if (!lag && value >= 95) lag = sample;
    consecutive = std::abs(value - 100) <= 1 ? consecutive + 1 : 0;
    if (!settled && consecutive == 5) settled = sample - 4;
}
QString TelemetryModel::Response::text() const
{
    if (!settled) return "…";
    return QString("%1 отсч., %2 с").arg(settled).arg(lag * 0.1, 0, 'f', 1);
}
void TelemetryModel::reset()
{
    m_reference = -1;
    m_sample = 0;
    m_first = m_second = {};
    m_kalman.reset();
    m_exponential.reset();
    setAlpha(m_exponential.alpha());
}
void TelemetryModel::setAlpha(double alpha)
{
    m_exponential.setAlpha(alpha);
    m_count = 0;
    m_rawError = m_expError = m_kalmanError = 0;
}
void TelemetryModel::update(double raw, double reference, double dt)
{
    if (m_reference == 50 && reference == 100) {
        m_sample = 1;
        m_first = m_second = {};
    }
    m_reference = reference;
    const double kalman = m_kalman.update(raw, dt);
    const double exponential = m_exponential.update(raw);
    ++m_count;
    m_rawError += std::pow(raw - reference, 2);
    m_expError += std::pow(exponential - reference, 2);
    m_kalmanError += std::pow(kalman - reference, 2);
    if (m_sample && reference == 100) {
        // Установление — первый из пяти отсчётов в полосе ±1 м.
        m_first.measure(kalman, m_sample);
        m_second.measure(exponential, m_sample++);
        if (m_first.settled && m_second.settled) {
            emit stepResult(QString("Установление и задержка: Калман — %1, экспонента — %2")
                            .arg(m_first.text(), m_second.text()));
            m_sample = 0;
        }
    } else m_sample = 0;
    emit rawAltitude(raw);
    emit filteredAltitude(kalman, exponential);
}
QString TelemetryModel::statistics() const
{
    if (!m_count) return {};
    return QString("СКО, м: измерение %1   •   Калман %2   •   экспонента %3")
        .arg(std::sqrt(m_rawError / m_count), 0, 'f', 2)
        .arg(std::sqrt(m_kalmanError / m_count), 0, 'f', 2)
        .arg(std::sqrt(m_expError / m_count), 0, 'f', 2);
}
