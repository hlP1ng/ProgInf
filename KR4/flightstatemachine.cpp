#include "flightstatemachine.h"

QString FlightStateMachine::modeName(FlightMode mode)
{
    switch (mode) {
    case FlightMode::Idle: return "Idle";
    case FlightMode::Armed: return "Armed";
    case FlightMode::Takeoff: return "Takeoff";
    case FlightMode::Cruise: return "Cruise";
    case FlightMode::Return: return "Return";
    case FlightMode::Land: return "Land";
    case FlightMode::Fault: return "Fault";
    }
    return "?";
}
bool FlightStateMachine::allowed(FlightMode from, FlightMode to)
{
    if (to == FlightMode::Fault) return from != FlightMode::Fault;
    switch (from) {
    case FlightMode::Idle: return to == FlightMode::Armed;
    case FlightMode::Armed: return to == FlightMode::Takeoff || to == FlightMode::Idle;
    case FlightMode::Takeoff: return to == FlightMode::Cruise || to == FlightMode::Land;
    case FlightMode::Cruise: return to == FlightMode::Return || to == FlightMode::Land;
    case FlightMode::Return:
    case FlightMode::Fault: return to == FlightMode::Land;
    case FlightMode::Land: return to == FlightMode::Idle;
    }
    return false;
}
bool FlightStateMachine::requestTransition(FlightMode next)
{
    const QString step = modeName(m_current) + " → " + modeName(next);
    if (!allowed(m_current, next)) {
        emit message("Переход " + step + " запрещён" +
                     (m_current == FlightMode::Fault ? ": доступна только посадка" : ""));
        return false;
    }
    m_current = next;
    emit message("Режим: " + step);
    emit modeChanged(next);
    return true;
}
