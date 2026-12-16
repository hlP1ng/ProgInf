#pragma once
#include <QObject>

enum class FlightMode { Idle, Armed, Takeoff, Cruise, Return, Land, Fault };
Q_DECLARE_METATYPE(FlightMode)

class FlightStateMachine : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    FlightMode mode() const { return m_current; }
    static QString modeName(FlightMode mode);
    static bool allowed(FlightMode from, FlightMode to);
    bool requestTransition(FlightMode next);
signals:
    void modeChanged(FlightMode mode);
    void message(const QString& text);
private:
    FlightMode m_current = FlightMode::Idle;
};
