#include "packetparser.h"
#include <cstring>

quint16 PacketParser::crc(const QByteArray& data)
{
    quint16 value = 0xffff;
    for (quint8 byte : data) {
        value ^= byte << 8;
        for (int bit = 0; bit < 8; ++bit)
            value = (value & 0x8000) ? (value << 1) ^ 0x1021 : value << 1;
    }
    return value;
}
QByteArray PacketParser::pack(TelemetryPacket packet)
{
    packet.checksum = crc(QByteArray(reinterpret_cast<const char*>(&packet), sizeof(packet) - 2));
    return QByteArray(reinterpret_cast<const char*>(&packet), sizeof(packet));
}
QString PacketParser::parse(const QByteArray& data, TelemetryPacket& packet)
{
    if (data.size() != sizeof(packet)) return "Неверный размер пакета";
    std::memcpy(&packet, data.constData(), sizeof(packet));
    if (packet.magic != 0xfd || packet.version != 1 || packet.len != 16)
        return "Неверный заголовок";
    if (crc(data.left(data.size() - 2)) != packet.checksum)
        return QString("Ошибка CRC, seq=%1").arg(packet.seq);
    if (packet.sysid < 1 || packet.sysid > 3 || packet.msgid < Position || packet.msgid > SensorFault)
        return "Неизвестный источник или тип сообщения";
    return {};
}
