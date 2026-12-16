#pragma once

// Одномерный фильтр Калмана с моделью постоянной скорости: состояние — высота и вертикальная
// скорость, ковариация P — матрица 2 × 2. processVar — дисперсия случайного ускорения (м²/с⁴),
// measVar — дисперсия шума измерения (м²). Интерфейс тот же, что во фрагменте PDF.
class KalmanFilter1D {
public:
    KalmanFilter1D(double processVar, double measVar);
    double update(double measurement, double dt);
    double estimate() const;
    double velocity() const;
    // Последний коэффициент усиления k = P / (P + R) для высоты.
    double gain() const;
    double covariance() const;
    double processVariance() const;
    double measurementVariance() const;
    void setProcessVariance(double processVar);
    void reset();
    static constexpr double initialVelocityVariance = 100.0;
private:
    double m_processVar;
    double m_measVar;
    double m_estimate = 0.0;
    double m_velocity = 0.0;
    double m_p00 = 1.0;
    double m_p01 = 0.0;
    double m_p11 = 1.0;
    double m_gain = 0.0;
    bool m_initialized = false;
};
