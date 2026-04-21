#pragma once

#include <QByteArray>
#include <QMetaType>
#include <QString>

struct TelemetryPacket
{
    double latitude = 0.0;
    double longitude = 0.0;
    double altitude = 0.0;
    double speed = 0.0;
    bool valid = false;
    QString error;
};

class TelemetryParser
{
public:
    static TelemetryPacket parseDatagram(const QByteArray &datagram);
};

Q_DECLARE_METATYPE(TelemetryPacket)
