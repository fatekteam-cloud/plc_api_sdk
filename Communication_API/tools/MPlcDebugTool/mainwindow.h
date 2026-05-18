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

    // ==================== Register Tab ====================
    void onReadRegister16();
    void onWriteRegister16();
    void onBatchRead16();
    void onBatchWrite16();
    void onReadRegister32();
    void onWriteRegister32();
    void onReadFloat();
    void onWriteFloat();

    // ==================== Discrete Tab ====================
    void onReadDiscrete();
    void onWriteDiscrete();
    void onBatchReadDiscrete();
    void onBatchWriteDiscrete();
    void onReadEnableStatus();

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

private:
    Ui::MainWindow *ui;

    // PLC Client
    PlcClient* m_client;
    bool m_connected;

    // Connection parameters
    ConnectionParams m_ethParams;
    ExtendedConnectionParams m_serialParams;
    int m_connectionType;  // 0=Ethernet, 1=Serial

    // LED styles
    QString m_ledOnStyle;
    QString m_ledOffStyle;

    // Setup functions
    void setupUI();
    void createConnectionTab();
    void createRegisterTab();
    void createDiscreteTab();
    void createControlTab();
    void createRandomTab();
    void createDiagnosticsTab();
    void createLogTab();
};

#endif // MAINWINDOW_H
