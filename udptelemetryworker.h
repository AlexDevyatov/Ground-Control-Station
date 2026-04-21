#pragma once

#include <QObject>
#include <QHostAddress>

#include "telemetryparser.h"

class QUdpSocket;

class UdpTelemetryWorker : public QObject
{
    Q_OBJECT

public:
    explicit UdpTelemetryWorker(QObject *parent = nullptr);

public slots:
    void startListening(quint16 port);
    void stopListening();

signals:
    void telemetryReceived(const TelemetryPacket &packet);
    void socketBound(quint16 port);
    void socketError(const QString &message);

private slots:
    void processPendingDatagrams();

private:
    QUdpSocket *m_socket = nullptr;
};
