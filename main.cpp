#include "mainwindow.h"
#include <QApplication>
#include <QMessageBox>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Lui");
    try {
        MainWindow window;
        window.show();
        return app.exec();
    } catch (const std::exception &error) {
        QMessageBox::critical(nullptr, "Cannot start Lui", QString::fromUtf8(error.what()));
        return 1;
    }
}
