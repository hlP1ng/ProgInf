#include "kalmanfilter1d.h"
#include <cmath>

KalmanFilter1D::KalmanFilter1D(double processVar, double measVar)
    : m_processVar(processVar), m_measVar(measVar)
{
}
double KalmanFilter1D::estimate() const { return m_estimate; }
double KalmanFilter1D::velocity() const { return m_velocity; }
double KalmanFilter1D::gain() const { return m_gain; }
double KalmanFilter1D::covariance() const { return m_p00; }
double KalmanFilter1D::processVariance() const { return m_processVar; }
double KalmanFilter1D::measurementVariance() const { return m_measVar; }
void KalmanFilter1D::setProcessVariance(double processVar) { m_processVar = processVar; }
double KalmanFilter1D::update(double measurement, double dt)
{
    if (!m_initialized) {
        // Высота — по первому измерению, скорость неизвестна: её дисперсия велика.
        m_estimate = measurement;
        m_velocity = 0.0;
        m_p00 = m_measVar;
        m_p01 = 0.0;
        m_p11 = initialVelocityVariance;
        m_initialized = true;
        return m_estimate;
    }
    // Фаза предсказания: x = F·x, P = F·P·Fᵀ + Q; при dt ≤ 0 остаётся только коррекция.
    if (std::isfinite(dt) && dt > 0.0) {
        const double dt2 = dt * dt;
        m_estimate += m_velocity * dt;
        const double p00 = m_p00 + 2.0 * dt * m_p01 + dt2 * m_p11 + m_processVar * dt2 * dt2 / 4.0;
        const double p01 = m_p01 + dt * m_p11 + m_processVar * dt2 * dt / 2.0;
        m_p11 += m_processVar * dt2;
        m_p00 = p00;
        m_p01 = p01;
    }
    // Фаза коррекции: k = P / (P + R). Скорость уточняется той же невязкой через ковариацию,
    // а не делением остатка на dt, поэтому оценка не отстаёт на равномерном наборе высоты.
    const double innovation = m_p00 + m_measVar;
    const double k0 = m_p00 / innovation;
    const double k1 = m_p01 / innovation;
    const double residual = measurement - m_estimate;
    m_estimate += k0 * residual;
    m_velocity += k1 * residual;
    m_p11 -= k1 * m_p01;
    m_p00 *= 1.0 - k0;
    m_p01 *= 1.0 - k0;
    m_gain = k0;
    return m_estimate;
}
void KalmanFilter1D::reset()
{
    m_estimate = 0.0;
    m_velocity = 0.0;
    m_p00 = 1.0;
    m_p01 = 0.0;
    m_p11 = 1.0;
    m_gain = 0.0;
    m_initialized = false;
}
