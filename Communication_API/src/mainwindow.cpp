#include "mainwindow.h"
#include "QScrollBar"
#include "./ui_mainwindow.h"
#include "core/Logger.h"
#include "utils/settingsmanager.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(&Logger::instance(),&Logger::logMessage,this,[this](QString msg, int){
        ui->txtLogViewer->appendPlainText(msg);
        if (ui->chkAutoScroll->isChecked()){
            ui->txtLogViewer->verticalScrollBar()->setValue(ui->txtLogViewer->verticalScrollBar()->maximum());
        }
    }
    );
    Logger::instance().log(
        Logger::LogLevel::Info,
        "Application started"
        );

    auto& settings =
        SettingsManager::instance();

    if (!settings.getValue(
                     "connection/ip"
                     ).isValid())
    {
        settings.setValue(
            "connection/ip",
            "192.168.0.10"
            );

        settings.setValue(
            "connection/port",
            502
            );

        settings.setValue(
            "connection/protocol",
            "ModbusTCP"
            );

        settings.setValue(
            "communication/timeout",
            3000
            );

        settings.setValue(
            "communication/retries",
            3
            );

        settings.sync();
    }
    setupUIComponents();
}

void MainWindow::setupUIComponents(){
    ui->txtIpAddress->setText(SettingsManager::instance().getValue( "connection/ip", "192.168.0.10").toString());
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btnConnect_clicked()
{
    auto& settings =
        SettingsManager::instance();

    settings.setValue(
        "connection/ip",
        ui->txtIpAddress->text()
        );

    settings.setValue(
        "connection/port",
        ui->spnPort->value()
        );

    settings.sync();

    Logger::instance().log(
        Logger::LogLevel::Info,
        "Connection settings saved"
        );
}
