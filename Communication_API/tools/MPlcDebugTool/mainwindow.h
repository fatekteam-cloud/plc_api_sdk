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

/* The tool is compiled once (FATEK_BUILD_BINARY) and loads whichever protocol
 * DLL is present at run time through function pointers. Binary is used here
 * only because both headers declare identical struct layouts. */
#include "plc_client_binary.h"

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
    void onReadRegister16();
    void onWriteRegister16();
    void onReadWord16();
    void onWriteWord16();
    void onBatchRead16();
    void onBatchWrite16();
    void onBatchRead32();
    void onBatchWrite32();
    void onReadRegister32();
    void onWriteRegister32();
    void onReadRegister32Ext();
    void onWriteRegister32Ext();
    void onReadFloat();
    void onWriteFloat();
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
    void onEnableAll();
    void onDisableAll();

    // ==================== Control Tab ====================
    void onGetSystemStatus();
    void onSetRun();
    void onSetStop();
    void onControlDiscrete();

    // ==================== Random Tab ====================
    // Existing
    void onRandomRead();
    void onRandomWrite();

    // NEW: Template buttons
    void onLoadReadTemplate();
    void onLoadWriteTemplate();
    void onClearBoth();

    // NEW: Read table operations (already have buttons)
    void onReadAdd();
    void onReadRemove();
    void onReadClear();

    // NEW: Write table operations (already have buttons)
    void onWriteAdd();
    void onWriteRemove();
    void onWriteClear();

    // ==================== Diagnostics Tab ====================
    void onLoopbackTest();

    // ==================== Log Tab ====================
    void onClearLog();
    void onSaveLog();
    void onAutoScrollChanged(bool checked);
    void onPatternTextChanged(const QString& text);

    // ==================== Helper Functions ====================
    void addLog(const QString& message, const QString& level = "INFO");
    void updateConnectionUI(bool connected);
    void updateLedDisplay(const uint8_t* values);
    void updateRegResultsTable(const QString& address, const QString& type, const QString& value, bool success);
    void updateDiscreteTab(uint8_t deviceType, uint16_t address, uint8_t value);
    void populateComPorts();
    void enumerateUsbDevices();

private:
    Ui::MainWindow *ui;

    PlcClient* m_client;
    bool m_connected;

    // Protocol selection: 0 = MPLC (Binary / M-series), 1 = FBs  (ASCII / FBs-series)
    int m_protocol = -1;

    bool selectProtocolAtStartup();
    void applyProtocolToUI();

    ConnectionParams m_ethParams;
    ExtendedConnectionParams m_serialParams;
    ExtendedConnectionParams m_usbParams;
    int m_connectionType;

    QString m_ledOnStyle;
    QString m_ledOffStyle;
    QStringList m_resultsHeaders;

    void setupUI();
    void setupSignals();
    uint32_t getDeviceCodeFromString(const QString& deviceStr);

    // Random Tab helper functions
    QStringList getDeviceTypeNames();
    uint32_t getDeviceTypeCodeFromName(const QString& name);
    bool isBitDevice(uint32_t deviceType);
    bool is32BitDevice(uint32_t deviceType);
    QComboBox* createTypeComboBox(const QString& currentType, uint32_t deviceType);

    // Status bar helper functions
    void showStatusBarMessage(const QString& message, bool success);
    void showStatusBarSuccess(const QString& message);
    void showStatusBarError(const QString& message);
    void showStatusBarInfo(const QString& message);
};

#endif // MAINWINDOW_H
