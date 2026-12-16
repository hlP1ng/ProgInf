#pragma once
#include "commandtracker.h"
#include "flightstatemachine.h"
#include "linkmonitor.h"
#include "mavlinkmanager.h"
#include "telemetrymodel.h"
#include "telemetryvalidator.h"
#include <QMap>

struct SourceState : QObject {
    using QObject::QObject;
    TelemetryModel telemetry;
    TelemetryValidator validator;
    FlightStateMachine flight;
    LinkMonitor monitor;
    CommandTracker tracker;
    quint16 port = 0, lastSeq = 0, lastValid = 0;
    quint64 received = 0, lost = 0;
    double target = 0;
};

class SafeGroundStation : public QObject {
    Q_OBJECT
public:
    explicit SafeGroundStation(QObject* parent = nullptr);
    bool start(quint16 port = 14540) { return m_link.start(port); }
    quint16 port() const { return m_link.port(); }
    SourceState& source(quint8 id) { return *m_sources.value(id); }
    quint64 corrupted() const { return m_corrupted; }
    void request(quint8 id, FlightMode mode, double altitude = 0, bool confirmed = false);
signals:
    void message(const QString& text);
    void confirmationRequired(quint8 id, FlightMode mode);
private:
    void receive(const QByteArray& data, quint16 port);
    void setup(quint8 id);
    MavlinkManager m_link;
    QMap<quint8, SourceState*> m_sources;
    quint64 m_corrupted = 0;
};
