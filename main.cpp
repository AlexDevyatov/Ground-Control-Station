#include <QApplication>
#include <QMetaType>

#include "mainwindow.h"
#include "telemetrycontroller.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Mini GCS"));
    app.setOrganizationName(QStringLiteral("PetProject"));

    qRegisterMetaType<TelemetryPacket>("TelemetryPacket");

    TelemetryController telemetryController;
    MainWindow window(&telemetryController);

    window.show();

    return app.exec();
}
