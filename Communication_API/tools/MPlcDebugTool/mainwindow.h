#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QMutex>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QRadioButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QSerialPortInfo>
#include <QSerialPort>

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
    // ==================== Connection Tab ====================
    void onConnectionTypeChanged(int id);
    void onConnect();
    void onDisconnect();
    void onRefreshSerialPorts();
    void onRefreshUsbDevices();

    // ==================== Register Tab ====================
    // 16-bit
    void onReadRegister16();
    void onWriteRegister16();

    // 16-bit Word Devices (WX/WY/WM/WS/WT/WC/RT/RC)
    void onReadWord16();
    void onWriteWord16();

    // Batch 16-bit (Updated with device type selector)
    void onBatchRead16();
    void onBatchWrite16();

    // Batch 32-bit (NEW)
    void onBatchRead32();
    void onBatchWrite32();

    // 32-bit (DD/DR/DF)
    void onReadRegister32();
    void onWriteRegister32();

    // Extended 32-bit (DWX/DWY/DWM/DWS/DWT/DWC/DRT/DRC)
    void onReadRegister32Ext();
    void onWriteRegister32Ext();

    // Float Operations
    void onReadFloat();
    void onWriteFloat();

    // String Address Batch (NEW)
    void onStringAdd();
    void onStringRemove();
    void onStringClear();
    void onStringBatchRead();

    // ==================== Discrete Tab ====================
    void onReadDiscrete();
    void onWriteDiscrete();
    void onBatchReadDiscrete();
    void onBatchWriteDiscrete();
    void onReadEnableStatus();
    void onEnableAll();      // NEW
    void onDisableAll();     // NEW

    // ==================== Control Tab ====================
    void onGetSystemStatus();
    void onSetRun();
    void onSetStop();
    void onControlDiscrete();

    // ==================== Random Tab ====================
    void onRandomRead();
    void onRandomWrite();

    // ==================== Diagnostics Tab ====================
    void onLoopbackTest();

    // ==================== Log Tab ====================
    void onClearLog();
    void onSaveLog();
    void onAutoScrollChanged(bool checked);

    // ==================== Helper Functions ====================
    void addLog(const QString& message, const QString& level = "INFO");
    void updateConnectionUI(bool connected);
    void updateLedDisplay(const uint8_t* values);
    void updateRegResultsTable(const QString& address, const QString& type, const QString& value, bool success);
    void populateComPorts();
    void enumerateUsbDevices();

private:
    Ui::MainWindow *ui;

    // PLC Client
    PlcClient* m_client;
    bool m_connected;

    // Connection parameters
    ConnectionParams m_ethParams;
    ExtendedConnectionParams m_serialParams;
    ExtendedConnectionParams m_usbParams;
    int m_connectionType;  // 0=Ethernet, 1=Serial, 2=USB

    // LED styles
    QString m_ledOnStyle;
    QString m_ledOffStyle;

    // Results table headers
    QStringList m_resultsHeaders;

    // Setup functions
    void setupUI();
    void setupSignals();

    // Helper to get device code from string
    uint32_t getDeviceCodeFromString(const QString& deviceStr);
};

#endif // MAINWINDOW_H
