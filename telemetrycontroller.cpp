#include "telemetrycontroller.h"

#include "udptelemetryworker.h"

#include <QVariantMap>

namespace {
constexpr quint16 kTelemetryPort = 45454;
constexpr int kMaxTrailPoints = 24;
constexpr int kLinkTimeoutMs = 2500;
}

TelemetryController::TelemetryController(QObject *parent)
    : QObject(parent)
{
    m_worker = new UdpTelemetryWorker;
    m_worker->moveToThread(&m_workerThread);

    connect(&m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &TelemetryController::startWorker, m_worker, &UdpTelemetryWorker::startListening);
    connect(this, &TelemetryController::stopWorker, m_worker, &UdpTelemetryWorker::stopListening);
    connect(m_worker, &UdpTelemetryWorker::telemetryReceived, this, &TelemetryController::applyTelemetry);
    connect(m_worker, &UdpTelemetryWorker::socketBound, this, &TelemetryController::onSocketBound);
    connect(m_worker, &UdpTelemetryWorker::socketError, this, &TelemetryController::onSocketError);

    m_linkTimer.setInterval(500);
    connect(&m_linkTimer, &QTimer::timeout, this, &TelemetryController::updateLinkHealth);
    m_linkTimer.start();

    appendTrailPoint(m_latitude, m_longitude);

    m_workerThread.start();
    emit startWorker(kTelemetryPort);
}

TelemetryController::~TelemetryController()
{
    emit stopWorker();
    m_workerThread.quit();
    m_workerThread.wait();
}

double TelemetryController::latitude() const
{
    return m_latitude;
}

double TelemetryController::longitude() const
{
    return m_longitude;
}

double TelemetryController::altitude() const
{
    return m_altitude;
}

double TelemetryController::speed() const
{
    return m_speed;
}

QString TelemetryController::linkStatus() const
{
    return m_linkStatus;
}

QString TelemetryController::connectionLabel() const
{
    return m_connectionLabel;
}

int TelemetryController::packetCount() const
{
    return m_packetCount;
}

QString TelemetryController::lastError() const
{
    return m_lastError;
}

QVariantList TelemetryController::trail() const
{
    return m_trail;
}

void TelemetryController::restart()
{
    m_connectionLabel = QStringLiteral("Rebinding UDP :%1...").arg(kTelemetryPort);
    m_linkStatus = QStringLiteral("WAITING");
    m_lastError.clear();
    m_lastPacketAt = QDateTime();
    emit connectionLabelChanged();
    emit linkStatusChanged();
    emit lastErrorChanged();

    emit stopWorker();
    emit startWorker(kTelemetryPort);
}

void TelemetryController::applyTelemetry(const TelemetryPacket &packet)
{
    m_latitude = packet.latitude;
    m_longitude = packet.longitude;
    m_altitude = packet.altitude;
    m_speed = packet.speed;
    m_packetCount += 1;
    m_lastPacketAt = QDateTime::currentDateTimeUtc();
    m_linkStatus = QStringLiteral("OK");
    m_lastError.clear();
    appendTrailPoint(packet.latitude, packet.longitude);

    emit telemetryChanged();
    emit packetCountChanged();
    emit linkStatusChanged();
    emit lastErrorChanged();
}

void TelemetryController::onSocketBound(quint16 port)
{
    m_connectionLabel = QStringLiteral("Listening on UDP :%1").arg(port);
    emit connectionLabelChanged();
}

void TelemetryController::onSocketError(const QString &message)
{
    m_lastError = message;
    emit lastErrorChanged();
}

void TelemetryController::updateLinkHealth()
{
    const QString nextStatus = (!m_lastPacketAt.isValid()
                                    ? QStringLiteral("WAITING")
                                    : (m_lastPacketAt.msecsTo(QDateTime::currentDateTimeUtc()) > kLinkTimeoutMs
                                           ? QStringLiteral("LOST")
                                           : QStringLiteral("OK")));

    if (nextStatus != m_linkStatus) {
        m_linkStatus = nextStatus;
        emit linkStatusChanged();
    }
}

void TelemetryController::appendTrailPoint(double latitude, double longitude)
{
    QVariantMap point;
    point.insert(QStringLiteral("lat"), latitude);
    point.insert(QStringLiteral("lon"), longitude);
    m_trail.append(point);

    while (m_trail.size() > kMaxTrailPoints) {
        m_trail.removeFirst();
    }

    emit trailChanged();
}
