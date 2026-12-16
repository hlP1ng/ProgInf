#pragma once
#include <QByteArray>
#include <QString>

enum MessageId : quint8 { Position = 1, Takeoff, CommandAck, Land, SensorFault };
#pragma pack(push, 1)
struct TelemetryPacket {
    quint8 magic = 0xFD;
    quint8 version = 1;
    quint8 len = 16;
    quint16 seq = 0;
    quint8 sysid = 1;
    quint8 msgid = Position;
    qint32 latitudeE7 = 557500000;
    qint32 longitudeE7 = 376200000;
    qint32 altitudeMm = 50000;
    qint32 trueAltitudeMm = 50000;
    quint16 checksum = 0;
};
#pragma pack(pop)
static_assert(sizeof(TelemetryPacket) == 25);

class PacketParser {
public:
    static QByteArray pack(TelemetryPacket packet);
    static QString parse(const QByteArray& data, TelemetryPacket& packet);
    static quint16 crc(const QByteArray& data);
};
