#include "udptelemetryworker.h"

#include <QUdpSocket>

UdpTelemetryWorker::UdpTelemetryWorker(QObject *parent)
    : QObject(parent)
{
}

void UdpTelemetryWorker::startListening(quint16 port)
{
    if (m_socket) {
        stopListening();
    }

    m_socket = new QUdpSocket(this);
    connect(m_socket, &QUdpSocket::readyRead, this, &UdpTelemetryWorker::processPendingDatagrams);
    connect(m_socket, &QUdpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        if (!m_socket) {
            return;
        }
        emit socketError(m_socket->errorString());
    });

    const bool bound = m_socket->bind(QHostAddress::AnyIPv4,
                                      port,
                                      QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    if (!bound) {
        emit socketError(m_socket->errorString());
        m_socket->deleteLater();
        m_socket = nullptr;
        return;
    }

    emit socketBound(port);
}

void UdpTelemetryWorker::stopListening()
{
    if (!m_socket) {
        return;
    }

    m_socket->close();
    m_socket->deleteLater();
    m_socket = nullptr;
}

void UdpTelemetryWorker::processPendingDatagrams()
{
    if (!m_socket) {
        return;
    }

    while (m_socket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(static_cast<int>(m_socket->pendingDatagramSize()));
        m_socket->readDatagram(datagram.data(), datagram.size());

        const TelemetryPacket packet = TelemetryParser::parseDatagram(datagram);
        if (packet.valid) {
            emit telemetryReceived(packet);
        } else {
            emit socketError(packet.error);
        }
    }
}
