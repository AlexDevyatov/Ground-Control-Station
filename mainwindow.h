#pragma once

#include <QMainWindow>

class QLabel;
class QFrame;

class TelemetryController;
class TelemetryMapWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(TelemetryController *controller, QWidget *parent = nullptr);

private slots:
    void refreshTelemetry();
    void refreshLink();
    void refreshErrors();
    void refreshTrail();

private:
    void setupUi();

    TelemetryController *m_controller = nullptr;

    QFrame *m_statusDot = nullptr;
    QLabel *m_connectionLabel = nullptr;
    QLabel *m_statusValue = nullptr;
    QLabel *m_latitudeValue = nullptr;
    QLabel *m_longitudeValue = nullptr;
    QLabel *m_altitudeValue = nullptr;
    QLabel *m_speedValue = nullptr;
    QLabel *m_packetCountValue = nullptr;
    QLabel *m_errorValue = nullptr;
    QLabel *m_positionSummary = nullptr;

    TelemetryMapWidget *m_mapWidget = nullptr;
};
