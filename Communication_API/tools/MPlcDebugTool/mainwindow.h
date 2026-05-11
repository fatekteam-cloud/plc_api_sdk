#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QDateTime>
#include "plc_client.h"
#include "fatek_protocol.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Connection
    void onConnect();
    void onDisconnect();

    // Register
    void onReadRegister();
    void onWriteRegister();
    void onBatchRead();
    void onBatchWrite();

    // Discrete
    void onReadDiscrete();
    void onWriteDiscrete();
    void onBatchReadDiscrete();
    void onBatchWriteDiscrete();

    // Random Access Slots
    void onReadAddItem();
    void onReadRemoveItem();
    void onReadClearItems();
    void onRandomRead();
    void onWriteAddItem();
    void onWriteRemoveItem();
    void onWriteClearItems();
    void onRandomWrite();
    void onLoadReadTemplate();
    void onLoadWriteTemplate();
    void onClearBoth();

    // Control
    void onGetSystemStatus();
    void onSetRun();
    void onSetStop();
    void onControlDiscrete();

    // Diagnostics
    void onReadEnableStatus();
    void onLoopbackTest();

    // Log
    void onClearLog();
    void onSaveLog();
    void onAutoScrollChanged(bool checked);

    void addLog(const QString& message, const QString& level = "INFO");
    void updateConnectionUI(bool connected);
    void updateLedDisplay(const uint8_t* values);

private:
    Ui::MainWindow *ui;
    PlcClient* m_client;
    bool m_connected;
    ConnectionParams m_params;
    QString m_ledOnStyle;
    QString m_ledOffStyle;

    void addDefaultReadItems();
    void addReadItemRow(int itemNum, const QString& type, int address);
    void addDefaultWriteItems();
    void addWriteItemRow(int itemNum, const QString& type, int address, const QString& value);
};

#endif // MAINWINDOW_H
