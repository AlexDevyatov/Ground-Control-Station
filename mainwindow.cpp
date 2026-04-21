#include "mainwindow.h"

#include "telemetrycontroller.h"
#include "telemetrymapwidget.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

namespace {
QColor statusColor(const QString &status)
{
    if (status == QStringLiteral("OK")) {
        return QColor(QStringLiteral("#65f0b5"));
    }
    if (status == QStringLiteral("LOST")) {
        return QColor(QStringLiteral("#ff7f92"));
    }
    return QColor(QStringLiteral("#ffd36c"));
}

QFrame *createPanel(const QString &objectName)
{
    auto *panel = new QFrame;
    panel->setObjectName(objectName);
    panel->setFrameShape(QFrame::NoFrame);
    return panel;
}

QFrame *createMetricCard(const QString &title, const QString &unit, QLabel **valueLabel)
{
    auto *card = createPanel(QStringLiteral("metricCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(8);

    auto *titleLabel = new QLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("metricLabel"));
    layout->addWidget(titleLabel);

    auto *row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);

    auto *value = new QLabel(QStringLiteral("--"), card);
    value->setObjectName(QStringLiteral("metricValue"));
    row->addWidget(value);

    if (!unit.isEmpty()) {
        auto *unitLabel = new QLabel(unit, card);
        unitLabel->setObjectName(QStringLiteral("metricUnit"));
        row->addWidget(unitLabel, 0, Qt::AlignBottom);
    }

    row->addStretch(1);
    layout->addLayout(row);

    *valueLabel = value;
    return card;
}

QString formatCoordinate(double value)
{
    return QString::number(value, 'f', 6);
}

QString formatMetric(double value)
{
    return QString::number(value, 'f', 1);
}
}

MainWindow::MainWindow(TelemetryController *controller, QWidget *parent)
    : QMainWindow(parent)
    , m_controller(controller)
{
    setupUi();

    if (m_controller) {
        connect(m_controller, &TelemetryController::telemetryChanged, this, &MainWindow::refreshTelemetry);
        connect(m_controller, &TelemetryController::packetCountChanged, this, &MainWindow::refreshTelemetry);
        connect(m_controller, &TelemetryController::linkStatusChanged, this, &MainWindow::refreshLink);
        connect(m_controller, &TelemetryController::connectionLabelChanged, this, &MainWindow::refreshLink);
        connect(m_controller, &TelemetryController::lastErrorChanged, this, &MainWindow::refreshErrors);
        connect(m_controller, &TelemetryController::trailChanged, this, &MainWindow::refreshTrail);
    }

    refreshTelemetry();
    refreshLink();
    refreshErrors();
    refreshTrail();
}

void MainWindow::refreshTelemetry()
{
    if (!m_controller) {
        return;
    }

    m_latitudeValue->setText(formatCoordinate(m_controller->latitude()));
    m_longitudeValue->setText(formatCoordinate(m_controller->longitude()));
    m_altitudeValue->setText(formatMetric(m_controller->altitude()));
    m_speedValue->setText(formatMetric(m_controller->speed()));
    m_packetCountValue->setText(QString::number(m_controller->packetCount()));
    m_positionSummary->setText(QStringLiteral("%1, %2    |    ALT %3 m    |    SPD %4 m/s")
                                   .arg(formatCoordinate(m_controller->latitude()),
                                        formatCoordinate(m_controller->longitude()),
                                        formatMetric(m_controller->altitude()),
                                        formatMetric(m_controller->speed())));
}

void MainWindow::refreshLink()
{
    if (!m_controller) {
        return;
    }

    const QString status = m_controller->linkStatus();
    const QColor dotColor = statusColor(status);

    m_statusValue->setText(status);
    m_connectionLabel->setText(m_controller->connectionLabel());
    m_statusDot->setStyleSheet(QStringLiteral("background:%1; border-radius:6px;")
                                   .arg(dotColor.name()));
}

void MainWindow::refreshErrors()
{
    if (!m_controller) {
        return;
    }

    const QString error = m_controller->lastError();
    if (error.isEmpty()) {
        m_errorValue->setText(QStringLiteral("No parser or transport issues. Send UDP JSON to port 45454 to see live telemetry."));
        m_errorValue->setProperty("warningState", false);
    } else {
        m_errorValue->setText(QStringLiteral("Last parser/network issue: %1").arg(error));
        m_errorValue->setProperty("warningState", true);
    }

    style()->unpolish(m_errorValue);
    style()->polish(m_errorValue);
}

void MainWindow::refreshTrail()
{
    if (m_mapWidget) {
        m_mapWidget->update();
    }
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Mini Ground Control Station"));
    resize(1360, 820);
    setMinimumSize(1180, 760);

    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralRoot"));
    setCentralWidget(central);

    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(24, 24, 24, 24);
    rootLayout->setSpacing(18);

    auto *headerLayout = new QHBoxLayout;
    headerLayout->setSpacing(18);
    rootLayout->addLayout(headerLayout);

    auto *titleColumn = new QVBoxLayout;
    titleColumn->setSpacing(4);
    headerLayout->addLayout(titleColumn, 1);

    auto *titleLabel = new QLabel(QStringLiteral("Flight Telemetry Console"), central);
    titleLabel->setObjectName(QStringLiteral("windowTitle"));
    titleColumn->addWidget(titleLabel);

    m_connectionLabel = new QLabel(QStringLiteral("Binding UDP :45454..."), central);
    m_connectionLabel->setObjectName(QStringLiteral("windowSubtitle"));
    titleColumn->addWidget(m_connectionLabel);

    auto *statusBadge = createPanel(QStringLiteral("statusBadge"));
    auto *statusLayout = new QHBoxLayout(statusBadge);
    statusLayout->setContentsMargins(18, 12, 18, 12);
    statusLayout->setSpacing(10);
    headerLayout->addWidget(statusBadge, 0, Qt::AlignTop);

    m_statusDot = new QFrame(statusBadge);
    m_statusDot->setFixedSize(12, 12);
    statusLayout->addWidget(m_statusDot, 0, Qt::AlignVCenter);

    auto *statusTextColumn = new QVBoxLayout;
    statusTextColumn->setSpacing(1);
    statusLayout->addLayout(statusTextColumn);

    m_statusValue = new QLabel(QStringLiteral("WAITING"), statusBadge);
    m_statusValue->setObjectName(QStringLiteral("statusValue"));
    statusTextColumn->addWidget(m_statusValue);

    auto *statusCaption = new QLabel(QStringLiteral("Link status"), statusBadge);
    statusCaption->setObjectName(QStringLiteral("statusCaption"));
    statusTextColumn->addWidget(statusCaption);

    auto *contentLayout = new QHBoxLayout;
    contentLayout->setSpacing(18);
    rootLayout->addLayout(contentLayout, 1);

    auto *leftColumn = new QVBoxLayout;
    leftColumn->setSpacing(16);
    contentLayout->addLayout(leftColumn, 0);

    leftColumn->addWidget(createMetricCard(QStringLiteral("Latitude"), QStringLiteral("deg"), &m_latitudeValue));
    leftColumn->addWidget(createMetricCard(QStringLiteral("Longitude"), QStringLiteral("deg"), &m_longitudeValue));
    leftColumn->addWidget(createMetricCard(QStringLiteral("Altitude"), QStringLiteral("m"), &m_altitudeValue));
    leftColumn->addWidget(createMetricCard(QStringLiteral("Speed"), QStringLiteral("m/s"), &m_speedValue));

    auto *notesPanel = createPanel(QStringLiteral("notesPanel"));
    auto *notesLayout = new QVBoxLayout(notesPanel);
    notesLayout->setContentsMargins(18, 18, 18, 18);
    notesLayout->setSpacing(12);
    leftColumn->addWidget(notesPanel, 1);

    auto *notesTitle = new QLabel(QStringLiteral("Mission Notes"), notesPanel);
    notesTitle->setObjectName(QStringLiteral("sectionTitle"));
    notesLayout->addWidget(notesTitle);

    auto *notesBody = new QLabel(
        QStringLiteral("The UDP receiver stays isolated in a worker thread while the controller relays telemetry to the Widgets UI through signals and slots."),
        notesPanel);
    notesBody->setObjectName(QStringLiteral("bodyText"));
    notesBody->setWordWrap(true);
    notesLayout->addWidget(notesBody);

    m_errorValue = new QLabel(notesPanel);
    m_errorValue->setObjectName(QStringLiteral("bodyText"));
    m_errorValue->setWordWrap(true);
    notesLayout->addWidget(m_errorValue);

    notesLayout->addStretch(1);

    auto *restartButton = new QPushButton(QStringLiteral("Restart UDP Listener"), notesPanel);
    restartButton->setObjectName(QStringLiteral("restartButton"));
    connect(restartButton, &QPushButton::clicked, this, [this]() {
        if (m_controller) {
            m_controller->restart();
        }
    });
    notesLayout->addWidget(restartButton, 0, Qt::AlignLeft);

    auto *mapPanel = createPanel(QStringLiteral("mapPanel"));
    auto *mapLayout = new QVBoxLayout(mapPanel);
    mapLayout->setContentsMargins(20, 20, 20, 20);
    mapLayout->setSpacing(16);
    contentLayout->addWidget(mapPanel, 1);

    auto *mapHeader = new QHBoxLayout;
    mapHeader->setSpacing(16);
    mapLayout->addLayout(mapHeader);

    auto *mapTitleColumn = new QVBoxLayout;
    mapTitleColumn->setSpacing(4);
    mapHeader->addLayout(mapTitleColumn, 1);

    auto *mapTitle = new QLabel(QStringLiteral("Tactical Map"), mapPanel);
    mapTitle->setObjectName(QStringLiteral("sectionTitle"));
    mapTitleColumn->addWidget(mapTitle);

    auto *mapSubtitle = new QLabel(QStringLiteral("Simplified coordinate track for live vehicle movement and link monitoring."),
                                   mapPanel);
    mapSubtitle->setObjectName(QStringLiteral("bodyText"));
    mapTitleColumn->addWidget(mapSubtitle);

    auto *packetBadge = createPanel(QStringLiteral("packetBadge"));
    auto *packetLayout = new QVBoxLayout(packetBadge);
    packetLayout->setContentsMargins(18, 10, 18, 10);
    packetLayout->setSpacing(1);
    mapHeader->addWidget(packetBadge, 0, Qt::AlignTop);

    m_packetCountValue = new QLabel(QStringLiteral("0"), packetBadge);
    m_packetCountValue->setObjectName(QStringLiteral("packetValue"));
    packetLayout->addWidget(m_packetCountValue, 0, Qt::AlignHCenter);

    auto *packetCaption = new QLabel(QStringLiteral("Packets"), packetBadge);
    packetCaption->setObjectName(QStringLiteral("statusCaption"));
    packetLayout->addWidget(packetCaption, 0, Qt::AlignHCenter);

    m_mapWidget = new TelemetryMapWidget(m_controller, mapPanel);
    m_mapWidget->setObjectName(QStringLiteral("telemetryMap"));
    mapLayout->addWidget(m_mapWidget, 1);

    m_positionSummary = new QLabel(mapPanel);
    m_positionSummary->setObjectName(QStringLiteral("positionSummary"));
    mapLayout->addWidget(m_positionSummary);

    setStyleSheet(QStringLiteral(
        "QMainWindow { background-color: #06131d; }"
        "QWidget#centralRoot { background-color: #06131d; }"
        "QFrame#metricCard { background-color: #102433; border: 1px solid #23465f; border-radius: 24px; }"
        "QFrame#notesPanel { background-color: #153145; border: 1px solid #2a526d; border-radius: 24px; }"
        "QFrame#mapPanel { background-color: #0b1d2a; border: 1px solid #21455b; border-radius: 28px; }"
        "QFrame#statusBadge { background-color: #0e2231; border: 1px solid #21455b; border-radius: 18px; }"
        "QFrame#packetBadge { background-color: #102a3b; border: 1px solid #1f445b; border-radius: 16px; min-width: 120px; }"
        "QLabel#windowTitle { color: #f4f7fb; font-size: 30px; font-weight: 700; }"
        "QLabel#windowSubtitle { color: #8ea8bd; font-size: 14px; }"
        "QLabel#statusValue { color: #f4f7fb; font-size: 16px; font-weight: 700; }"
        "QLabel#statusCaption { color: #8ea8bd; font-size: 12px; }"
        "QLabel#metricLabel { color: #8ea8bd; font-size: 14px; }"
        "QLabel#metricValue { color: #f4f7fb; font-size: 30px; font-weight: 700; }"
        "QLabel#metricUnit { color: #67d3ff; font-size: 15px; }"
        "QLabel#sectionTitle { color: #f4f7fb; font-size: 22px; font-weight: 700; }"
        "QLabel#bodyText { color: #8ea8bd; font-size: 13px; }"
        "QLabel#bodyText[warningState=\"true\"] { color: #ffd36c; }"
        "QLabel#packetValue { color: #f4f7fb; font-size: 18px; font-weight: 700; }"
        "QLabel#positionSummary { color: #67d3ff; font-size: 13px; padding: 2px 4px; }"
        "QPushButton#restartButton { background-color: #1a4259; color: #f4f7fb; border: 1px solid #356988; border-radius: 16px; padding: 10px 18px; font-weight: 600; }"
        "QPushButton#restartButton:hover { background-color: #22536f; }"
        "QPushButton#restartButton:pressed { background-color: #16394d; }"));
}
