#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QScrollBar>
#include <QTextEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>

#ifdef _WIN32
#define strdup _strdup
#endif

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_client(nullptr)
    , m_connected(false)
{
    ui->setupUi(this);
    setWindowTitle("M-PLC Debug Tool - Communication SDK Tester");

    // Initialize LED styles
    m_ledOnStyle = "background-color: #4CAF50; border-radius: 10px; min-width: 20px; min-height: 20px;";
    m_ledOffStyle = "background-color: #9E9E9E; border-radius: 10px; min-width: 20px; min-height: 20px;";

    // Initialize LEDs (Y0-Y7)
    for (int i = 0; i < 8; i++) {
        QLabel* led = findChild<QLabel*>(QString("ledY%1").arg(i));
        if (led) led->setStyleSheet(m_ledOffStyle);
    }

    // Setup Register Results Table - Make it editable for batch write
    if (ui->twRegResults) {
        ui->twRegResults->setColumnCount(2);
        ui->twRegResults->setHorizontalHeaderLabels({"Address", "Value"});
        ui->twRegResults->horizontalHeader()->setStretchLastSection(true);
        ui->twRegResults->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    }

    // Setup Random Read Table
    if (ui->twRandomRead) {
        ui->twRandomRead->setColumnCount(4);
        ui->twRandomRead->setHorizontalHeaderLabels({"Item", "Type", "Address", "Value"});
        ui->twRandomRead->horizontalHeader()->setStretchLastSection(true);
        ui->twRandomRead->setSelectionBehavior(QAbstractItemView::SelectRows);
    }

    // Setup Random Write Table
    if (ui->twRandomWrite) {
        ui->twRandomWrite->setColumnCount(4);
        ui->twRandomWrite->setHorizontalHeaderLabels({"Item", "Type", "Address", "Value"});
        ui->twRandomWrite->horizontalHeader()->setStretchLastSection(true);
        ui->twRandomWrite->setSelectionBehavior(QAbstractItemView::SelectRows);
    }

    // Populate register addresses for combo box
    if (ui->cbRegAddress) {
        for (int i = 0; i < 100; i++) ui->cbRegAddress->addItem(QString("D%1").arg(i));
        ui->cbRegAddress->setCurrentText("D100");
    }

    // Setup discrete device types
    if (ui->cbDiscDevice) {
        ui->cbDiscDevice->addItem("X (Input)", 0x58);
        ui->cbDiscDevice->addItem("Y (Output)", 0x59);
        ui->cbDiscDevice->addItem("M (Internal)", 0x4D);
    }

    // Setup discrete value options
    if (ui->cbDiscValue) {
        ui->cbDiscValue->addItem("OFF", 0);
        ui->cbDiscValue->addItem("ON", 1);
    }

    // Setup control actions
    if (ui->cbCtrlAction) {
        ui->cbCtrlAction->addItem("DISABLE (Force OFF)", 0x01);
        ui->cbCtrlAction->addItem("ENABLE (Force ON)", 0x02);
        ui->cbCtrlAction->addItem("SET (Toggle ON)", 0x03);
        ui->cbCtrlAction->addItem("RESET (Toggle OFF)", 0x04);
    }

    // ==================== Connect Signals ====================
    // Connection
    connect(ui->btnConnect, &QPushButton::clicked, this, &MainWindow::onConnect);
    connect(ui->btnDisconnect, &QPushButton::clicked, this, &MainWindow::onDisconnect);

    // Register Operations
    connect(ui->btnRegRead, &QPushButton::clicked, this, &MainWindow::onReadRegister);
    connect(ui->btnRegWrite, &QPushButton::clicked, this, &MainWindow::onWriteRegister);
    connect(ui->btnBatchRead, &QPushButton::clicked, this, &MainWindow::onBatchRead);
    connect(ui->btnBatchWrite, &QPushButton::clicked, this, &MainWindow::onBatchWrite);

    // Discrete Operations
    connect(ui->btnDiscRead, &QPushButton::clicked, this, &MainWindow::onReadDiscrete);
    connect(ui->btnDiscWrite, &QPushButton::clicked, this, &MainWindow::onWriteDiscrete);
    connect(ui->btnBatchDiscRead, &QPushButton::clicked, this, &MainWindow::onBatchReadDiscrete);
    connect(ui->btnBatchDiscWrite, &QPushButton::clicked, this, &MainWindow::onBatchWriteDiscrete);

    // PLC Control
    connect(ui->btnGetStatus, &QPushButton::clicked, this, &MainWindow::onGetSystemStatus);
    connect(ui->btnRun, &QPushButton::clicked, this, &MainWindow::onSetRun);
    connect(ui->btnStop, &QPushButton::clicked, this, &MainWindow::onSetStop);
    connect(ui->btnCtrlExecute, &QPushButton::clicked, this, &MainWindow::onControlDiscrete);
    connect(ui->btnEnableStatus, &QPushButton::clicked, this, &MainWindow::onReadEnableStatus);

    // Diagnostics
    connect(ui->btnLoopback, &QPushButton::clicked, this, &MainWindow::onLoopbackTest);

    // Log
    connect(ui->btnClearLog, &QPushButton::clicked, this, &MainWindow::onClearLog);
    connect(ui->btnSaveLog, &QPushButton::clicked, this, &MainWindow::onSaveLog);
    connect(ui->chkAutoScroll, &QCheckBox::toggled, this, &MainWindow::onAutoScrollChanged);

    // Random Access
    if (ui->btnReadAdd) connect(ui->btnReadAdd, &QPushButton::clicked, this, &MainWindow::onReadAddItem);
    if (ui->btnReadRemove) connect(ui->btnReadRemove, &QPushButton::clicked, this, &MainWindow::onReadRemoveItem);
    if (ui->btnReadClear) connect(ui->btnReadClear, &QPushButton::clicked, this, &MainWindow::onReadClearItems);
    if (ui->btnRandomRead) connect(ui->btnRandomRead, &QPushButton::clicked, this, &MainWindow::onRandomRead);
    if (ui->btnWriteAdd) connect(ui->btnWriteAdd, &QPushButton::clicked, this, &MainWindow::onWriteAddItem);
    if (ui->btnWriteRemove) connect(ui->btnWriteRemove, &QPushButton::clicked, this, &MainWindow::onWriteRemoveItem);
    if (ui->btnWriteClear) connect(ui->btnWriteClear, &QPushButton::clicked, this, &MainWindow::onWriteClearItems);
    if (ui->btnRandomWrite) connect(ui->btnRandomWrite, &QPushButton::clicked, this, &MainWindow::onRandomWrite);
    if (ui->btnLoadReadTemplate) connect(ui->btnLoadReadTemplate, &QPushButton::clicked, this, &MainWindow::onLoadReadTemplate);
    if (ui->btnLoadWriteTemplate) connect(ui->btnLoadWriteTemplate, &QPushButton::clicked, this, &MainWindow::onLoadWriteTemplate);
    if (ui->btnClearBoth) connect(ui->btnClearBoth, &QPushButton::clicked, this, &MainWindow::onClearBoth);

    // Initialize client
    m_client = plc_client_create();
    if (m_client) {
        addLog("PLC client created", "INFO");
    } else {
        addLog("Failed to create client", "ERROR");
    }

    // Default params
    if (ui->leIp) m_params.ipAddress = strdup(ui->leIp->text().toUtf8().data());
    m_params.port = ui->sbPort ? ui->sbPort->value() : 501;
    m_params.timeoutMs = ui->sbTimeout ? ui->sbTimeout->value() : 3000;
    m_params.retryCount = ui->sbRetry ? ui->sbRetry->value() : 3;
    m_params.stationId = ui->sbStation ? ui->sbStation->value() : 1;

    // Add default random access items
    addDefaultReadItems();
    addDefaultWriteItems();

    addLog("Ready. Click Connect to begin.", "INFO");
}

MainWindow::~MainWindow()
{
    if (m_client) {
        if (m_connected) plc_client_disconnect(m_client);
        plc_client_destroy(m_client);
    }
    delete ui;
}

void MainWindow::addLog(const QString& message, const QString& level)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    if (ui->pteLog) {
        ui->pteLog->appendPlainText(QString("[%1] [%2] %3").arg(timestamp, level, message));
    }
    if (ui->chkAutoScroll && ui->chkAutoScroll->isChecked() && ui->pteLog) {
        QScrollBar* bar = ui->pteLog->verticalScrollBar();
        if (bar) bar->setValue(bar->maximum());
    }
}

void MainWindow::updateConnectionUI(bool connected)
{
    if (ui->lblStatus) {
        ui->lblStatus->setText(connected ? "Status: Connected" : "Status: Disconnected");
        ui->lblStatus->setStyleSheet(connected ? "color: green; font-weight: bold;" : "color: red; font-weight: bold;");
    }
}

void MainWindow::updateLedDisplay(const uint8_t* values)
{
    for (int i = 0; i < 8; i++) {
        QLabel* led = findChild<QLabel*>(QString("ledY%1").arg(i));
        if (led) led->setStyleSheet(values[i] ? m_ledOnStyle : m_ledOffStyle);
    }
}

// ==================== Connection ====================

void MainWindow::onConnect()
{
    if (!m_client) { addLog("Client not initialized", "ERROR"); return; }
    if (ui->leIp) m_params.ipAddress = strdup(ui->leIp->text().toUtf8().data());
    m_params.port = ui->sbPort ? ui->sbPort->value() : 501;
    m_params.timeoutMs = ui->sbTimeout ? ui->sbTimeout->value() : 3000;
    m_params.retryCount = ui->sbRetry ? ui->sbRetry->value() : 3;
    m_params.stationId = ui->sbStation ? ui->sbStation->value() : 1;

    addLog(QString("Connecting to %1:%2...").arg(m_params.ipAddress).arg(m_params.port), "INFO");
    if (plc_client_connect(m_client, &m_params) == 0) {
        m_connected = true;
        updateConnectionUI(true);
        addLog("✅ Connected successfully", "SUCCESS");
    } else {
        addLog(QString("❌ Connection failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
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

// ==================== Register Operations ====================

void MainWindow::onReadRegister()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    QString addrStr = ui->cbRegAddress ? ui->cbRegAddress->currentText() : "D100";
    int addr = addrStr.mid(1).toInt();
    uint16_t value;
    if (plc_client_read_register(m_client, addr, &value) == 0) {
        if (ui->leRegValue) ui->leRegValue->setText(QString::number(value));
        addLog(QString("✅ %1 = %2").arg(addrStr).arg(value), "SUCCESS");
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onWriteRegister()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    QString addrStr = ui->cbRegAddress ? ui->cbRegAddress->currentText() : "D100";
    int addr = addrStr.mid(1).toInt();
    uint16_t value = ui->leRegValue ? ui->leRegValue->text().toUShort() : 0;
    if (plc_client_write_register(m_client, addr, value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(addrStr).arg(value), "SUCCESS");
        // Verify
        uint16_t readBack;
        if (plc_client_read_register(m_client, addr, &readBack) == 0) {
            if (readBack == value) {
                addLog(QString("   Verification: Read back %1 - MATCH").arg(readBack), "SUCCESS");
            } else {
                addLog(QString("   Verification: Wrote %1, Read %2 - MISMATCH").arg(value).arg(readBack), "WARNING");
            }
        }
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onBatchRead()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    uint16_t start = ui->sbBatchStart ? ui->sbBatchStart->value() : 100;
    uint16_t count = ui->sbBatchCount ? ui->sbBatchCount->value() : 5;
    uint16_t values[64];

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

void MainWindow::onBatchWrite()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    if (!ui->twRegResults || ui->twRegResults->rowCount() == 0) {
        addLog("No data in results table. Click 'Batch Read' first to load values, then edit the Value column.", "WARNING");
        return;
    }

    int count = ui->twRegResults->rowCount();
    uint16_t start = 0;
    uint16_t values[64];

    // Get values from editable table
    for (int i = 0; i < count; i++) {
        QTableWidgetItem* addrItem = ui->twRegResults->item(i, 0);
        QTableWidgetItem* valItem = ui->twRegResults->item(i, 1);

        if (addrItem && valItem) {
            QString addrStr = addrItem->text();
            start = addrStr.mid(1).toInt();
            values[i] = valItem->text().toUShort();
        }
    }

    addLog(QString("Batch writing D%1-D%2...").arg(start).arg(start + count - 1), "INFO");

    if (plc_client_write_registers(m_client, start, count, values) == 0) {
        addLog("✅ Batch write successful", "SUCCESS");

        // Verify by reading back
        uint16_t readBack[64];
        if (plc_client_read_registers(m_client, start, count, readBack) == 0) {
            bool allMatch = true;
            for (int i = 0; i < count; i++) {
                if (readBack[i] != values[i]) allMatch = false;
                // Update table with verified values
                if (ui->twRegResults->item(i, 1)) {
                    ui->twRegResults->item(i, 1)->setText(QString::number(readBack[i]));
                }
            }
            if (allMatch) {
                addLog("   Verification: All values match!", "SUCCESS");
            } else {
                addLog("   Verification: Values mismatch detected", "WARNING");
            }
        }
    } else {
        addLog(QString("❌ Batch write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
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
    QString pattern = ui->lePattern ? ui->lePattern->text() : "10101010";
    uint8_t values[8];
    for (int i = 0; i < 8 && i < pattern.length(); i++) values[i] = (pattern.at(i) == '1') ? 1 : 0;
    if (plc_client_write_discrete_batch(m_client, 0x59, 0, 8, values) == 0) {
        updateLedDisplay(values);
        addLog(QString("✅ Pattern '%1' written to Y0-Y7").arg(pattern), "SUCCESS");
    } else {
        addLog(QString("❌ Batch write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

// ==================== PLC Control ====================

void MainWindow::onGetSystemStatus()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    PlcSystemStatus status;
    if (plc_client_get_system_status(m_client, &status) == 0) {
        QString text = QString(
                           "╔══════════════════════════════════════════════════════════════╗\n"
                           "║                    PLC SYSTEM STATUS                         ║\n"
                           "╠══════════════════════════════════════════════════════════════╣\n"
                           "║  RUN:              %1\n"
                           "║  Battery Low:      %2\n"
                           "║  Checksum Error:   %3\n"
                           "║  SD Card:          %4\n"
                           "║  WDT Timeout:      %5\n"
                           "║  ID Set:           %6\n"
                           "║  Emergency Stop:   %7\n"
                           "╚══════════════════════════════════════════════════════════════╝")
                           .arg(status.isRunning ? "RUNNING" : "STOPPED")
                           .arg(status.batteryLow ? "⚠️ WARNING" : "OK")
                           .arg(status.checksumError ? "❌ ERROR" : "OK")
                           .arg(status.memoryCardPresent ? "✅ Present" : "None")
                           .arg(status.watchdogTimeout ? "⚠️ TIMEOUT" : "OK")
                           .arg(status.idSet ? "✅ Set" : "Not Set")
                           .arg(status.emergencyStop ? "🛑 ACTIVE" : "Normal");

        if (ui->teStatus) ui->teStatus->setPlainText(text);
        addLog("System status retrieved", "SUCCESS");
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

// ==================== Diagnostics ====================

void MainWindow::onReadEnableStatus()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    uint8_t enabled[8];
    if (plc_client_read_enable_status(m_client, 0x59, 0, 8, enabled) == 0) {
        QString status;
        for (int i = 0; i < 8; i++) status += QString("Y%1:%2 ").arg(i).arg(enabled[i] ? "EN" : "DIS");
        addLog(QString("✅ %1").arg(status), "SUCCESS");
    } else {
        addLog("❌ Read enable status failed", "ERROR");
    }
}

void MainWindow::onLoopbackTest()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }
    QByteArray msg = ui->leLoopbackMsg ? ui->leLoopbackMsg->text().toUtf8() : QByteArray("Hello M-PLC!");
    uint8_t recvData[256];
    size_t recvLen;

    addLog(QString("Sending: %1").arg(QString(msg)), "INFO");

    if (plc_client_loopback_test(m_client, (uint8_t*)msg.data(), msg.size(), recvData, &recvLen) == 0) {
        QString received = QString::fromUtf8((char*)recvData, recvLen);
        if (ui->leLoopbackResult) ui->leLoopbackResult->setText(received);
        if (received == QString(msg)) {
            addLog(QString("✅ Loopback PASSED! Received: %1").arg(received), "SUCCESS");
        } else {
            addLog(QString("⚠️ Loopback: Sent '%1', Received '%2' - MISMATCH").arg(QString(msg), received), "WARNING");
        }
    } else {
        addLog(QString("❌ Loopback failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

// ==================== Random Read Functions ====================

void MainWindow::addDefaultReadItems()
{
    if (!ui->twRandomRead) return;

    ui->twRandomRead->setRowCount(0);
    addReadItemRow(1, "D (16-bit Register)", 100);
    addReadItemRow(2, "M (Internal Bit)", 50);
    addReadItemRow(3, "D (16-bit Register)", 200);
    addReadItemRow(4, "Y (Output Bit)", 10);
}

void MainWindow::addReadItemRow(int itemNum, const QString& type, int address)
{
    int row = ui->twRandomRead->rowCount();
    ui->twRandomRead->insertRow(row);

    // Item number
    QTableWidgetItem* itemNumItem = new QTableWidgetItem(QString::number(itemNum));
    itemNumItem->setFlags(itemNumItem->flags() & ~Qt::ItemIsEditable);
    ui->twRandomRead->setItem(row, 0, itemNumItem);

    // Type combo box
    QComboBox* typeCombo = new QComboBox();
    typeCombo->addItem("D (16-bit Register)", 0x44);
    typeCombo->addItem("R (16-bit Register)", 0x52);
    typeCombo->addItem("F (16-bit Register)", 0x46);
    typeCombo->addItem("DD (32-bit Double)", 0x4444);
    typeCombo->addItem("DR (32-bit Double)", 0x4452);
    typeCombo->addItem("DF (32-bit Double)", 0x4446);
    typeCombo->addItem("X (Input Bit)", 0x58);
    typeCombo->addItem("Y (Output Bit)", 0x59);
    typeCombo->addItem("M (Internal Bit)", 0x4D);
    typeCombo->addItem("S (Step Bit)", 0x53);

    int index = typeCombo->findText(type);
    if (index >= 0) typeCombo->setCurrentIndex(index);
    ui->twRandomRead->setCellWidget(row, 1, typeCombo);

    // Address spin box
    QSpinBox* addressSpin = new QSpinBox();
    addressSpin->setRange(0, 9999);
    addressSpin->setValue(address);
    ui->twRandomRead->setCellWidget(row, 2, addressSpin);

    // Value display (read-only)
    QLineEdit* valueEdit = new QLineEdit("");
    valueEdit->setReadOnly(true);
    ui->twRandomRead->setCellWidget(row, 3, valueEdit);
}

void MainWindow::onReadAddItem()
{
    int newItemNum = ui->twRandomRead->rowCount() + 1;
    addReadItemRow(newItemNum, "D (16-bit Register)", 0);
}

void MainWindow::onReadRemoveItem()
{
    int currentRow = ui->twRandomRead->currentRow();
    if (currentRow >= 0) {
        ui->twRandomRead->removeRow(currentRow);
        for (int i = 0; i < ui->twRandomRead->rowCount(); i++) {
            QTableWidgetItem* item = ui->twRandomRead->item(i, 0);
            if (item) item->setText(QString::number(i + 1));
        }
    }
}

void MainWindow::onReadClearItems()
{
    ui->twRandomRead->setRowCount(0);
}

void MainWindow::onRandomRead()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    int itemCount = ui->twRandomRead->rowCount();
    if (itemCount == 0) {
        addLog("No items to read", "WARNING");
        return;
    }

    if (itemCount > 64) {
        addLog("Maximum 64 items allowed", "ERROR");
        return;
    }

    addLog(QString("Performing random read on %1 items...").arg(itemCount), "INFO");

    RandomReadItem* items = new RandomReadItem[itemCount];
    RandomReadResult* results = new RandomReadResult[itemCount];

    for (int i = 0; i < itemCount; i++) {
        // Get type from combo box
        QComboBox* typeCombo = qobject_cast<QComboBox*>(ui->twRandomRead->cellWidget(i, 1));
        if (typeCombo) {
            items[i].deviceType = typeCombo->currentData().toUInt();
            uint32_t typeVal = items[i].deviceType;
            items[i].isBit = (typeVal == 0x58 || typeVal == 0x59 || typeVal == 0x4D || typeVal == 0x53);
        }

        // Get address
        QSpinBox* addressSpin = qobject_cast<QSpinBox*>(ui->twRandomRead->cellWidget(i, 2));
        if (addressSpin) {
            items[i].address = addressSpin->value();
        }
    }

    if (plc_client_random_read(m_client, items, itemCount, results) == 0) {
        addLog("✅ Random read successful!", "SUCCESS");

        for (int i = 0; i < itemCount; i++) {
            QLineEdit* valueEdit = qobject_cast<QLineEdit*>(ui->twRandomRead->cellWidget(i, 3));
            if (valueEdit) {
                valueEdit->setText(QString::number(results[i].value));
            }

            QComboBox* typeCombo = qobject_cast<QComboBox*>(ui->twRandomRead->cellWidget(i, 1));
            QString typeName = typeCombo ? typeCombo->currentText() : "Unknown";
            addLog(QString("   Item %1 (%2) Address %3: %4")
                       .arg(i+1).arg(typeName).arg(items[i].address).arg(results[i].value), "INFO");
        }
    } else {
        addLog(QString("❌ Random read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }

    delete[] items;
    delete[] results;
}

// ==================== Random Write Functions ====================

void MainWindow::addDefaultWriteItems()
{
    if (!ui->twRandomWrite) return;

    ui->twRandomWrite->setRowCount(0);
    addWriteItemRow(1, "D (16-bit Register)", 300, "9999");
    addWriteItemRow(2, "M (Internal Bit)", 100, "ON");
    addWriteItemRow(3, "Y (Output Bit)", 20, "OFF");
}

void MainWindow::addWriteItemRow(int itemNum, const QString& type, int address, const QString& value)
{
    int row = ui->twRandomWrite->rowCount();
    ui->twRandomWrite->insertRow(row);

    // Item number
    QTableWidgetItem* itemNumItem = new QTableWidgetItem(QString::number(itemNum));
    itemNumItem->setFlags(itemNumItem->flags() & ~Qt::ItemIsEditable);
    ui->twRandomWrite->setItem(row, 0, itemNumItem);

    // Type combo box
    QComboBox* typeCombo = new QComboBox();
    typeCombo->addItem("D (16-bit Register)", 0x44);
    typeCombo->addItem("R (16-bit Register)", 0x52);
    typeCombo->addItem("F (16-bit Register)", 0x46);
    typeCombo->addItem("DD (32-bit Double)", 0x4444);
    typeCombo->addItem("DR (32-bit Double)", 0x4452);
    typeCombo->addItem("DF (32-bit Double)", 0x4446);
    typeCombo->addItem("X (Input Bit)", 0x58);
    typeCombo->addItem("Y (Output Bit)", 0x59);
    typeCombo->addItem("M (Internal Bit)", 0x4D);
    typeCombo->addItem("S (Step Bit)", 0x53);

    int index = typeCombo->findText(type);
    if (index >= 0) typeCombo->setCurrentIndex(index);
    ui->twRandomWrite->setCellWidget(row, 1, typeCombo);

    // Address spin box
    QSpinBox* addressSpin = new QSpinBox();
    addressSpin->setRange(0, 9999);
    addressSpin->setValue(address);
    ui->twRandomWrite->setCellWidget(row, 2, addressSpin);

    // Value (editable)
    if (type.contains("Bit")) {
        QComboBox* valueCombo = new QComboBox();
        valueCombo->addItem("OFF", 0);
        valueCombo->addItem("ON", 1);
        int valIndex = valueCombo->findText(value);
        if (valIndex >= 0) valueCombo->setCurrentIndex(valIndex);
        ui->twRandomWrite->setCellWidget(row, 3, valueCombo);
    } else {
        QLineEdit* valueEdit = new QLineEdit(value);
        ui->twRandomWrite->setCellWidget(row, 3, valueEdit);
    }
}

void MainWindow::onWriteAddItem()
{
    int newItemNum = ui->twRandomWrite->rowCount() + 1;
    addWriteItemRow(newItemNum, "D (16-bit Register)", 0, "0");
}

void MainWindow::onWriteRemoveItem()
{
    int currentRow = ui->twRandomWrite->currentRow();
    if (currentRow >= 0) {
        ui->twRandomWrite->removeRow(currentRow);
        for (int i = 0; i < ui->twRandomWrite->rowCount(); i++) {
            QTableWidgetItem* item = ui->twRandomWrite->item(i, 0);
            if (item) item->setText(QString::number(i + 1));
        }
    }
}

void MainWindow::onWriteClearItems()
{
    ui->twRandomWrite->setRowCount(0);
}

void MainWindow::onRandomWrite()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    int itemCount = ui->twRandomWrite->rowCount();
    if (itemCount == 0) {
        addLog("No items to write", "WARNING");
        return;
    }

    if (itemCount > 32) {
        addLog("Maximum 32 items allowed for random write", "ERROR");
        return;
    }

    addLog(QString("Performing random write on %1 items...").arg(itemCount), "INFO");

    RandomWriteItem* items = new RandomWriteItem[itemCount];

    for (int i = 0; i < itemCount; i++) {
        // Get type from combo box
        QComboBox* typeCombo = qobject_cast<QComboBox*>(ui->twRandomWrite->cellWidget(i, 1));
        if (typeCombo) {
            items[i].deviceType = typeCombo->currentData().toUInt();
            uint32_t typeVal = items[i].deviceType;
            items[i].isBit = (typeVal == 0x58 || typeVal == 0x59 || typeVal == 0x4D || typeVal == 0x53);
        }

        // Get address
        QSpinBox* addressSpin = qobject_cast<QSpinBox*>(ui->twRandomWrite->cellWidget(i, 2));
        if (addressSpin) {
            items[i].address = addressSpin->value();
        }

        // Get value
        if (items[i].isBit) {
            QComboBox* valueCombo = qobject_cast<QComboBox*>(ui->twRandomWrite->cellWidget(i, 3));
            if (valueCombo) {
                items[i].value = valueCombo->currentData().toUInt();
            }
        } else {
            QLineEdit* valueEdit = qobject_cast<QLineEdit*>(ui->twRandomWrite->cellWidget(i, 3));
            if (valueEdit) {
                items[i].value = valueEdit->text().toUInt();
            }
        }

        QComboBox* typeCombo2 = qobject_cast<QComboBox*>(ui->twRandomWrite->cellWidget(i, 1));
        addLog(QString("   Writing %1 Address %2 = %3")
                   .arg(typeCombo2->currentText()).arg(items[i].address).arg(items[i].value), "INFO");
    }

    if (plc_client_random_write(m_client, items, itemCount) == 0) {
        addLog("✅ Random write successful! All items written in ONE request.", "SUCCESS");
    } else {
        addLog(QString("❌ Random write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }

    delete[] items;
}

// ==================== Template Functions ====================

void MainWindow::onLoadReadTemplate()
{
    addDefaultReadItems();
    addLog("Loaded default random read template", "INFO");
}

void MainWindow::onLoadWriteTemplate()
{
    addDefaultWriteItems();
    addLog("Loaded default random write template", "INFO");
}

void MainWindow::onClearBoth()
{
    if (ui->twRandomRead) ui->twRandomRead->setRowCount(0);
    if (ui->twRandomWrite) ui->twRandomWrite->setRowCount(0);
    addLog("Cleared all random access items", "INFO");
}

// ==================== Log Functions ====================

void MainWindow::onClearLog()
{
    if (ui->pteLog) ui->pteLog->clear();
    addLog("Log cleared", "INFO");
}

void MainWindow::onSaveLog()
{
    if (!ui->pteLog) return;

    QString file = QFileDialog::getSaveFileName(this, "Save Log", "", "Text Files (*.txt)");
    if (!file.isEmpty()) {
        QFile f(file);
        if (f.open(QIODevice::WriteOnly)) {
            f.write(ui->pteLog->toPlainText().toUtf8());
            f.close();
            addLog(QString("✅ Log saved to %1").arg(file), "SUCCESS");
        } else {
            addLog(QString("❌ Failed to save log to %1").arg(file), "ERROR");
        }
    }
}

void MainWindow::onAutoScrollChanged(bool checked)
{
    addLog(QString("Auto-scroll %1").arg(checked ? "enabled" : "disabled"), "INFO");
}
