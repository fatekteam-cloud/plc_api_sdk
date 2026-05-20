#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QScrollBar>
#include <QDateTime>
#include <QSerialPortInfo>
#include <QSerialPort>
#include <QCompleter>

#ifdef _WIN32
#define strdup _strdup
#include <windows.h>
#include <setupapi.h>
#include <devguid.h>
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

    // Initialize results table
    m_resultsHeaders = {"Address", "Type", "Value", "Status"};

    if (ui->twRegResults) {
        ui->twRegResults->setColumnCount(4);
        ui->twRegResults->setHorizontalHeaderLabels(m_resultsHeaders);
        ui->twRegResults->horizontalHeader()->setStretchLastSection(true);
    }

    // Populate combo boxes
    populateComPorts();

    // Setup signals
    setupUI();
    setupSignals();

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

    // Set default USB parameters
    m_usbParams.type = CONNECTION_USB;
    m_usbParams.timeoutMs = 3000;
    m_usbParams.retryCount = 3;
    m_usbParams.stationId = 1;
    strcpy(m_usbParams.connection.serial.portName, "COM3");
    m_usbParams.connection.serial.baudRate = 9600;
    m_usbParams.connection.serial.dataBits = 8;
    m_usbParams.connection.serial.stopBits = 1;
    m_usbParams.connection.serial.parity = 'N';

    // Set default UI values
    if (ui->sbTimeout) ui->sbTimeout->setValue(3000);
    if (ui->sbRetry) ui->sbRetry->setValue(3);
    if (ui->sbStation) ui->sbStation->setValue(1);
    if (ui->leIp) ui->leIp->setText("192.168.2.4");
    if (ui->sbPort) ui->sbPort->setValue(501);

    if (ui->sbSerialTimeout) ui->sbSerialTimeout->setValue(3000);
    if (ui->sbSerialRetry) ui->sbSerialRetry->setValue(3);
    if (ui->sbSerialStation) ui->sbSerialStation->setValue(1);

    if (ui->sbUsbTimeout) ui->sbUsbTimeout->setValue(3000);
    if (ui->sbUsbRetry) ui->sbUsbRetry->setValue(3);
    if (ui->sbUsbStation) ui->sbUsbStation->setValue(1);
    if (ui->cbUsbBaudRate) ui->cbUsbBaudRate->setCurrentText("9600");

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
    // Initially disable serial and USB group boxes
    if (ui->gbSerialParams) ui->gbSerialParams->setEnabled(false);
    if (ui->gbUsbParams) ui->gbUsbParams->setEnabled(false);
    if (ui->gbEthernetParams) ui->gbEthernetParams->setEnabled(true);
}

void MainWindow::setupSignals()
{
    // ==================== Connection Tab ====================
    if (ui->rbEthernet) connect(ui->rbEthernet, &QRadioButton::toggled, [this](bool checked) {
            if (checked) onConnectionTypeChanged(0);
        });
    if (ui->rbSerial) connect(ui->rbSerial, &QRadioButton::toggled, [this](bool checked) {
            if (checked) onConnectionTypeChanged(1);
        });
    if (ui->rbUsb) connect(ui->rbUsb, &QRadioButton::toggled, [this](bool checked) {
            if (checked) onConnectionTypeChanged(2);
        });
    if (ui->btnConnect) connect(ui->btnConnect, &QPushButton::clicked, this, &MainWindow::onConnect);
    if (ui->btnDisconnect) connect(ui->btnDisconnect, &QPushButton::clicked, this, &MainWindow::onDisconnect);
    if (ui->btnRefreshCom) connect(ui->btnRefreshCom, &QPushButton::clicked, this, &MainWindow::onRefreshSerialPorts);
    if (ui->btnRefreshUsb) connect(ui->btnRefreshUsb, &QPushButton::clicked, this, &MainWindow::onRefreshUsbDevices);

    // ==================== Register Tab ====================
    // 16-bit
    if (ui->btnReg16Read) connect(ui->btnReg16Read, &QPushButton::clicked, this, &MainWindow::onReadRegister16);
    if (ui->btnReg16Write) connect(ui->btnReg16Write, &QPushButton::clicked, this, &MainWindow::onWriteRegister16);
    if (ui->btnBatchRead) connect(ui->btnBatchRead, &QPushButton::clicked, this, &MainWindow::onBatchRead16);
    if (ui->btnBatchWrite) connect(ui->btnBatchWrite, &QPushButton::clicked, this, &MainWindow::onBatchWrite16);

    // 16-bit Word Devices
    if (ui->btnWord16Read) connect(ui->btnWord16Read, &QPushButton::clicked, this, &MainWindow::onReadWord16);
    if (ui->btnWord16Write) connect(ui->btnWord16Write, &QPushButton::clicked, this, &MainWindow::onWriteWord16);

    // 32-bit
    if (ui->btnReg32Read) connect(ui->btnReg32Read, &QPushButton::clicked, this, &MainWindow::onReadRegister32);
    if (ui->btnReg32Write) connect(ui->btnReg32Write, &QPushButton::clicked, this, &MainWindow::onWriteRegister32);

    // Extended 32-bit
    if (ui->btnReg32ExtRead) connect(ui->btnReg32ExtRead, &QPushButton::clicked, this, &MainWindow::onReadRegister32Ext);
    if (ui->btnReg32ExtWrite) connect(ui->btnReg32ExtWrite, &QPushButton::clicked, this, &MainWindow::onWriteRegister32Ext);

    // Float
    if (ui->btnFloatRead) connect(ui->btnFloatRead, &QPushButton::clicked, this, &MainWindow::onReadFloat);
    if (ui->btnFloatWrite) connect(ui->btnFloatWrite, &QPushButton::clicked, this, &MainWindow::onWriteFloat);

    // ==================== Discrete Tab ====================
    if (ui->btnDiscRead) connect(ui->btnDiscRead, &QPushButton::clicked, this, &MainWindow::onReadDiscrete);
    if (ui->btnDiscWrite) connect(ui->btnDiscWrite, &QPushButton::clicked, this, &MainWindow::onWriteDiscrete);
    if (ui->btnBatchDiscRead) connect(ui->btnBatchDiscRead, &QPushButton::clicked, this, &MainWindow::onBatchReadDiscrete);
    if (ui->btnBatchDiscWrite) connect(ui->btnBatchDiscWrite, &QPushButton::clicked, this, &MainWindow::onBatchWriteDiscrete);
    if (ui->btnEnableStatus) connect(ui->btnEnableStatus, &QPushButton::clicked, this, &MainWindow::onReadEnableStatus);

    // ==================== Control Tab ====================
    if (ui->btnGetStatus) connect(ui->btnGetStatus, &QPushButton::clicked, this, &MainWindow::onGetSystemStatus);
    if (ui->btnRun) connect(ui->btnRun, &QPushButton::clicked, this, &MainWindow::onSetRun);
    if (ui->btnStop) connect(ui->btnStop, &QPushButton::clicked, this, &MainWindow::onSetStop);
    if (ui->btnCtrlExecute) connect(ui->btnCtrlExecute, &QPushButton::clicked, this, &MainWindow::onControlDiscrete);

    // ==================== Random Tab ====================
    if (ui->btnRandomRead) connect(ui->btnRandomRead, &QPushButton::clicked, this, &MainWindow::onRandomRead);
    if (ui->btnRandomWrite) connect(ui->btnRandomWrite, &QPushButton::clicked, this, &MainWindow::onRandomWrite);

    // ==================== Diagnostics Tab ====================
    if (ui->btnLoopback) connect(ui->btnLoopback, &QPushButton::clicked, this, &MainWindow::onLoopbackTest);

    // ==================== Log Tab ====================
    if (ui->btnClearLog) connect(ui->btnClearLog, &QPushButton::clicked, this, &MainWindow::onClearLog);
    if (ui->btnSaveLog) connect(ui->btnSaveLog, &QPushButton::clicked, this, &MainWindow::onSaveLog);
    if (ui->chkAutoScroll) connect(ui->chkAutoScroll, &QCheckBox::toggled, this, &MainWindow::onAutoScrollChanged);
}

void MainWindow::populateComPorts()
{
    if (ui->cbComPort) {
        ui->cbComPort->clear();
        foreach (const QSerialPortInfo &port, QSerialPortInfo::availablePorts()) {
            ui->cbComPort->addItem(port.portName());
        }
        if (ui->cbComPort->count() == 0) {
            ui->cbComPort->addItem("COM1");
            ui->cbComPort->addItem("COM2");
            ui->cbComPort->addItem("COM3");
            ui->cbComPort->addItem("COM4");
        }
    }
}

void MainWindow::enumerateUsbDevices()
{
    if (!ui->cbUsbDevice) return;

    ui->cbUsbDevice->clear();

    int usbCount = 0;

    foreach (const QSerialPortInfo &port, QSerialPortInfo::availablePorts()) {
        // Try to identify USB devices
        bool isUsbDevice = false;
        QString description = port.description();
        QString manufacturer = port.manufacturer();
        QString systemLocation = port.systemLocation();

        // Check various indicators of USB device
        if (port.hasVendorIdentifier() || port.hasProductIdentifier()) {
            isUsbDevice = true;
        }
        if (description.contains("USB", Qt::CaseInsensitive) ||
            manufacturer.contains("USB", Qt::CaseInsensitive) ||
            systemLocation.contains("USB", Qt::CaseInsensitive)) {
            isUsbDevice = true;
        }

        if (isUsbDevice) {
            QString displayText = QString("%1")
            .arg(port.portName());

            if (!description.isEmpty()) {
                displayText += QString(" - %1").arg(description);
            } else if (!manufacturer.isEmpty()) {
                displayText += QString(" - %1").arg(manufacturer);
            }

            ui->cbUsbDevice->addItem(displayText, port.portName());
            usbCount++;

            addLog(QString("USB Device: %1 (VID:%2 PID:%3)")
                       .arg(port.portName())
                       .arg(port.vendorIdentifier(), 4, 16, QChar('0'))
                       .arg(port.productIdentifier(), 4, 16, QChar('0')), "INFO");
        }
    }

    if (usbCount > 0) {
        addLog(QString("Found %1 USB serial devices").arg(usbCount), "INFO");
    } else {
        addLog("No USB serial devices found. Connect USB-to-serial adapter and try again.", "WARNING");
        ui->cbUsbDevice->addItem("No USB devices found - Refresh", "");
    }
}

void MainWindow::onConnectionTypeChanged(int id)
{
    m_connectionType = id;

    // Enable/disable appropriate parameter group boxes
    if (ui->gbEthernetParams) ui->gbEthernetParams->setEnabled(id == 0);
    if (ui->gbSerialParams) ui->gbSerialParams->setEnabled(id == 1);
    if (ui->gbUsbParams) ui->gbUsbParams->setEnabled(id == 2);

    if (id == 0) {
        addLog("Connection type: Ethernet", "INFO");
    } else if (id == 1) {
        addLog("Connection type: Serial/COM", "INFO");
        populateComPorts();
    } else if (id == 2) {
        addLog("Connection type: USB", "INFO");
        enumerateUsbDevices();
    }
}

void MainWindow::onRefreshSerialPorts()
{
    populateComPorts();
    addLog("Serial ports refreshed", "INFO");
}

void MainWindow::onRefreshUsbDevices()
{
    enumerateUsbDevices();
    addLog("USB devices refreshed", "INFO");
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
        if (ui->sbPort) m_ethParams.port = ui->sbPort->value();
        if (ui->sbTimeout) m_ethParams.timeoutMs = ui->sbTimeout->value();
        if (ui->sbRetry) m_ethParams.retryCount = ui->sbRetry->value();
        if (ui->sbStation) m_ethParams.stationId = ui->sbStation->value();

        addLog(QString("Connecting via Ethernet to %1:%2...").arg(m_ethParams.ipAddress).arg(m_ethParams.port), "INFO");
        result = plc_client_connect(m_client, &m_ethParams);
    }
    else if (m_connectionType == 1) {
        // Serial connection
        if (ui->cbComPort) {
            strcpy(m_serialParams.connection.serial.portName, ui->cbComPort->currentText().toUtf8().data());
        }
        if (ui->cbBaudRate) m_serialParams.connection.serial.baudRate = ui->cbBaudRate->currentText().toInt();
        if (ui->cbDataBits) m_serialParams.connection.serial.dataBits = ui->cbDataBits->currentText().toInt();
        if (ui->cbStopBits) m_serialParams.connection.serial.stopBits = ui->cbStopBits->currentText().toInt();
        if (ui->cbParity) m_serialParams.connection.serial.parity = ui->cbParity->currentText().at(0).toLatin1();
        if (ui->sbSerialTimeout) m_serialParams.timeoutMs = ui->sbSerialTimeout->value();
        if (ui->sbSerialRetry) m_serialParams.retryCount = ui->sbSerialRetry->value();
        if (ui->sbSerialStation) m_serialParams.stationId = ui->sbSerialStation->value();

        addLog(QString("Connecting via Serial to %1 at %2 baud...")
                   .arg(m_serialParams.connection.serial.portName)
                   .arg(m_serialParams.connection.serial.baudRate), "INFO");
        result = plc_client_connect_ex(m_client, &m_serialParams);
    }
    else if (m_connectionType == 2) {
        // USB connection
        QString portName;
        if (ui->cbUsbDevice) {
            portName = ui->cbUsbDevice->currentData().toString();
            if (portName.isEmpty()) portName = ui->cbUsbDevice->currentText().split(" - ").first();
        }
        strcpy(m_usbParams.connection.serial.portName, portName.toUtf8().data());

        if (ui->cbUsbBaudRate) m_usbParams.connection.serial.baudRate = ui->cbUsbBaudRate->currentText().toInt();
        if (ui->sbUsbTimeout) m_usbParams.timeoutMs = ui->sbUsbTimeout->value();
        if (ui->sbUsbRetry) m_usbParams.retryCount = ui->sbUsbRetry->value();
        if (ui->sbUsbStation) m_usbParams.stationId = ui->sbUsbStation->value();

        m_usbParams.connection.serial.dataBits = 8;
        m_usbParams.connection.serial.stopBits = 1;
        m_usbParams.connection.serial.parity = 'N';

        addLog(QString("Connecting via USB to %1 at %2 baud...")
                   .arg(m_usbParams.connection.serial.portName)
                   .arg(m_usbParams.connection.serial.baudRate), "INFO");
        result = plc_client_connect_ex(m_client, &m_usbParams);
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
    if (ui->btnConnect) ui->btnConnect->setEnabled(!connected);
    if (ui->btnDisconnect) ui->btnDisconnect->setEnabled(connected);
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

void MainWindow::updateRegResultsTable(const QString& address, const QString& type, const QString& value, bool success)
{
    if (!ui->twRegResults) return;

    int row = ui->twRegResults->rowCount();
    ui->twRegResults->insertRow(row);
    ui->twRegResults->setItem(row, 0, new QTableWidgetItem(address));
    ui->twRegResults->setItem(row, 1, new QTableWidgetItem(type));
    ui->twRegResults->setItem(row, 2, new QTableWidgetItem(value));
    ui->twRegResults->setItem(row, 3, new QTableWidgetItem(success ? "✓ Success" : "✗ Failed"));

    if (success) {
        ui->twRegResults->item(row, 3)->setForeground(QColor("green"));
    } else {
        ui->twRegResults->item(row, 3)->setForeground(QColor("red"));
    }

    ui->twRegResults->resizeColumnsToContents();
    ui->twRegResults->scrollToBottom();
}

// ==================== 16-bit Register Operations ====================

void MainWindow::onReadRegister16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbReg16Device ? ui->cbReg16Device->currentText() : "D";
    uint16_t addr = ui->sbReg16Address ? ui->sbReg16Address->value() : 100;
    uint16_t value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_WORD, &value) == 0) {
        if (ui->leReg16Value) ui->leReg16Value->setText(QString::number(value));
        addLog(QString("✅ %1 = %2").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "16-bit", QString::number(value), true);
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "16-bit", "", false);
    }
}

void MainWindow::onWriteRegister16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbReg16Device ? ui->cbReg16Device->currentText() : "D";
    uint16_t addr = ui->sbReg16Address ? ui->sbReg16Address->value() : 100;
    uint16_t value = ui->leReg16Value ? ui->leReg16Value->text().toUShort() : 0;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_WORD, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "16-bit", QString::number(value), true);
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "16-bit", "", false);
    }
}

void MainWindow::onBatchRead16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    uint16_t start = ui->sbBatchStart ? ui->sbBatchStart->value() : 0;
    uint16_t count = ui->sbBatchCount ? ui->sbBatchCount->value() : 10;
    uint16_t values[64];

    if (count > 64) count = 64;

    if (plc_client_read_registers(m_client, start, count, values) == 0) {
        if (ui->twRegResults) {
            for (int i = 0; i < count; i++) {
                QString address = QString("D%1").arg(start + i);
                updateRegResultsTable(address, "16-bit", QString::number(values[i]), true);
            }
        }
        addLog(QString("✅ Batch read D%1-D%2 successful").arg(start).arg(start + count - 1), "SUCCESS");
    } else {
        addLog(QString("❌ Batch read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onBatchWrite16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    uint16_t start = ui->sbBatchStart ? ui->sbBatchStart->value() : 0;
    uint16_t count = ui->sbBatchCount ? ui->sbBatchCount->value() : 10;

    // For batch write, we would need a separate input method
    // This is a placeholder - you may want to implement a dialog
    addLog("Batch write: Please implement data input dialog", "WARNING");
}

// ==================== 16-bit Word Devices (WX/WY/WM/WS/WT/WC) ====================

void MainWindow::onReadWord16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbWord16Type ? ui->cbWord16Type->currentText() : "WX";
    uint16_t addr = ui->sbWord16Address ? ui->sbWord16Address->value() : 100;
    uint16_t value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_WORD, &value) == 0) {
        if (ui->leWord16Value) ui->leWord16Value->setText(QString::number(value));
        addLog(QString("✅ %1 = %2").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "16-bit Word", QString::number(value), true);
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "16-bit Word", "", false);
    }
}

void MainWindow::onWriteWord16()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbWord16Type ? ui->cbWord16Type->currentText() : "WY";
    uint16_t addr = ui->sbWord16Address ? ui->sbWord16Address->value() : 100;
    uint16_t value = ui->leWord16Value ? ui->leWord16Value->text().toUShort() : 0;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_WORD, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "16-bit Word", QString::number(value), true);
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "16-bit Word", "", false);
    }
}

// ==================== 32-bit Operations (DD/DR/DF) ====================

void MainWindow::onReadRegister32()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbReg32Type ? ui->cbReg32Type->currentText() : "DD";
    uint16_t addr = ui->sbReg32Address ? ui->sbReg32Address->value() : 100;
    uint32_t value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        if (ui->leReg32Value) ui->leReg32Value->setText(QString::number(value));
        addLog(QString("✅ %1 = %2 (0x%3)").arg(fullAddr).arg(value).arg(value, 8, 16, QChar('0')), "SUCCESS");
        updateRegResultsTable(fullAddr, "32-bit", QString::number(value), true);
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "32-bit", "", false);
    }
}

void MainWindow::onWriteRegister32()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbReg32Type ? ui->cbReg32Type->currentText() : "DD";
    uint16_t addr = ui->sbReg32Address ? ui->sbReg32Address->value() : 100;
    uint32_t value = ui->leReg32Value ? ui->leReg32Value->text().toUInt() : 0;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "32-bit", QString::number(value), true);
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "32-bit", "", false);
    }
}

// ==================== Extended 32-bit Operations ====================

void MainWindow::onReadRegister32Ext()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbReg32ExtType ? ui->cbReg32ExtType->currentText() : "DWX";
    uint16_t addr = ui->sbReg32ExtAddress ? ui->sbReg32ExtAddress->value() : 100;
    uint32_t value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        if (ui->leReg32ExtValue) ui->leReg32ExtValue->setText(QString::number(value));
        addLog(QString("✅ %1 = %2 (0x%3)").arg(fullAddr).arg(value).arg(value, 8, 16, QChar('0')), "SUCCESS");
        updateRegResultsTable(fullAddr, "32-bit Ext", QString::number(value), true);
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "32-bit Ext", "", false);
    }
}

void MainWindow::onWriteRegister32Ext()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbReg32ExtType ? ui->cbReg32ExtType->currentText() : "DWY";
    uint16_t addr = ui->sbReg32ExtAddress ? ui->sbReg32ExtAddress->value() : 100;
    uint32_t value = ui->leReg32ExtValue ? ui->leReg32ExtValue->text().toUInt() : 0;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "32-bit Ext", QString::number(value), true);
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "32-bit Ext", "", false);
    }
}

// ==================== Float Operations ====================

void MainWindow::onReadFloat()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbFloatType ? ui->cbFloatType->currentText() : "DD";
    uint16_t addr = ui->sbFloatAddress ? ui->sbFloatAddress->value() : 100;
    float value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_FLOAT, &value) == 0) {
        if (ui->leFloatValue) ui->leFloatValue->setText(QString::number(value, 'f', 6));
        addLog(QString("✅ %1 = %2").arg(fullAddr).arg(value, 0, 'f', 6), "SUCCESS");
        updateRegResultsTable(fullAddr, "Float", QString::number(value, 'f', 6), true);
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "Float", "", false);
    }
}

void MainWindow::onWriteFloat()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString device = ui->cbFloatType ? ui->cbFloatType->currentText() : "DD";
    uint16_t addr = ui->sbFloatAddress ? ui->sbFloatAddress->value() : 100;
    float value = ui->leFloatValue ? ui->leFloatValue->text().toFloat() : 0.0f;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_FLOAT, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value, 0, 'f', 6), "SUCCESS");
        updateRegResultsTable(fullAddr, "Float", QString::number(value, 'f', 6), true);
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "Float", "", false);
    }
}

// ==================== Discrete Operations ====================

void MainWindow::onReadDiscrete()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    uint8_t device = ui->cbDiscDevice ? ui->cbDiscDevice->currentData().toUInt() : 0x58;
    uint16_t addr = ui->sbDiscAddr ? ui->sbDiscAddr->value() : 0;
    uint8_t value;
    QString devName = ui->cbDiscDevice ? ui->cbDiscDevice->currentText() : "X";

    if (plc_client_read_discrete_single(m_client, device, addr, &value) == 0) {
        if (ui->cbDiscValue) ui->cbDiscValue->setCurrentIndex(value);
        addLog(QString("✅ %1%2 = %3").arg(devName).arg(addr).arg(value), "SUCCESS");
        updateRegResultsTable(QString("%1%2").arg(devName).arg(addr), "Discrete", value ? "ON" : "OFF", true);
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(QString("%1%2").arg(devName).arg(addr), "Discrete", "", false);
    }
}

void MainWindow::onWriteDiscrete()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    uint8_t device = ui->cbDiscDevice ? ui->cbDiscDevice->currentData().toUInt() : 0x59;
    uint16_t addr = ui->sbDiscAddr ? ui->sbDiscAddr->value() : 0;
    uint8_t value = ui->cbDiscValue ? ui->cbDiscValue->currentIndex() : 0;
    QString devName = ui->cbDiscDevice ? ui->cbDiscDevice->currentText() : "Y";

    if (plc_client_write_discrete_single(m_client, device, addr, value) == 0) {
        addLog(QString("✅ %1%2 = %3 written").arg(devName).arg(addr).arg(value), "SUCCESS");
        updateRegResultsTable(QString("%1%2").arg(devName).arg(addr), "Discrete", value ? "ON" : "OFF", true);
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(QString("%1%2").arg(devName).arg(addr), "Discrete", "", false);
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

        for (int i = 0; i < 8; i++) {
            updateRegResultsTable(QString("Y%1").arg(i), "Discrete", values[i] ? "ON" : "OFF", true);
        }
    } else {
        addLog(QString("❌ Batch read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onBatchWriteDiscrete()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QString pattern = ui->lePattern ? ui->lePattern->text() : "";
    uint8_t values[8];

    for (int i = 0; i < 8 && i < pattern.length(); i++) {
        values[i] = (pattern.at(i) == '1') ? 1 : 0;
    }

    if (plc_client_write_discrete_batch(m_client, 0x59, 0, 8, values) == 0) {
        updateLedDisplay(values);
        addLog(QString("✅ Pattern '%1' written to Y0-Y7").arg(pattern), "SUCCESS");

        for (int i = 0; i < 8; i++) {
            updateRegResultsTable(QString("Y%1").arg(i), "Discrete", values[i] ? "ON" : "OFF", true);
        }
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
            updateRegResultsTable(QString("Y%1 Enable").arg(i), "Status", enabled[i] ? "ENABLED" : "DISABLED", true);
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
                           "╔══════════════════════════════════════════════════════════════╗\n"
                           "║                      PLC SYSTEM STATUS                       ║\n"
                           "╠══════════════════════════════════════════════════════════════╣\n"
                           "║  RUN:           %1                                          ║\n"
                           "║  Battery Low:   %2                                          ║\n"
                           "║  Checksum Err:  %3                                          ║\n"
                           "║  SD Card:       %4                                          ║\n"
                           "║  WDT Timeout:   %5                                          ║\n"
                           "║  ID Set:        %6                                          ║\n"
                           "║  Emergency Stop:%7                                          ║\n"
                           "╚══════════════════════════════════════════════════════════════╝")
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
    uint16_t addr = ui->sbCtrlAddr ? ui->sbCtrlAddr->value() : 0;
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
    addLog("Reading: D100, M50, DD200, Y10", "INFO");

    RandomReadItem items[4];
    items[0].deviceType = 0x44; items[0].address = 100; items[0].isBit = 0;   // D100
    items[1].deviceType = 0x4D; items[1].address = 50;  items[1].isBit = 1;   // M50
    items[2].deviceType = 0x4444; items[2].address = 200; items[2].isBit = 0;  // DD200
    items[3].deviceType = 0x59; items[3].address = 10;  items[3].isBit = 1;   // Y10

    RandomReadResult results[4];

    if (plc_client_random_read(m_client, items, 4, results) == 0) {
        addLog("✅ Random read successful:", "SUCCESS");
        addLog(QString("  D100  = %1").arg(results[0].value), "INFO");
        addLog(QString("  M50   = %1 (%2)").arg(results[1].value).arg(results[1].value ? "ON" : "OFF"), "INFO");
        addLog(QString("  DD200 = %1 (0x%2)").arg(results[2].value).arg(results[2].value, 8, 16, QChar('0')), "INFO");
        addLog(QString("  Y10   = %1 (%2)").arg(results[3].value).arg(results[3].value ? "ON" : "OFF"), "INFO");

        updateRegResultsTable("D100", "Random", QString::number(results[0].value), true);
        updateRegResultsTable("M50", "Random", results[1].value ? "ON" : "OFF", true);
        updateRegResultsTable("DD200", "Random", QString::number(results[2].value), true);
        updateRegResultsTable("Y10", "Random", results[3].value ? "ON" : "OFF", true);
    } else {
        addLog(QString("❌ Random read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

void MainWindow::onRandomWrite()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    addLog("=== Random Mixed Write (CMD 49H) ===", "INFO");
    addLog("Writing: D300=9999, M100=ON, Y20=OFF, DD400=0x12345678", "INFO");

    RandomWriteItem items[4];
    items[0].deviceType = 0x44; items[0].address = 300; items[0].isBit = 0; items[0].value = 9999;
    items[1].deviceType = 0x4D; items[1].address = 100; items[1].isBit = 1; items[1].value = 1;
    items[2].deviceType = 0x59; items[2].address = 20;  items[2].isBit = 1; items[2].value = 0;
    items[3].deviceType = 0x4444; items[3].address = 400; items[3].isBit = 0; items[3].value = 0x12345678;

    if (plc_client_random_write(m_client, items, 4) == 0) {
        addLog("✅ Random write successful!", "SUCCESS");
        addLog("  D300=9999, M100=ON, Y20=OFF, DD400=0x12345678 written in one request", "INFO");
    } else {
        addLog(QString("❌ Random write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
    }
}

// ==================== Diagnostics Tab ====================

void MainWindow::onLoopbackTest()
{
    if (!m_connected) { addLog("Not connected", "ERROR"); return; }

    QByteArray msg = ui->leLoopbackMsg ? ui->leLoopbackMsg->text().toUtf8() : QByteArray("Hello M-PLC!");
    uint8_t recvData[256];
    size_t recvLen;

    addLog(QString("Loopback test - Sending: %1").arg(QString(msg)), "INFO");

    if (plc_client_loopback_test(m_client, (uint8_t*)msg.data(), msg.size(), recvData, &recvLen) == 0) {
        QString received = QString::fromUtf8((char*)recvData, recvLen);
        if (ui->leLoopbackResult) ui->leLoopbackResult->setText(received);
        addLog(QString("✅ Received: %1").arg(received), "SUCCESS");

        if (received == QString(msg)) {
            addLog("✅ Loopback PASSED! Data matches.", "SUCCESS");
        } else {
            addLog("⚠️ Loopback completed but data mismatch", "WARNING");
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
