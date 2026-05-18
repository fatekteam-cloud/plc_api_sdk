#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("M-PLC Debug Tool");
    a.setApplicationVersion("1.0.1");
    a.setOrganizationName("Fatek Automation");

    MainWindow w;
    w.show();
    return a.exec();
}
