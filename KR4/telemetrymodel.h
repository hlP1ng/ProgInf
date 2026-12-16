#pragma once
#include "altitudefilter.h"
#include "kalmanfilter1d.h"
#include <QObject>

class TelemetryModel : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    void update(double raw, double reference, double dt);
    void setAlpha(double alpha);
    void reset();
    double reference() const { return m_reference; }
    double filtered() const { return m_kalman.estimate(); }
    QString statistics() const;
signals:
    void rawAltitude(double altitude);
    void filteredAltitude(double kalman, double exponential);
    void stepResult(const QString& text);
private:
    struct Response {
        int lag = 0;
        int settled = 0;
        int consecutive = 0;
        void measure(double value, int sample);
        QString text() const;
    };
    KalmanFilter1D m_kalman{400, 1.0 / 3};
    AltitudeFilter m_exponential{0.2};
    Response m_first, m_second;
    double m_reference = -1;
    int m_sample = 0;
    int m_count = 0;
    double m_rawError = 0, m_expError = 0, m_kalmanError = 0;
};
