#pragma once

// Экспоненциальный фильтр высоты: x̂_k = α · x_k + (1 − α) · x̂_(k−1), 0 < α ≤ 1.
// Самостоятельный класс модели: не знает ни о GUI, ни о MavlinkManager.
class AltitudeFilter {
public:
    explicit AltitudeFilter(double alpha);
    double update(double measurement);
    void setAlpha(double alpha);
    double alpha() const;
    double estimate() const;
    bool isInitialized() const;
    void reset();
    static constexpr double minimumAlpha = 0.05;
private:
    double m_alpha = 1.0;
    double m_estimate = 0.0;
    bool m_initialized = false;
};
