#pragma once
#include "packetparser.h"
#include <QTimer>

class TelemetryValidator : public QObject {
    Q_OBJECT
public:
    explicit TelemetryValidator(QObject* parent = nullptr);
    bool validate(const TelemetryPacket& packet, int ticks);
    bool blocked() const { return m_quarantine.isActive(); }
    void expectStep() { m_step = true; }
signals:
    void message(const QString& text);
    void quarantineStarted();
private:
    QTimer m_quarantine;
    int m_errors = 0;
    double m_last = -1;
    bool m_step = false;
};
