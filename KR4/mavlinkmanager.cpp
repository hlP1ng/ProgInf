#include "mavlinkmanager.h"
#include <QNetworkDatagram>

MavlinkManager::MavlinkManager(QObject* parent) : QObject(parent)
{
    connect(&m_socket, &QUdpSocket::readyRead, this, [this] {
        while (m_socket.hasPendingDatagrams()) {
            const auto packet = m_socket.receiveDatagram();
            if (packet.isValid()) emit datagramReceived(packet.data(), packet.senderPort());
        }
    });
}
bool MavlinkManager::start(quint16 port)
{
    stop();
    if (m_socket.bind(QHostAddress::LocalHost, port, QUdpSocket::DontShareAddress)) return true;
    emit message(QString("Порт %1: %2").arg(port).arg(m_socket.errorString()));
    return false;
}
void MavlinkManager::stop() { m_socket.close(); }
void MavlinkManager::send(const QByteArray& data, quint16 port)
{
    if (m_socket.writeDatagram(data, QHostAddress::LocalHost, port) < 0)
        emit message(m_socket.errorString());
}
