#pragma once
#include <QUdpSocket>

class MavlinkManager : public QObject {
    Q_OBJECT
public:
    explicit MavlinkManager(QObject* parent = nullptr);
    bool start(quint16 port);
    void stop();
    quint16 port() const { return m_socket.localPort(); }
    void send(const QByteArray& data, quint16 port);
signals:
    void datagramReceived(const QByteArray& data, quint16 port);
    void message(const QString& text);
private:
    QUdpSocket m_socket;
};
