#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QScrollBar>
#include <QDateTime>

#ifdef _WIN32
#define strdup _strdup
#endif

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_client(nullptr)
    , m_connected(false)
    , m_connectionType(0)
{
    ui->setupUi(this);

    // LED styles
    m_ledOnStyle = "background-color: #4CAF50; border-radius: 10px; min-width: 20px; min-height: 20px;";
    m_ledOffStyle = "background-color: #9E9E9E; border-radius: 10px; min-width: 20px; min-height: 20px;";

    // Initialize LEDs
    for (int i = 0; i < 8; i++) {
        QLabel* led = findChild<QLabel*>(QString("ledY%1").arg(i));
        if (led) led->setStyleSheet(m_ledOffStyle);
    }

    // Initialize tables
    if (ui->twRegResults) {
        ui->twRegResults->setColumnCount(2);
        ui->twRegResults->setHorizontalHeaderLabels({"Address", "Value"});
    }

    // Populate register addresses
    if (ui->cbRegAddress) {
        for (int i = 0; i < 100; i++) {
            ui->cbRegAddress->addItem(QString("D%1").arg(i));
        }
        ui->cbRegAddress->setCurrentText("D100");
    }

    // Populate 32-bit addresses
    if (ui->cbReg32Address) {
        for (int i = 0; i < 100; i++) {
            ui->cbReg32Address->addItem(QString("DD%1").arg(i));
        }
        ui->cbReg32Address->setCurrentText("DD100");
    }

    // Populate float addresses
    if (ui->cbFloatAddress) {
        for (int i = 0; i < 100; i++) {
            ui->cbFloatAddress->addItem(QString("DD%1").arg(i));
        }
        ui->cbFloatAddress->setCurrentText("DD100");
    }

    // Populate device types for discrete
    if (ui->cbDiscDevice) {
        ui->cbDiscDevice->addItem("X (Input)", 0x58);
        ui->cbDiscDevice->addItem("Y (Output)", 0x59);
        ui->cbDiscDevice->addItem("M (Internal)", 0x4D);
        ui->cbDiscDevice->addItem("S (Step)", 0x53);
        ui->cbDiscDevice->addItem("T (Timer)", 0x54);
        ui->cbDiscDevice->addItem("C (Counter)", 0x43);
    }

    // Populate discrete actions
    if (ui->cbCtrlAction) {
        ui->cbCtrlAction->addItem("DISABLE", 0x01);
        ui->cbCtrlAction->addItem("ENABLE", 0x02);
        ui->cbCtrlAction->addItem("SET", 0x03);
        ui->cbCtrlAction->addItem("RESET", 0x04);
    }

    // Connect signals
    setupUI();

    // Initialize client
    m_client = plc_client_create();
    if (m_client) {
        addLog("PLC client created", "INFO");
    } else {
        addLog("Failed to create client", "ERROR");
    }

    // Set default Ethernet parameters
    m_ethParams.ipAddress = strdup("192.168.2.4");
    m_ethParams.port = 501;
    m_ethParams.timeoutMs = 3000;
    m_ethParams.retryCount = 3;
    m_ethParams.stationId = 1;

    // Set default Serial parameters
    m_serialParams.type = CONNECTION_SERIAL;
    m_serialParams.timeoutMs = 3000;
    m_serialParams.retryCount = 3;
    m_serialParams.stationId = 1;
    strcpy(m_serialParams.connection.serial.portName, "COM1");
    m_serialParams.connection.serial.baudRate = 9600;
    m_serialParams.connection.serial.dataBits = 8;
    m_serialParams.connection.serial.stopBits = 1;
    m_serialParams.connection.serial.parity = 'N';

    addLog("Ready. Select connection type and click Connect.", "INFO");
}

MainWindow::~MainWindow()
{
    if (m_client) {
        if (m_connected) plc_client_disconnect(m_client);
        plc_client_destroy(m_client);
    }
    delete ui;
}

void MainWindow::setupUI()
{
    // Connection tab connections
    if (ui->rbEthernet) connect(ui->rbEthernet, &QRadioButton::toggled, [this](bool checked) {
            if (checked) onConnectionTypeChanged(0);
        });
    if (ui->rbSerial) connect(ui->rbSerial, &QRadioButton::toggled, [this](bool checked) {
            if (checked) onConnectionTypeChanged(1);
        });
    if (ui->btnConnect) connect(ui->btnConnect, &QPushButton::clicked, this, &MainWindow::onConnect);
    if (ui->btnDisconnect) connect(ui->btnDisconnect, &QPushButton::clicked, this, &MainWindow::onDisconnect);

    // Register tab connections
    if (ui->btnRegRead) connect(ui->btnRegRead, &QPushButton::clicked, this, &MainWindow::onReadRegister16);
    if (ui->btnRegWrite) connect(ui->btnRegWrite, &QPushButton::clicked, this, &MainWindow::onWriteRegister16);
    if (ui->btnBatchRead) connect(ui->btnBatchRead, &QPushButton::clicked, this, &MainWindow::onBatchRead16);
    if (ui->btnBatchWrite) connect(ui->btnBatchWrite, &QPushButton::clicked, this, &MainWindow::onBatchWrite16);
    if (ui->btnReg32Read) connect(ui->btnReg32Read, &QPushButton::clicked, this, &MainWindow::onReadRegister32);
    if (ui->btnReg32Write) connect(ui->btnReg32Write, &QPushButton::clicked, this, &MainWindow::onWriteRegister32);
    if (ui->btnFloatRead) connect(ui->btnFloatRead, &QPushButton::clicked, this, &MainWindow::onReadFloat);
    if (ui->btnFloatWrite) connect(ui->btnFloatWrite, &QPushButton::clicked, this, &MainWindow::onWriteFloat);

    // Discrete tab connections
    if (ui->btnDiscRead) connect(ui->btnDiscRead, &QPushButton::clicked, this, &MainWindow::onReadDiscrete);
    if (ui->btnDiscWrite) connect(ui->btnDiscWrite, &QPushButton::clicked, this, &MainWindow::onWriteDiscrete);
    if (ui->btnBatchDiscRead) connect(ui->btnBatchDiscRead, &QPushButton::clicked, this, &MainWindow::onBatchReadDiscrete);
    if (ui->btnBatchDiscWrite) connect(ui->btnBatchDiscWrite, &QPushButton::clicked, this, &MainWindow::onBatchWriteDiscrete);
    if (ui->btnEnableStatus) connect(ui->btnEnableStatus, &QPushButton::clicked, this, &MainWindow::onReadEnableStatus);

    // Control tab connections
    if (ui->btnGetStatus) connect(ui->btnGetStatus, &QPushButton::clicked, this, &MainWindow::onGetSystemStatus);
    if (ui->btnRun) connect(ui->btnRun, &QPushButton::clicked, this, &MainWindow::onSetRun);
    if (ui->btnStop) connect(ui->btnStop, &QPushButton::clicked, this, &MainWindow::onSetStop);
    if (ui->btnCtrlExecute) connect(ui->btnCtrlExecute, &QPushButton::clicked, this, &MainWindow::onControlDiscrete);

    // Random tab connections
    if (ui->btnRandomRead) connect(ui->btnRandomRead, &QPushButton::clicked, this, &MainWindow::onRandomRead);
    if (ui->btnRandomWrite) connect(ui->btnRandomWrite, &QPushButton::clicked, this, &MainWindow::onRandomWrite);

    // Diagnostics tab connections
    if (ui->btnLoopback) connect(ui->btnLoopback, &QPushButton::clicked, this, &MainWindow::onLoopbackTest);

    // Log tab connections
    if (ui->btnClearLog) connect(ui->btnClearLog, &QPushButton::clicked, this, &MainWindow::onClearLog);
    if (ui->btnSaveLog) connect(ui->btnSaveLog, &QPushButton::clicked, this, &MainWindow::onSaveLog);
    if (ui->chkAutoScroll) connect(ui->chkAutoScroll, &QCheckBox::toggled, this, &MainWindow::onAutoScrollChanged);
}

void MainWindow::onConnectionTypeChanged(int id)
{
    m_connectionType = id;
    if (id == 0) {
        addLog("Connection type: Ethernet", "INFO");
        ui->gbEthernetParams->setEnabled(true);
        ui->gbSerialParams->setEnabled(false);
    } else {
        addLog("Connection type: Serial/COM", "INFO");
        ui->gbEthernetParams->setEnabled(false);
        ui->gbSerialParams->setEnabled(true);
    }
}

void MainWindow::onConnect()
{
    if (!m_client) {
        addLog("Client not initialized", "ERROR");
        return;
    }

    int result = -1;

    if (m_connectionType == 0) {
        // Ethernet connection
        if (ui->leIp) m_ethParams.ipAddress = strdup(ui->leIp->text().toUtf8().data());
        m_ethParams.port = ui->sbPort ? ui->sbPort->value() : 501;
        m_ethParams.timeoutMs = ui->sbTimeout ? ui->sbTimeout->value() : 3000;
        m_ethParams.retryCount = ui->sbRetry ? ui->sbRetry->value() : 3;
        m_ethParams.stationId = ui->sbStation ? ui->sbStation->value() : 1;

        addLog(QString("Connecting via Ethernet to %1:%2...").arg(m_ethParams.ipAddress).arg(m_ethParams.port), "INFO");
        result = plc_client_connect(m_client, &m_ethParams);
    } else {
        // Serial connection
        if (ui->cbComPort) m_serialParams.connection.serial.portName[0] = '\0';
        strcpy(m_serialParams.connection.serial.portName, ui->cbComPort->currentText().toUtf8().data());
        m_serialParams.connection.serial.baudRate = ui->cbBaudRate->currentText().toInt();
        m_serialParams.connection.serial.dataBits = ui->cbDataBits->currentText().toInt();
        m_serialParams.connection.serial.stopBits = ui->cbStopBits->currentText().toInt();
        m_serialParams.connection.serial.parity = ui->cbParity->currentText().at(0).toLatin1();
        m_serialParams.timeoutMs = ui->sbSerialTimeout ? ui->sbSerialTimeout->value() : 3000;
        m_serialParams.retryCount = ui->sbSerialRetry ? ui->sbSerialRetry->value() : 3;
        m_serialParams.stationId = ui->sbSerialStation ? ui->sbSerialStation->value() : 1;

        addLog(QString("Connecting via Serial to %1 at %2 baud...")
                   .arg(m_serialParams.connection.serial.portName)
                   .arg(m_serialParams.connection.serial.baudRate), "INFO");
        result = plc_client_connect_ex(m_client, &m_serialParams);
    }

    if (result == 0) {
        m_connected = true;
        updateConnectionUI(true);
        addLog("✅ Connected successfully!", "SUCCESS");
    } else {
        m_connected = false;
        addLog(QString("❌ Connection failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateConnectionUI(false);
    }
}

void MainWindow::onDisconnect()
{
    if (m_connected && m_client) {
        plc_client_disconnect(m_client);
        m_connected = false;
        updateConnectionUI(false);
        addLog("Disconnected", "INFO");
    }
}

void MainWindow::updateConnectionUI(bool connected)
{
    if (ui->lblStatus) {
        ui->lblStatus->setText(connected ? "Status: Connected" : "Status: Disconnected");
        ui->lblStatus->setStyleSheet(connected ? "color: green; font-weight: bold;" : "color: red; font-weight: bold;");
    }
}

void MainWindow::addLog(const QString& message, const QString& level)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    if (ui->pteLog) {
        ui->pteLog->appendPlainText(QString("[%1] [%2] %3").arg(timestamp).arg(level).arg(message));
    }
    if (ui->chkAutoScroll && ui->chkAutoScroll->isChecked() && ui->pteLog) {
        QScrollBar* bar = ui->pteLog->verticalScrollBar();
        if (bar) bar->setValue(bar->maximum());
    }
}

void MainWindow::updateLedDisplay(const uint8_t* values)
{
    for (int i = 0; i < 8; i++) {
        QLabel* led = findChild<QLabel*>(QString("ledY%1").arg(i));
        if (led) led->setStyleSheet(values[i] ? m_ledOnStyle : m_ledOffStyle);
    }
}

// ==================== Register Operations ====================

void MainWindow::onReadRegister16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString addrStr = ui->cbRegAddress->currentText();
    int addr = addrStr.mid(1).toInt();
    uint16_t value;

    if (plc_client_read_register(m_client, addr, &value) == 0) {
        if (ui->leRegValue) ui->leRegValue->setText(QString::number(value));
        addLog(QString("✅ %1 = %2").arg(addrStr).arg(value), "SUCCESS");
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onWriteRegister16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString addrStr = ui->cbRegAddress->currentText();
    int addr = addrStr.mid(1).toInt();
    uint16_t value = ui->leRegValue->text().toUShort();

    if (plc_client_write_register(m_client, addr, value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(addrStr).arg(value), "SUCCESS");
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onBatchRead16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    uint16_t start = ui->sbBatchStart->value();
    uint16_t count = ui->sbBatchCount->value();
    uint16_t values[64];

    if (count > 64) count = 64;

    if (plc_client_read_registers(m_client, start, count, values) == 0) {
        if (ui->twRegResults) {
            ui->twRegResults->setRowCount(count);
            for (int i = 0; i < count; i++) {
                ui->twRegResults->setItem(i, 0, new QTableWidgetItem(QString("D%1").arg(start + i)));
                ui->twRegResults->setItem(i, 1, new QTableWidgetItem(QString::number(values[i])));
            }
            ui->twRegResults->resizeColumnsToContents();
        }
        addLog(QString("✅ Batch read D%1-D%2 successful").arg(start).arg(start + count - 1), "SUCCESS");
    } else {
        addLog(QString("❌ Batch read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onBatchWrite16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    if (!ui->twRegResults) return;

    int count = ui->twRegResults->rowCount();
    if (count == 0) {
        addLog("No data in table. Use Batch Read first.", "WARNING");
        return;
    }

    uint16_t start = ui->sbBatchStart->value();
    uint16_t values[64];

    for (int i = 0; i < count && i < 64; i++) {
        QTableWidgetItem* item = ui->twRegResults->item(i, 1);
        if (item) values[i] = item->text().toUShort();
    }

    if (plc_client_write_registers(m_client, start, count, values) == 0) {
        addLog("✅ Batch write successful", "SUCCESS");
    } else {
        addLog(QString("❌ Batch write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

// ==================== 32-bit Operations ====================

void MainWindow::onReadRegister32()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString addrStr = ui->cbReg32Address->currentText();
    int addr = addrStr.mid(2).toInt();
    uint32_t value;
    char fullAddr[20];
    sprintf(fullAddr, "DD%d", addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        if (ui->leReg32Value) ui->leReg32Value->setText(QString::number(value));
        addLog(QString("✅ %1 = %2 (0x%3)").arg(fullAddr).arg(value).arg(value, 8, 16, QChar('0')), "SUCCESS");
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onWriteRegister32()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString addrStr = ui->cbReg32Address->currentText();
    int addr = addrStr.mid(2).toInt();
    uint32_t value = ui->leReg32Value->text().toUInt();
    char fullAddr[20];
    sprintf(fullAddr, "DD%d", addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value), "SUCCESS");
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

// ==================== Float Operations ====================

void MainWindow::onReadFloat()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString addrStr = ui->cbFloatAddress->currentText();
    int addr = addrStr.mid(2).toInt();
    float value;
    char fullAddr[20];
    sprintf(fullAddr, "DD%d", addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_FLOAT, &value) == 0) {
        if (ui->leFloatValue) ui->leFloatValue->setText(QString::number(value, 'f', 6));
        addLog(QString("✅ %1 = %2").arg(fullAddr).arg(value, 0, 'f', 6), "SUCCESS");
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onWriteFloat()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString addrStr = ui->cbFloatAddress->currentText();
    int addr = addrStr.mid(2).toInt();
    float value = ui->leFloatValue->text().toFloat();
    char fullAddr[20];
    sprintf(fullAddr, "DD%d", addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_FLOAT, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value, 0, 'f', 6), "SUCCESS");
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}
// ==================== Discrete Operations ====================

void MainWindow::onReadDiscrete()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    uint8_t device = ui->cbDiscDevice ? ui->cbDiscDevice->currentData().toUInt() : 0x58;
    uint16_t addr = ui->sbDiscAddr ? ui->sbDiscAddr->value() : 0;
    uint8_t value;
    if (plc_client_read_discrete_single(m_client, device, addr, &value) == 0) {
        if (ui->cbDiscValue) ui->cbDiscValue->setCurrentIndex(value);
        addLog(QString("✅ %1%2 = %3").arg(ui->cbDiscDevice->currentText()).arg(addr).arg(value), "SUCCESS");
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onWriteDiscrete()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    uint8_t device = ui->cbDiscDevice ? ui->cbDiscDevice->currentData().toUInt() : 0x59;
    uint16_t addr = ui->sbDiscAddr ? ui->sbDiscAddr->value() : 10;
    uint8_t value = ui->cbDiscValue ? ui->cbDiscValue->currentIndex() : 1;
    if (plc_client_write_discrete_single(m_client, device, addr, value) == 0) {
        addLog(QString("✅ %1%2 = %3 written").arg(ui->cbDiscDevice->currentText()).arg(addr).arg(value), "SUCCESS");
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onBatchReadDiscrete()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    uint8_t values[8];
    if (plc_client_read_discrete_batch(m_client, 0x59, 0, 8, values) == 0) {
        QString pattern;
        for (int i = 0; i < 8; i++) pattern += QString::number(values[i]);
        if (ui->lePattern) ui->lePattern->setText(pattern);
        updateLedDisplay(values);
        addLog(QString("✅ Y0-Y7: %1").arg(pattern), "SUCCESS");
    } else {
        addLog(QString("❌ Batch read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onBatchWriteDiscrete()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString pattern = ui->lePattern->text();
    uint8_t values[8];

    for (int i = 0; i < 8 && i < pattern.length(); i++) {
        values[i] = (pattern.at(i) == '1') ? 1 : 0;
    }

    if (plc_client_write_discrete_batch(m_client, 0x59, 0, 8, values) == 0) {
        updateLedDisplay(values);
        addLog(QString("✅ Pattern '%1' written to Y0-Y7").arg(pattern), "SUCCESS");
    } else {
        addLog(QString("❌ Batch write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onReadEnableStatus()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    uint8_t enabled[8];
    if (plc_client_read_enable_status(m_client, 0x59, 0, 8, enabled) == 0) {
        QString status;
        for (int i = 0; i < 8; i++) {
            status += QString("Y%1:%2 ").arg(i).arg(enabled[i] ? "EN" : "DIS");
        }
        addLog(QString("✅ Enable Status: %1").arg(status), "SUCCESS");
    } else {
        addLog(QString("❌ Read enable status failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

// ==================== Control Tab ====================

void MainWindow::onGetSystemStatus()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    PlcSystemStatus status;
    if (plc_client_get_system_status(m_client, &status) == 0) {
        QString text = QString(
                           "PLC SYSTEM STATUS\n"
                           "┌─────────────────────────────────────────┐\n"
                           "│ RUN:           %1\n"
                           "│ Battery Low:   %2\n"
                           "│ Checksum Err:  %3\n"
                           "│ SD Card:       %4\n"
                           "│ WDT Timeout:   %5\n"
                           "│ ID Set:        %6\n"
                           "│ Emergency Stop:%7\n"
                           "└─────────────────────────────────────────┘")
                           .arg(status.isRunning ? "RUNNING" : "STOPPED")
                           .arg(status.batteryLow ? "WARNING" : "OK")
                           .arg(status.checksumError ? "ERROR" : "OK")
                           .arg(status.memoryCardPresent ? "Present" : "None")
                           .arg(status.watchdogTimeout ? "TIMEOUT" : "OK")
                           .arg(status.idSet ? "Set" : "Not Set")
                           .arg(status.emergencyStop ? "ACTIVE" : "Normal");
        if (ui->teStatus) ui->teStatus->setPlainText(text);
        addLog("✅ System status retrieved", "SUCCESS");
    } else {
        addLog(QString("❌ Get status failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onSetRun()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    if (plc_client_set_run_stop(m_client, 1) == 0) {
        addLog("✅ PLC RUNNING", "SUCCESS");
    } else {
        addLog("❌ Failed to start PLC", "ERROR");
    }
}

void MainWindow::onSetStop()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    if (plc_client_set_run_stop(m_client, 0) == 0) {
        addLog("⚠️ PLC STOPPED", "WARNING");
    } else {
        addLog("❌ Failed to stop PLC", "ERROR");
    }
}

void MainWindow::onControlDiscrete()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    uint16_t addr = ui->sbCtrlAddr ? ui->sbCtrlAddr->value() : 10;
    uint8_t action = ui->cbCtrlAction ? ui->cbCtrlAction->currentData().toUInt() : 0x03;
    if (plc_client_control_discrete(m_client, 0x59, addr, action) == 0) {
        addLog(QString("✅ %1 command sent to Y%2").arg(ui->cbCtrlAction->currentText()).arg(addr), "SUCCESS");
    } else {
        addLog("❌ Control failed", "ERROR");
    }
}


// ==================== Random Tab ====================

void MainWindow::onRandomRead()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    addLog("=== Random Mixed Read (CMD 48H) ===", "INFO");
    addLog("Reading: D100, M50, D200, Y10", "INFO");

    RandomReadItem items[4];
    items[0].deviceType = 0x44; items[0].address = 100; items[0].isBit = 0;
    items[1].deviceType = 0x4D; items[1].address = 50;  items[1].isBit = 1;
    items[2].deviceType = 0x44; items[2].address = 200; items[2].isBit = 0;
    items[3].deviceType = 0x59; items[3].address = 10;  items[3].isBit = 1;

    RandomReadResult results[4];

    if (plc_client_random_read(m_client, items, 4, results) == 0) {
        addLog("✅ Random read successful:", "SUCCESS");
        addLog(QString("  D100 = %1").arg(results[0].value), "INFO");
        addLog(QString("  M50  = %1 (%2)").arg(results[1].value).arg(results[1].value ? "ON" : "OFF"), "INFO");
        addLog(QString("  D200 = %1").arg(results[2].value), "INFO");
        addLog(QString("  Y10  = %1 (%2)").arg(results[3].value).arg(results[3].value ? "ON" : "OFF"), "INFO");
    } else {
        addLog(QString("❌ Random read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onRandomWrite()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    addLog("=== Random Mixed Write (CMD 49H) ===", "INFO");
    addLog("Writing: D300=9999, M100=ON, Y20=OFF", "INFO");

    RandomWriteItem items[3];
    items[0].deviceType = 0x44; items[0].address = 300; items[0].isBit = 0; items[0].value = 9999;
    items[1].deviceType = 0x4D; items[1].address = 100; items[1].isBit = 1; items[1].value = 1;
    items[2].deviceType = 0x59; items[2].address = 20;  items[2].isBit = 1; items[2].value = 0;

    if (plc_client_random_write(m_client, items, 3) == 0) {
        addLog("✅ Random write successful!", "SUCCESS");
        addLog("  D300=9999, M100=ON, Y20=OFF written in one request", "INFO");
    } else {
        addLog(QString("❌ Random write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

// ==================== Diagnostics Tab ====================

void MainWindow::onLoopbackTest()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QByteArray msg = ui->leLoopbackMsg->text().toUtf8();
    uint8_t recvData[256];
    size_t recvLen;

    addLog(QString("Loopback test - Sending: %1").arg(QString(msg)), "INFO");

    if (plc_client_loopback_test(m_client, (uint8_t*)msg.data(), msg.size(), recvData, &recvLen) == 0) {
        QString received = QString::fromUtf8((char*)recvData, recvLen);
        if (ui->leLoopbackResult) ui->leLoopbackResult->setText(received);
        addLog(QString("✅ Received: %1").arg(received), received == QString(msg) ? "SUCCESS" : "WARNING");
        if (received == QString(msg)) {
            addLog("✅ Loopback PASSED! Data matches.", "SUCCESS");
        } else {
            addLog("❌ Loopback FAILED! Data mismatch.", "ERROR");
        }
    } else {
        addLog(QString("❌ Loopback failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

// ==================== Log Tab ====================

void MainWindow::onClearLog()
{
    if (ui->pteLog) ui->pteLog->clear();
    addLog("Log cleared", "INFO");
}

void MainWindow::onSaveLog()
{
    if (!ui->pteLog) return;

    QString fileName = QFileDialog::getSaveFileName(this, "Save Log", "", "Text Files (*.txt)");
    if (!fileName.isEmpty()) {
        QFile file(fileName);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(ui->pteLog->toPlainText().toUtf8());
            file.close();
            addLog(QString("✅ Log saved to: %1").arg(fileName), "INFO");
        }
    }
}

void MainWindow::onAutoScrollChanged(bool checked)
{
    addLog(QString("Auto-scroll %1").arg(checked ? "enabled" : "disabled"), "INFO");
}
