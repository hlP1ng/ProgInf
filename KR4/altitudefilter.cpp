#include "altitudefilter.h"
#include <algorithm>
#include <cmath>

AltitudeFilter::AltitudeFilter(double alpha) { setAlpha(alpha); }
double AltitudeFilter::alpha() const { return m_alpha; }
double AltitudeFilter::estimate() const { return m_estimate; }
bool AltitudeFilter::isInitialized() const { return m_initialized; }
double AltitudeFilter::update(double measurement)
{
    // Первое измерение — начальная оценка: старт с 0,0 дал бы долгий «разгон» с земли.
    if (!m_initialized) {
        m_estimate = measurement;
        m_initialized = true;
        return m_estimate;
    }
    m_estimate = m_alpha * measurement + (1.0 - m_alpha) * m_estimate;
    return m_estimate;
}
void AltitudeFilter::setAlpha(double alpha)
{
    // Оценка сохраняется: оператор меняет α на лету, фильтр не пересоздаётся.
    if (std::isfinite(alpha)) m_alpha = std::clamp(alpha, minimumAlpha, 1.0);
}
void AltitudeFilter::reset()
{
    m_estimate = 0.0;
    m_initialized = false;
}
