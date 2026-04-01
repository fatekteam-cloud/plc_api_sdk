#include "mainwindow.h"
#include "utils/SettingsManager.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(
        Qt::AA_EnableHighDpiScaling
        );

    QCoreApplication::setAttribute(
        Qt::AA_UseHighDpiPixmaps
        );

    QApplication a(argc, argv);
    SettingsManager::instance().initialize();
    Logger::instance().log(
        Logger::LogLevel::Info,
        "SettingsManager initialized"
        );

    MainWindow w;
    w.show();
    return a.exec();
}
