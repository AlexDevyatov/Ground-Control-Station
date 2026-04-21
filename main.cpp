#include <QGuiApplication>
#include <QMetaType>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "telemetrycontroller.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Mini GCS"));
    app.setOrganizationName(QStringLiteral("PetProject"));

    qRegisterMetaType<TelemetryPacket>("TelemetryPacket");

    QQmlApplicationEngine engine;
    TelemetryController telemetryController;

    engine.rootContext()->setContextProperty(QStringLiteral("telemetryController"), &telemetryController);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule("untitled", "Main");

    return QCoreApplication::exec();
}
