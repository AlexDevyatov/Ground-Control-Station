#pragma once

#include <QDateTime>
#include <QObject>
#include <QThread>
#include <QTimer>
#include <QVariantList>

#include "telemetryparser.h"

class UdpTelemetryWorker;

class TelemetryController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double latitude READ latitude NOTIFY telemetryChanged)
    Q_PROPERTY(double longitude READ longitude NOTIFY telemetryChanged)
    Q_PROPERTY(double altitude READ altitude NOTIFY telemetryChanged)
    Q_PROPERTY(double speed READ speed NOTIFY telemetryChanged)
    Q_PROPERTY(QString linkStatus READ linkStatus NOTIFY linkStatusChanged)
    Q_PROPERTY(QString connectionLabel READ connectionLabel NOTIFY connectionLabelChanged)
    Q_PROPERTY(int packetCount READ packetCount NOTIFY packetCountChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QVariantList trail READ trail NOTIFY trailChanged)

public:
    explicit TelemetryController(QObject *parent = nullptr);
    ~TelemetryController() override;

    double latitude() const;
    double longitude() const;
    double altitude() const;
    double speed() const;
    QString linkStatus() const;
    QString connectionLabel() const;
    int packetCount() const;
    QString lastError() const;
    QVariantList trail() const;

    Q_INVOKABLE void restart();

signals:
    void startWorker(quint16 port);
    void stopWorker();
    void telemetryChanged();
    void linkStatusChanged();
    void connectionLabelChanged();
    void packetCountChanged();
    void lastErrorChanged();
    void trailChanged();

private slots:
    void applyTelemetry(const TelemetryPacket &packet);
    void onSocketBound(quint16 port);
    void onSocketError(const QString &message);
    void updateLinkHealth();

private:
    void appendTrailPoint(double latitude, double longitude);

    QThread m_workerThread;
    UdpTelemetryWorker *m_worker = nullptr;
    QTimer m_linkTimer;

    double m_latitude = 55.751244;
    double m_longitude = 37.618423;
    double m_altitude = 0.0;
    double m_speed = 0.0;
    QString m_linkStatus = QStringLiteral("WAITING");
    QString m_connectionLabel = QStringLiteral("Binding UDP :45454...");
    QString m_lastError;
    int m_packetCount = 0;
    QVariantList m_trail;
    QDateTime m_lastPacketAt;
};
