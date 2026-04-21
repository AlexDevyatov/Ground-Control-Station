#include "telemetryparser.h"

#include <QJsonDocument>
#include <QJsonObject>

TelemetryPacket TelemetryParser::parseDatagram(const QByteArray &datagram)
{
    TelemetryPacket packet;

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(datagram, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        packet.error = parseError.errorString();
        return packet;
    }

    const QJsonObject object = document.object();
    const bool hasLat = object.contains("lat") && object.value("lat").isDouble();
    const bool hasLon = object.contains("lon") && object.value("lon").isDouble();
    const bool hasAlt = object.contains("alt") && object.value("alt").isDouble();
    const bool hasSpeed = object.contains("speed") && object.value("speed").isDouble();

    if (!hasLat || !hasLon || !hasAlt || !hasSpeed) {
        packet.error = QStringLiteral("Telemetry JSON must include numeric lat/lon/alt/speed");
        return packet;
    }

    packet.latitude = object.value("lat").toDouble();
    packet.longitude = object.value("lon").toDouble();
    packet.altitude = object.value("alt").toDouble();
    packet.speed = object.value("speed").toDouble();
    packet.valid = true;
    return packet;
}
