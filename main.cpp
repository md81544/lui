#include "mainwindow.h"
#include <QApplication>
#include <QMessageBox>
#include <QSettings>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Lui");
    QApplication::setOrganizationName("Lui");
    try {
        QSettings settings;
        MainWindow window;
        window.restoreGeometry(settings.value("window/geometry").toByteArray());
        QObject::connect(&app, &QCoreApplication::aboutToQuit, &window, [&] {
            settings.setValue("window/geometry", window.saveGeometry());
        });
        window.show();
        return app.exec();
    } catch (const std::exception &error) {
        QMessageBox::critical(nullptr, "Cannot start Lui", QString::fromUtf8(error.what()));
        return 1;
    }
}
