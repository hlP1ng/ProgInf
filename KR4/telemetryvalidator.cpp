#include "telemetryvalidator.h"
#include <cmath>

TelemetryValidator::TelemetryValidator(QObject* parent) : QObject(parent)
{
    m_quarantine.setSingleShot(true);
    m_quarantine.setTimerType(Qt::PreciseTimer);
    connect(&m_quarantine, &QTimer::timeout, this, [this] {
        m_last = -1;
        emit message("Карантин завершён");
    });
}
bool TelemetryValidator::validate(const TelemetryPacket& packet, int ticks)
{
    if (blocked()) return false;
    const double altitude = packet.altitudeMm / 1000.0;
    const double reference = packet.trueAltitudeMm / 1000.0;
    // 999° в формате E7 не помещается в qint32. Эмулятор передаёт специальный код.
    const double lat = packet.latitudeE7 == INT32_MAX ? 999.0 : packet.latitudeE7 / 1e7;
    const bool step = m_step && ((m_last == 50 && reference == 100) || (m_last == 100 && reference == 50));
    QString error;
    if (std::abs(lat) > 90) error = QString("Недопустимая широта %1°").arg(lat);
    else if (std::abs(packet.longitudeE7 / 1e7) > 180) error = "Недопустимая долгота";
    else if (altitude < 0 || altitude > 5000 || reference < 0 || reference > 5000)
        error = "Высота вне диапазона";
    else if (m_last >= 0 && !step && std::abs(reference - m_last) > 1.5 * ticks)
        error = QString("Скачок высоты %1 → %2 м").arg(m_last).arg(reference);
    else if (std::abs(reference - altitude) > 1.001) error = "Ошибка измерения высоты";
    if (error.isEmpty()) {
        m_last = reference;
        if (step) m_step = false;
        m_errors = 0;
        return true;
    }
    emit message(error);
    if (++m_errors == 3) {
        m_errors = 0;
        m_quarantine.start(10000);
        emit message("Карантин на 10 с");
        emit quarantineStarted();
    }
    return false;
}
