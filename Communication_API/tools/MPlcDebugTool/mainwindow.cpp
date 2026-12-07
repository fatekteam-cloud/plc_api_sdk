#include "mainwindow.h"
#include "sdkloader.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QScrollBar>
#include <QDateTime>
#include <QSerialPortInfo>
#include <QSerialPort>
#include <QCompleter>
#include <QLineEdit>
#include <QTimer>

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
    // ---- 1. Load the SDK from the exe's own folder ----
    QString loadErr;
    if (!sdkLoad(&loadErr)) {
        QMessageBox::critical(nullptr, "M-PLC Debug Tool",
                              "Failed to load the SDK:\n\n" + loadErr +
                                  "\n\nMake sure client_lib.dll is next to MPlcDebugTool.exe.");
        std::exit(1);
    }

    // ---- 2. Detect which protocol DLL is present ----
    if (!selectProtocolAtStartup()) {
        sdkUnload();
        std::exit(0);  // user cancelled
    }

    ui->setupUi(this);
    applyProtocolToUI();

    // LED styles
    m_ledOnStyle = "background-color: #4CAF50; border-radius: 10px; min-width: 20px; min-height: 20px;";
    m_ledOffStyle = "background-color: #9E9E9E; border-radius: 10px; min-width: 20px; min-height: 20px;";

    // Initialize LEDs
    for (int i = 0; i < 8; i++) {
        QLabel* led = findChild<QLabel*>(QString("ledY%1").arg(i));
        if (led) led->setStyleSheet(m_ledOffStyle);
    }

    // Initialize results table
    m_resultsHeaders = QStringList{"Address", "Type", "Value", "Status"};

    if (ui->twRegResults) {
        ui->twRegResults->setColumnCount(4);
        ui->twRegResults->setHorizontalHeaderLabels(m_resultsHeaders);
        ui->twRegResults->horizontalHeader()->setStretchLastSection(true);
    }

    // Initialize String Batch table
    if (ui->twStringBatch) {
        ui->twStringBatch->setColumnCount(2);
        ui->twStringBatch->setHorizontalHeaderLabels({"Address", "Value"});
        ui->twStringBatch->horizontalHeader()->setStretchLastSection(true);
    }

    // Initialize Random Read table
    if (ui->twRandomRead) {
        ui->twRandomRead->setColumnCount(4);
        ui->twRandomRead->setHorizontalHeaderLabels({"Item", "Type", "Address", "Value"});
        ui->twRandomRead->horizontalHeader()->setStretchLastSection(true);
    }

    // Initialize Random Write table
    if (ui->twRandomWrite) {
        ui->twRandomWrite->setColumnCount(4);
        ui->twRandomWrite->setHorizontalHeaderLabels({"Item", "Type", "Address", "Value"});
        ui->twRandomWrite->horizontalHeader()->setStretchLastSection(true);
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

    // Set default batch 32-bit values
    if (ui->sbBatch32Start) ui->sbBatch32Start->setValue(100);
    if (ui->sbBatch32Count) ui->sbBatch32Count->setValue(4);

    // Set up 8-character limit for pattern input
    if (ui->lePattern) {
        ui->lePattern->setMaxLength(8);
        ui->lePattern->setPlaceholderText("8-bit pattern (e.g., 10101010)");
        // Add input validation
        connect(ui->lePattern, &QLineEdit::textChanged, this, &MainWindow::onPatternTextChanged);
    }

    // Set initial group box status messages
    if (ui->gbSingleDisc) {
        ui->gbSingleDisc->setTitle("Single Discrete - Ready");
    }
    if (ui->gbSingleDiscrete) {
        ui->gbSingleDiscrete->setTitle("Single Discrete Control - Ready");
    }

    // Initialize status bar
    if (ui->Main_statusbar) {
        ui->Main_statusbar->showMessage("Ready", 3000);
    }

    addLog("Ready. Select connection type and click Connect.", "INFO");
}

MainWindow::~MainWindow()
{
    if (m_client) {
        if (m_connected) plc_client_disconnect(m_client);
        plc_client_destroy(m_client);
    }
    delete ui;
    sdkUnload();
}

// ==================== Status Bar Helper Functions ====================

void MainWindow::showStatusBarMessage(const QString& message, bool success)
{
    if (!ui->Main_statusbar) return;

    QString style = success ?
                        "QLabel { color: #4CAF50; font-weight: bold; }" :
                        "QLabel { color: #f44336; font-weight: bold; }";

    ui->Main_statusbar->setStyleSheet(style);
    ui->Main_statusbar->showMessage(message, 1500);

    // Reset style after message clears
    QTimer::singleShot(1500, this, [this]() {
        if (ui->Main_statusbar) {
            ui->Main_statusbar->setStyleSheet("");
        }
    });
}

void MainWindow::showStatusBarSuccess(const QString& message)
{
    showStatusBarMessage("✅ " + message, true);
}

void MainWindow::showStatusBarError(const QString& message)
{
    showStatusBarMessage("❌ " + message, false);
}

void MainWindow::showStatusBarInfo(const QString& message)
{
    if (!ui->Main_statusbar) return;
    ui->Main_statusbar->setStyleSheet("QLabel { color: #2196F3; font-weight: bold; }");
    ui->Main_statusbar->showMessage("ℹ️ " + message, 1500);
    QTimer::singleShot(1500, this, [this]() {
        if (ui->Main_statusbar) {
            ui->Main_statusbar->setStyleSheet("");
        }
    });
}

void MainWindow::setupUI()
{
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
    if (ui->btnReg16Read) connect(ui->btnReg16Read, &QPushButton::clicked, this, &MainWindow::onReadRegister16);
    if (ui->btnReg16Write) connect(ui->btnReg16Write, &QPushButton::clicked, this, &MainWindow::onWriteRegister16);
    if (ui->btnWord16Read) connect(ui->btnWord16Read, &QPushButton::clicked, this, &MainWindow::onReadWord16);
    if (ui->btnWord16Write) connect(ui->btnWord16Write, &QPushButton::clicked, this, &MainWindow::onWriteWord16);
    if (ui->btnBatchRead) connect(ui->btnBatchRead, &QPushButton::clicked, this, &MainWindow::onBatchRead16);
    if (ui->btnBatchWrite) connect(ui->btnBatchWrite, &QPushButton::clicked, this, &MainWindow::onBatchWrite16);
    if (ui->btnBatch32Read) connect(ui->btnBatch32Read, &QPushButton::clicked, this, &MainWindow::onBatchRead32);
    if (ui->btnBatch32Write) connect(ui->btnBatch32Write, &QPushButton::clicked, this, &MainWindow::onBatchWrite32);
    if (ui->btnReg32Read) connect(ui->btnReg32Read, &QPushButton::clicked, this, &MainWindow::onReadRegister32);
    if (ui->btnReg32Write) connect(ui->btnReg32Write, &QPushButton::clicked, this, &MainWindow::onWriteRegister32);
    if (ui->btnReg32ExtRead) connect(ui->btnReg32ExtRead, &QPushButton::clicked, this, &MainWindow::onReadRegister32Ext);
    if (ui->btnReg32ExtWrite) connect(ui->btnReg32ExtWrite, &QPushButton::clicked, this, &MainWindow::onWriteRegister32Ext);
    if (ui->btnFloatRead) connect(ui->btnFloatRead, &QPushButton::clicked, this, &MainWindow::onReadFloat);
    if (ui->btnFloatWrite) connect(ui->btnFloatWrite, &QPushButton::clicked, this, &MainWindow::onWriteFloat);
    if (ui->btnStringAdd) connect(ui->btnStringAdd, &QPushButton::clicked, this, &MainWindow::onStringAdd);
    if (ui->btnStringRemove) connect(ui->btnStringRemove, &QPushButton::clicked, this, &MainWindow::onStringRemove);
    if (ui->btnStringClear) connect(ui->btnStringClear, &QPushButton::clicked, this, &MainWindow::onStringClear);
    if (ui->btnStringBatchRead) connect(ui->btnStringBatchRead, &QPushButton::clicked, this, &MainWindow::onStringBatchRead);

    // ==================== Discrete Tab ====================
    if (ui->btnDiscRead) connect(ui->btnDiscRead, &QPushButton::clicked, this, &MainWindow::onReadDiscrete);
    if (ui->btnDiscWrite) connect(ui->btnDiscWrite, &QPushButton::clicked, this, &MainWindow::onWriteDiscrete);
    if (ui->btnBatchDiscRead) connect(ui->btnBatchDiscRead, &QPushButton::clicked, this, &MainWindow::onBatchReadDiscrete);
    if (ui->btnBatchDiscWrite) connect(ui->btnBatchDiscWrite, &QPushButton::clicked, this, &MainWindow::onBatchWriteDiscrete);
    if (ui->btnEnableStatus) connect(ui->btnEnableStatus, &QPushButton::clicked, this, &MainWindow::onReadEnableStatus);
    if (ui->btnEnableAll) connect(ui->btnEnableAll, &QPushButton::clicked, this, &MainWindow::onEnableAll);
    if (ui->btnDisableAll) connect(ui->btnDisableAll, &QPushButton::clicked, this, &MainWindow::onDisableAll);

    // ==================== Control Tab ====================
    if (ui->btnGetStatus) connect(ui->btnGetStatus, &QPushButton::clicked, this, &MainWindow::onGetSystemStatus);
    if (ui->btnRun) connect(ui->btnRun, &QPushButton::clicked, this, &MainWindow::onSetRun);
    if (ui->btnStop) connect(ui->btnStop, &QPushButton::clicked, this, &MainWindow::onSetStop);
    if (ui->btnCtrlExecute) connect(ui->btnCtrlExecute, &QPushButton::clicked, this, &MainWindow::onControlDiscrete);

    // ==================== Random Tab ====================
    // Perform actions
    if (ui->btnRandomRead) connect(ui->btnRandomRead, &QPushButton::clicked, this, &MainWindow::onRandomRead);
    if (ui->btnRandomWrite) connect(ui->btnRandomWrite, &QPushButton::clicked, this, &MainWindow::onRandomWrite);

    // Template buttons
    if (ui->btnLoadReadTemplate) connect(ui->btnLoadReadTemplate, &QPushButton::clicked, this, &MainWindow::onLoadReadTemplate);
    if (ui->btnLoadWriteTemplate) connect(ui->btnLoadWriteTemplate, &QPushButton::clicked, this, &MainWindow::onLoadWriteTemplate);
    if (ui->btnClearBoth) connect(ui->btnClearBoth, &QPushButton::clicked, this, &MainWindow::onClearBoth);

    // Read table operations
    if (ui->btnReadAdd) connect(ui->btnReadAdd, &QPushButton::clicked, this, &MainWindow::onReadAdd);
    if (ui->btnReadRemove) connect(ui->btnReadRemove, &QPushButton::clicked, this, &MainWindow::onReadRemove);
    if (ui->btnReadClear) connect(ui->btnReadClear, &QPushButton::clicked, this, &MainWindow::onReadClear);

    // Write table operations
    if (ui->btnWriteAdd) connect(ui->btnWriteAdd, &QPushButton::clicked, this, &MainWindow::onWriteAdd);
    if (ui->btnWriteRemove) connect(ui->btnWriteRemove, &QPushButton::clicked, this, &MainWindow::onWriteRemove);
    if (ui->btnWriteClear) connect(ui->btnWriteClear, &QPushButton::clicked, this, &MainWindow::onWriteClear);

    // ==================== Diagnostics Tab ====================
    if (ui->btnLoopback) connect(ui->btnLoopback, &QPushButton::clicked, this, &MainWindow::onLoopbackTest);

    // ==================== Log Tab ====================
    if (ui->btnClearLog) connect(ui->btnClearLog, &QPushButton::clicked, this, &MainWindow::onClearLog);
    if (ui->btnSaveLog) connect(ui->btnSaveLog, &QPushButton::clicked, this, &MainWindow::onSaveLog);
    if (ui->chkAutoScroll) connect(ui->chkAutoScroll, &QCheckBox::toggled, this, &MainWindow::onAutoScrollChanged);
}

// ==================== Startup protocol selection ====================

bool MainWindow::selectProtocolAtStartup()
{
    const DetectedProtocol p = sdkDetectProtocol();

    switch (p) {
    case DetectedProtocol::Binary:
        m_protocol = 0;   // MPLC
        return true;

    case DetectedProtocol::ASCII:
        m_protocol = 1;   // FBs
        return true;

    case DetectedProtocol::Both: {
        QMessageBox box;
        box.setWindowTitle("M-PLC Debug Tool");
        box.setIcon(QMessageBox::Question);
        box.setText("<h3>Which PLC are you connecting to?</h3>");
        box.setInformativeText(
            "<b>MPLC</b> (M Series) &mdash; Binary protocol<br>"
            "Ethernet / Serial / USB, 32-bit registers, random access<br><br>"
            "<b>FBs Series</b> &mdash; ASCII protocol<br>"
            "Serial / USB only, 16-bit registers, X/Y/M/S/T/C discrete");

        QPushButton *mplcBtn = box.addButton("MPLC (M Series)", QMessageBox::AcceptRole);
        QPushButton *fbsBtn  = box.addButton("FBs Series",      QMessageBox::AcceptRole);
        box.addButton("Cancel", QMessageBox::RejectRole);
        box.setDefaultButton(mplcBtn);
        box.exec();

        if (box.clickedButton() == mplcBtn) { m_protocol = 0; return true; }
        if (box.clickedButton() == fbsBtn)  { m_protocol = 1; return true; }
        return false;
    }

    case DetectedProtocol::None:
    default: {
        QMessageBox::critical(nullptr, "M-PLC Debug Tool",
                              "No protocol library found next to MPlcDebugTool.exe.\n\n"
                              "This folder must contain either packet_maker.dll "
                              "(MPLC / M-series) or ascii_protocol.dll (FBs-series).");
        return false;
    }
    }
}

// ==================== Adapt UI to Selected Protocol ====================
//
void MainWindow::applyProtocolToUI()
{
    if (m_protocol == 0) {
        // MPLC — full UI unchanged.
        setWindowTitle("M-PLC Debug Tool - 1.2.0 (MPLC / M Series)");
        return;
    }

    // ---- FBs mode ----
    setWindowTitle("FBs-PLC Debug Tool - 1.2.0 (FBs Series)");

    // Connection tab: no Ethernet.
    if (ui->rbEthernet) {
        ui->rbEthernet->setChecked(false);
        ui->rbEthernet->setVisible(false);
    }
    if (ui->gbEthernetParams) ui->gbEthernetParams->setVisible(false);
    if (ui->rbSerial) ui->rbSerial->setChecked(true);
    onConnectionTypeChanged(1);

    // Random tab: not applicable to FBs.
    if (ui->tabWidget) {
        for (int i = 0; i < ui->tabWidget->count(); ++i) {
            if (ui->tabWidget->tabText(i) == "Random") {
                ui->tabWidget->removeTab(i);
                break;
            }
        }
    }

    // 32-bit register group boxes: hidden.
    if (ui->gbBatch32)  ui->gbBatch32->setVisible(false);
    if (ui->gbReg32)    ui->gbReg32->setVisible(false);
    if (ui->gbReg32Ext) ui->gbReg32Ext->setVisible(false);

    // Register type combos: drop 32-bit device names.
    auto trimCombo = [](QComboBox* cb, const QStringList& allowed) {
        if (!cb) return;
        for (int i = cb->count() - 1; i >= 0; --i) {
            if (!allowed.contains(cb->itemText(i)))
                cb->removeItem(i);
        }
    };
    // 16-bit devices supported by FBs
    const QStringList fb16 = {"D","R","F","WX","WY","WM","WS","WT","WC","RT","RC"};
    const QStringList fbDisc = {"X","Y","M","S","T","C"};

    if (ui->cbReg16Device) trimCombo(ui->cbReg16Device, fb16);
    if (ui->cbWord16Type)  trimCombo(ui->cbWord16Type,  fb16);
    if (ui->cbBatchType)   trimCombo(ui->cbBatchType,   fb16);
    if (ui->cbDiscDevice)  trimCombo(ui->cbDiscDevice,  {"X (0x58)","Y (0x59)","M (0x4D)","S (0x53)","T (0x54)","C (0x43)"});
    if (ui->cbCtrlDevice)  trimCombo(ui->cbCtrlDevice,  {"X (0x58)","Y (0x59)","M (0x4D)","S (0x53)","T (0x54)","C (0x43)"});

    (void)fb16; (void)fbDisc;

    addLog("Protocol: FBs Series (ASCII) — Serial/USB only", "INFO");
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
        bool isUsbDevice = false;
        QString description = port.description();
        QString manufacturer = port.manufacturer();
        QString systemLocation = port.systemLocation();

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

// ==================== Helper: Get Device Code from String ====================

uint32_t MainWindow::getDeviceCodeFromString(const QString& deviceStr)
{
    if (deviceStr == "D") return 0x44;
    if (deviceStr == "R") return 0x52;
    if (deviceStr == "F") return 0x46;
    if (deviceStr == "WX") return 0x5758;
    if (deviceStr == "WY") return 0x5759;
    if (deviceStr == "WM") return 0x574D;
    if (deviceStr == "WS") return 0x5753;
    if (deviceStr == "WT") return 0x5754;
    if (deviceStr == "WC") return 0x5743;
    if (deviceStr == "RT") return 0x5254;
    if (deviceStr == "RC") return 0x5243;
    if (deviceStr == "DD") return 0x4444;
    if (deviceStr == "DR") return 0x4452;
    if (deviceStr == "DF") return 0x4446;
    if (deviceStr == "DWX") return 0x445758;
    if (deviceStr == "DWY") return 0x445759;
    if (deviceStr == "DWM") return 0x44574D;
    if (deviceStr == "DWS") return 0x445753;
    if (deviceStr == "DWT") return 0x445754;
    if (deviceStr == "DWC") return 0x445743;
    if (deviceStr == "DRT") return 0x445254;
    if (deviceStr == "DRC") return 0x445243;
    return 0x44;
}

void MainWindow::onConnectionTypeChanged(int id)
{
    m_connectionType = id;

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
    showStatusBarInfo("Serial ports refreshed");
}

void MainWindow::onRefreshUsbDevices()
{
    enumerateUsbDevices();
    addLog("USB devices refreshed", "INFO");
    showStatusBarInfo("USB devices refreshed");
}

void MainWindow::onConnect()
{
    if (!m_client) {
        addLog("Client not initialized", "ERROR");
        showStatusBarError("Client not initialized");
        return;
    }

    int result = -1;

    if (m_connectionType == 0) {
        if (ui->leIp) m_ethParams.ipAddress = strdup(ui->leIp->text().toUtf8().data());
        if (ui->sbPort) m_ethParams.port = ui->sbPort->value();
        if (ui->sbTimeout) m_ethParams.timeoutMs = ui->sbTimeout->value();
        if (ui->sbRetry) m_ethParams.retryCount = ui->sbRetry->value();
        if (ui->sbStation) m_ethParams.stationId = ui->sbStation->value();

        addLog(QString("Connecting via Ethernet to %1:%2...").arg(m_ethParams.ipAddress).arg(m_ethParams.port), "INFO");
        showStatusBarInfo(QString("Connecting to %1:%2...").arg(m_ethParams.ipAddress).arg(m_ethParams.port));
        result = plc_client_connect(m_client, &m_ethParams);
    }
    else if (m_connectionType == 1) {
        if (ui->cbComPort) {
            strcpy(m_serialParams.connection.serial.portName, ui->cbComPort->currentText().toUtf8().data());
        }
        if (ui->cbBaudRate) m_serialParams.connection.serial.baudRate = ui->cbBaudRate->currentText().toInt();
        if (ui->cbDataBits) m_serialParams.connection.serial.dataBits = ui->cbDataBits->currentText().toInt();
        if (ui->cbStopBits) m_serialParams.connection.serial.stopBits = ui->cbStopBits->currentText().toInt();
        if (ui->cbParity) {
            QString parityStr = ui->cbParity->currentText();
            if (parityStr == "None") m_serialParams.connection.serial.parity = 'N';
            else if (parityStr == "Even") m_serialParams.connection.serial.parity = 'E';
            else if (parityStr == "Odd") m_serialParams.connection.serial.parity = 'O';
        }
        if (ui->sbSerialTimeout) m_serialParams.timeoutMs = ui->sbSerialTimeout->value();
        if (ui->sbSerialRetry) m_serialParams.retryCount = ui->sbSerialRetry->value();
        if (ui->sbSerialStation) m_serialParams.stationId = ui->sbSerialStation->value();

        addLog(QString("Connecting via Serial to %1 at %2 baud...")
                   .arg(m_serialParams.connection.serial.portName)
                   .arg(m_serialParams.connection.serial.baudRate), "INFO");
        showStatusBarInfo(QString("Connecting to %1...").arg(m_serialParams.connection.serial.portName));
        result = plc_client_connect_ex(m_client, &m_serialParams);


        // Log connection result
        if (result == 0) {
            addLog("✅ Serial connection established", "SUCCESS");
            showStatusBarSuccess("Serial connected");
        } else {
            QString errorMsg = QString("Serial connection failed: %1").arg(plc_client_get_last_error_string(m_client));
            addLog(errorMsg, "ERROR");
            showStatusBarError(errorMsg);
            return;
        }
    }
    else if (m_connectionType == 2) {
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
        showStatusBarInfo(QString("Connecting to USB on %1...").arg(m_usbParams.connection.serial.portName));
        result = plc_client_connect_ex(m_client, &m_usbParams);
    }

    if (result == 0) {
        m_connected = true;
        updateConnectionUI(true);
        addLog("✅ Connected successfully!", "SUCCESS");
        showStatusBarSuccess("Connected successfully!");
        if (ui->gbSingleDisc) ui->gbSingleDisc->setTitle("Single Discrete - Connected");
        if (ui->gbSingleDiscrete) ui->gbSingleDiscrete->setTitle("Single Discrete Control - Connected");
    } else {
        m_connected = false;
        QString errorMsg = QString("Connection failed: %1").arg(plc_client_get_last_error_string(m_client));
        addLog(errorMsg, "ERROR");
        showStatusBarError(errorMsg);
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
        showStatusBarInfo("Disconnected");
        if (ui->gbSingleDisc) ui->gbSingleDisc->setTitle("Single Discrete - Disconnected");
        if (ui->gbSingleDiscrete) ui->gbSingleDiscrete->setTitle("Single Discrete Control - Disconnected");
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
        ui->pteLog->appendPlainText(QString("[%1] [%2] %3").arg(timestamp, level, message));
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

// ==================== Update Discrete Tab Helper ====================

void MainWindow::updateDiscreteTab(uint8_t deviceType, uint16_t address, uint8_t value)
{
    if (!ui->cbDiscDevice || !ui->sbDiscAddr || !ui->cbDiscValue) return;

    // Update device combo box
    QString deviceName;
    if (deviceType == 0x58) deviceName = "X (0x58)";
    else if (deviceType == 0x59) deviceName = "Y (0x59)";
    else if (deviceType == 0x4D) deviceName = "M (0x4D)";
    else if (deviceType == 0x53) deviceName = "S (0x53)";
    else if (deviceType == 0x54) deviceName = "T (0x54)";
    else if (deviceType == 0x43) deviceName = "C (0x43)";
    else return;

    int index = ui->cbDiscDevice->findText(deviceName);
    if (index >= 0) {
        ui->cbDiscDevice->setCurrentIndex(index);
    }

    // Update address
    ui->sbDiscAddr->setValue(address);

    // Update value
    ui->cbDiscValue->setCurrentIndex(value ? 1 : 0);

    // Update group box title with current status
    if (ui->gbSingleDisc) {
        QString status = value ? "ON" : "OFF";
        ui->gbSingleDisc->setTitle(QString("Single Discrete - %1%2 = %3")
                                       .arg(deviceType == 0x58 ? "X" :
                                                deviceType == 0x59 ? "Y" :
                                                deviceType == 0x4D ? "M" :
                                                deviceType == 0x53 ? "S" :
                                                deviceType == 0x54 ? "T" : "C")
                                       .arg(address)
                                       .arg(status));
    }
}

// ==================== Pattern Input Validation ====================

void MainWindow::onPatternTextChanged(const QString& text)
{
    // Only allow 0 and 1 characters
    QString filtered;
    for (int i = 0; i < text.length(); ++i) {
        if (text[i] == '0' || text[i] == '1') {
            filtered.append(text[i]);
        }
    }
    if (filtered != text) {
        // Remove invalid characters
        int pos = ui->lePattern->cursorPosition();
        ui->lePattern->setText(filtered);
        ui->lePattern->setCursorPosition(pos > filtered.length() ? filtered.length() : pos);
    }

    // Update pattern length display
    if (ui->lePattern) {
        QString style = "QLineEdit { ";
        if (text.length() == 8) {
            style += "border: 2px solid #4CAF50; background-color: #E8F5E9; ";
        } else if (text.length() > 0) {
            style += "border: 2px solid #FF9800; background-color: #FFF3E0; ";
        }
        style += "}";
        ui->lePattern->setStyleSheet(style);
    }
}

// ==================== 16-bit Register Operations ====================

void MainWindow::onReadRegister16()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbReg16Device ? ui->cbReg16Device->currentText() : "D";
    uint16_t addr = ui->sbReg16Address ? ui->sbReg16Address->value() : 100;
    uint16_t value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_WORD, &value) == 0) {
        if (ui->leReg16Value) ui->leReg16Value->setText(QString::number(value));
        addLog(QString("✅ %1 = %2").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "16-bit", QString::number(value), true);
        showStatusBarSuccess(QString("%1 = %2").arg(fullAddr).arg(value));
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "16-bit", "", false);
        showStatusBarError(QString("Read failed: %1").arg(fullAddr));
    }
}

void MainWindow::onWriteRegister16()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbReg16Device ? ui->cbReg16Device->currentText() : "D";
    uint16_t addr = ui->sbReg16Address ? ui->sbReg16Address->value() : 100;
    uint16_t value = ui->leReg16Value ? ui->leReg16Value->text().toUShort() : 0;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_WORD, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "16-bit", QString::number(value), true);
        showStatusBarSuccess(QString("%1 = %2 written").arg(fullAddr).arg(value));
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "16-bit", "", false);
        showStatusBarError(QString("Write failed: %1").arg(fullAddr));
    }
}

// ==================== 16-bit Word Devices ====================

void MainWindow::onReadWord16()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbWord16Type ? ui->cbWord16Type->currentText() : "WX";
    uint16_t addr = ui->sbWord16Address ? ui->sbWord16Address->value() : 100;
    uint16_t value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_WORD, &value) == 0) {
        if (ui->leWord16Value) ui->leWord16Value->setText(QString::number(value));
        addLog(QString("✅ %1 = %2").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "16-bit Word", QString::number(value), true);
        showStatusBarSuccess(QString("%1 = %2").arg(fullAddr).arg(value));
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "16-bit Word", "", false);
        showStatusBarError(QString("Read failed: %1").arg(fullAddr));
    }
}

void MainWindow::onWriteWord16()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbWord16Type ? ui->cbWord16Type->currentText() : "WY";
    uint16_t addr = ui->sbWord16Address ? ui->sbWord16Address->value() : 100;
    uint16_t value = ui->leWord16Value ? ui->leWord16Value->text().toUShort() : 0;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_WORD, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "16-bit Word", QString::number(value), true);
        showStatusBarSuccess(QString("%1 = %2 written").arg(fullAddr).arg(value));
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "16-bit Word", "", false);
        showStatusBarError(QString("Write failed: %1").arg(fullAddr));
    }
}

// ==================== Batch 16-bit Operations ====================

void MainWindow::onBatchRead16()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbBatchType ? ui->cbBatchType->currentText() : "D";
    uint32_t deviceType = getDeviceCodeFromString(device);
    uint16_t start = ui->sbBatchStart ? ui->sbBatchStart->value() : 100;
    uint16_t count = ui->sbBatchCount ? ui->sbBatchCount->value() : 10;
    uint16_t values[64];

    if (count > 64) count = 64;

    if (plc_client_read_registers_ex(m_client, deviceType, start, count, values) == 0) {
        if (ui->twRegResults) {
            for (int i = 0; i < count; i++) {
                QString address = QString("%1%2").arg(device).arg(start + i);
                updateRegResultsTable(address, "16-bit Batch", QString::number(values[i]), true);
            }
        }
        addLog(QString("✅ Batch read %1%2-%3 successful").arg(device).arg(start).arg(start + count - 1), "SUCCESS");
        showStatusBarSuccess(QString("Batch read %1%2-%3").arg(device).arg(start).arg(start + count - 1));
    } else {
        addLog(QString("❌ Batch read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        showStatusBarError("Batch read failed");
    }
}

void MainWindow::onBatchWrite16()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbBatchType ? ui->cbBatchType->currentText() : "D";
    uint32_t deviceType = getDeviceCodeFromString(device);
    uint16_t start = ui->sbBatchStart ? ui->sbBatchStart->value() : 100;
    uint16_t count = ui->sbBatchCount ? ui->sbBatchCount->value() : 10;

    if (count > 64) count = 64;

    QDialog dialog(this);
    dialog.setWindowTitle("Batch Write 16-bit Values");
    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    QLabel* label = new QLabel(QString("Enter %1 values for %2%3 to %2%4:")
                                   .arg(count).arg(device).arg(start).arg(start + count - 1));
    layout->addWidget(label);

    QTableWidget* table = new QTableWidget(count, 2);
    table->setHorizontalHeaderLabels({"Address", "Value"});
    for (int i = 0; i < count; i++) {
        table->setItem(i, 0, new QTableWidgetItem(QString("%1%2").arg(device).arg(start + i)));
        table->setItem(i, 1, new QTableWidgetItem("0"));
    }
    layout->addWidget(table);

    QPushButton* okBtn = new QPushButton("Write");
    QPushButton* cancelBtn = new QPushButton("Cancel");
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addWidget(okBtn);
    btnLayout->addWidget(cancelBtn);
    layout->addLayout(btnLayout);

    connect(okBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        uint16_t values[64];
        bool allValid = true;
        for (int i = 0; i < count; i++) {
            bool ok;
            values[i] = table->item(i, 1)->text().toUShort(&ok);
            if (!ok) allValid = false;
        }

        if (!allValid) {
            addLog("❌ Invalid values entered", "ERROR");
            showStatusBarError("Invalid values entered");
            return;
        }

        if (plc_client_write_registers_ex(m_client, deviceType, start, count, values) == 0) {
            addLog(QString("✅ Batch write to %1%2-%3 successful").arg(device).arg(start).arg(start + count - 1), "SUCCESS");
            for (int i = 0; i < count; i++) {
                QString address = QString("%1%2").arg(device).arg(start + i);
                updateRegResultsTable(address, "16-bit Batch", QString::number(values[i]), true);
            }
            showStatusBarSuccess(QString("Batch write %1%2-%3").arg(device).arg(start).arg(start + count - 1));
        } else {
            addLog(QString("❌ Batch write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
            showStatusBarError("Batch write failed");
        }
    }
}

// ==================== Batch 32-bit Operations ====================

void MainWindow::onBatchRead32()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbBatch32Type ? ui->cbBatch32Type->currentText() : "DD";
    uint32_t deviceType = getDeviceCodeFromString(device);
    uint16_t start = ui->sbBatch32Start ? ui->sbBatch32Start->value() : 100;
    uint16_t count = ui->sbBatch32Count ? ui->sbBatch32Count->value() : 4;

    // Max count is 16 because each 32-bit value uses 2 registers
    if (count > 16) {
        count = 16;
        if (ui->sbBatch32Count) ui->sbBatch32Count->setValue(16);
    }

    uint32_t values[32];

    // Show info about spaced addresses
    QString addressList;
    for (int i = 0; i < count; i++) {
        uint16_t addr = start + (i * 2);
        addressList += QString("%1%2").arg(device).arg(addr);
        if (i < count - 1) addressList += ", ";
    }

    addLog(QString("ℹ️  32-bit registers use 2 consecutive 16-bit registers."), "INFO");

    addLog(QString("   Reading spaced addresses: %1").arg(addressList), "INFO");

    // Read each spaced address individually using the 32-bit read function
    int success = 1;
    for (int i = 0; i < count; i++) {
        uint16_t addr = start + (i * 2);
        if (plc_client_read_register_32(m_client, deviceType, addr, &values[i]) != 0) {
            addLog(QString("❌ Failed to read %1%2").arg(device).arg(addr), "ERROR");
            success = 0;
            break;
        }
        Sleep(10); // Small delay between reads
    }

    if (success) {
        if (ui->twRegResults) {
            for (int i = 0; i < count; i++) {
                uint16_t addr = start + (i * 2);
                QString address = QString("%1%2").arg(device).arg(addr);
                QString valueStr = QString("%1 (0x%2)").arg(values[i]).arg(values[i], 8, 16, QChar('0'));
                updateRegResultsTable(address, "32-bit Batch (Spaced)", valueStr, true);
            }
        }
        addLog(QString("✅ Batch read 32-bit %1%2-%3 (spaced by 2) successful")
                   .arg(device).arg(start).arg(start + ((count - 1) * 2)), "SUCCESS");
        showStatusBarSuccess(QString("Batch read 32-bit: %1").arg(addressList));
    } else {
        addLog(QString("❌ Batch read 32-bit failed"), "ERROR");
        showStatusBarError("Batch read 32-bit failed");
    }
}

void MainWindow::onBatchWrite32()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbBatch32Type ? ui->cbBatch32Type->currentText() : "DD";
    uint32_t deviceType = getDeviceCodeFromString(device);
    uint16_t start = ui->sbBatch32Start ? ui->sbBatch32Start->value() : 100;
    uint16_t count = ui->sbBatch32Count ? ui->sbBatch32Count->value() : 4;

    // Max count is 16 because each 32-bit value uses 2 registers
    if (count > 16) {
        count = 16;
        if (ui->sbBatch32Count) ui->sbBatch32Count->setValue(16);
    }

    // Build address list for display
    QString addressList;
    for (int i = 0; i < count; i++) {
        uint16_t addr = start + (i * 2);
        addressList += QString("%1%2").arg(device).arg(addr);
        if (i < count - 1) addressList += ", ";
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Batch Write 32-bit Values (Spaced Addresses)");
    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    // Info label about spaced addresses
    QLabel* infoLabel = new QLabel(
        QString("ℹ️  32-bit registers use 2 consecutive 16-bit registers.\n")
        + QString("   Writing to spaced addresses: %1\n")
              .arg(addressList)
        + QString("\n   Addresses are spaced by 2 to avoid overlap.")
        );
    infoLabel->setStyleSheet("QLabel { color: #2196F3; font-weight: bold; }");
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);

    QTableWidget* table = new QTableWidget(count, 2);
    table->setHorizontalHeaderLabels({"Address", "Value (hex or decimal)"});
    table->horizontalHeader()->setStretchLastSection(true);

    for (int i = 0; i < count; i++) {
        uint16_t addr = start + (i * 2);
        table->setItem(i, 0, new QTableWidgetItem(QString("%1%2").arg(device).arg(addr)));
        table->setItem(i, 1, new QTableWidgetItem("0x00000000"));
    }
    layout->addWidget(table);

    QPushButton* okBtn = new QPushButton("Write");
    QPushButton* cancelBtn = new QPushButton("Cancel");
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addWidget(okBtn);
    btnLayout->addWidget(cancelBtn);
    layout->addLayout(btnLayout);

    connect(okBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        uint32_t values[32];
        bool allValid = true;
        for (int i = 0; i < count; i++) {
            QString text = table->item(i, 1)->text().trimmed();
            bool ok;
            uint32_t val;
            if (text.startsWith("0x") || text.startsWith("0X")) {
                val = text.mid(2).toUInt(&ok, 16);
            } else {
                val = text.toUInt(&ok, 10);
            }
            if (ok) {
                values[i] = val;
            } else {
                allValid = false;
                addLog(QString("❌ Invalid value at row %1: %2").arg(i + 1).arg(text), "ERROR");
            }
        }

        if (!allValid) {
            addLog("❌ Invalid values entered", "ERROR");
            showStatusBarError("Invalid values entered");
            return;
        }

        // Write each spaced address individually using 32-bit write
        int success = 1;
        for (int i = 0; i < count; i++) {
            uint16_t addr = start + (i * 2);
            if (plc_client_write_register_32(m_client, deviceType, addr, values[i]) != 0) {
                addLog(QString("❌ Failed to write %1%2").arg(device).arg(addr), "ERROR");
                success = 0;
                break;
            }
            Sleep(50); // Small delay between writes
        }

        if (success) {
            addLog(QString("✅ Batch write 32-bit to %1%2-%3 (spaced by 2) successful")
                       .arg(device).arg(start).arg(start + ((count - 1) * 2)), "SUCCESS");

            // Update results table
            for (int i = 0; i < count; i++) {
                uint16_t addr = start + (i * 2);
                QString address = QString("%1%2").arg(device).arg(addr);
                QString valueStr = QString("%1 (0x%2)").arg(values[i]).arg(values[i], 8, 16, QChar('0'));
                updateRegResultsTable(address, "32-bit Batch (Spaced)", valueStr, true);
            }

            // Verify
            Sleep(100);
            addLog("Verification:", "INFO");
            int allMatch = 1;
            for (int i = 0; i < count; i++) {
                uint16_t addr = start + (i * 2);
                uint32_t readBack;
                if (plc_client_read_register_32(m_client, deviceType, addr, &readBack) == 0) {
                    if (readBack == values[i]) {
                        addLog(QString("  %1%2 = %3 (0x%4) ✅")
                                   .arg(device).arg(addr).arg(readBack).arg(readBack, 8, 16, QChar('0')), "SUCCESS");
                    } else {
                        addLog(QString("  %1%2 = %3 (0x%4) ❌ (Expected %5)")
                                   .arg(device).arg(addr).arg(readBack).arg(readBack, 8, 16, QChar('0')).arg(values[i]), "ERROR");
                        allMatch = 0;
                    }
                } else {
                    addLog(QString("  %1%2 = FAILED TO READ ❌").arg(device).arg(addr), "ERROR");
                    allMatch = 0;
                }
            }
            if (allMatch) {
                showStatusBarSuccess(QString("Batch write 32-bit: %1 ✓").arg(addressList));
            } else {
                showStatusBarError("Batch write 32-bit verification failed");
            }
        } else {
            addLog(QString("❌ Batch write 32-bit failed"), "ERROR");
            showStatusBarError("Batch write 32-bit failed");
        }
    }
}
// ==================== 32-bit Operations ====================

void MainWindow::onReadRegister32()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbReg32Type ? ui->cbReg32Type->currentText() : "DD";
    uint16_t addr = ui->sbReg32Address ? ui->sbReg32Address->value() : 100;
    uint32_t value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        if (ui->leReg32Value) ui->leReg32Value->setText(QString::number(value));
        addLog(QString("✅ %1 = %2 (0x%3)").arg(fullAddr).arg(value).arg(value, 8, 16, QChar('0')), "SUCCESS");
        updateRegResultsTable(fullAddr, "32-bit", QString::number(value), true);
        showStatusBarSuccess(QString("%1 = %2").arg(fullAddr).arg(value));
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "32-bit", "", false);
        showStatusBarError(QString("Read failed: %1").arg(fullAddr));
    }
}

void MainWindow::onWriteRegister32()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbReg32Type ? ui->cbReg32Type->currentText() : "DD";
    uint16_t addr = ui->sbReg32Address ? ui->sbReg32Address->value() : 100;

    // Auto-detect hex or decimal
    QString text = ui->leReg32Value ? ui->leReg32Value->text() : "0";
    bool ok;
    uint32_t value;
    if (text.startsWith("0x", Qt::CaseInsensitive)) {
        value = text.mid(2).toUInt(&ok, 16);
    } else {
        value = text.toUInt(&ok, 10);
    }
    if (!ok) {
        addLog("❌ Invalid value format", "ERROR");
        showStatusBarError("Invalid value format");
        return;
    }

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "32-bit", QString::number(value), true);
        showStatusBarSuccess(QString("%1 = %2 written").arg(fullAddr).arg(value));
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "32-bit", "", false);
        showStatusBarError(QString("Write failed: %1").arg(fullAddr));
    }
}

// ==================== Extended 32-bit Operations ====================

void MainWindow::onReadRegister32Ext()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbReg32ExtType ? ui->cbReg32ExtType->currentText() : "DWX";
    uint16_t addr = ui->sbReg32ExtAddress ? ui->sbReg32ExtAddress->value() : 100;
    uint32_t value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        if (ui->leReg32ExtValue) ui->leReg32ExtValue->setText(QString::number(value));
        addLog(QString("✅ %1 = %2 (0x%3)").arg(fullAddr).arg(value).arg(value, 8, 16, QChar('0')), "SUCCESS");
        updateRegResultsTable(fullAddr, "32-bit Ext", QString::number(value), true);
        showStatusBarSuccess(QString("%1 = %2").arg(fullAddr).arg(value));
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "32-bit Ext", "", false);
        showStatusBarError(QString("Read failed: %1").arg(fullAddr));
    }
}

void MainWindow::onWriteRegister32Ext()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbReg32ExtType ? ui->cbReg32ExtType->currentText() : "DWY";
    uint16_t addr = ui->sbReg32ExtAddress ? ui->sbReg32ExtAddress->value() : 100;
    uint32_t value = ui->leReg32ExtValue ? ui->leReg32ExtValue->text().toUInt() : 0;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_DWORD, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value), "SUCCESS");
        updateRegResultsTable(fullAddr, "32-bit Ext", QString::number(value), true);
        showStatusBarSuccess(QString("%1 = %2 written").arg(fullAddr).arg(value));
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "32-bit Ext", "", false);
        showStatusBarError(QString("Write failed: %1").arg(fullAddr));
    }
}

// ==================== Float Operations ====================

void MainWindow::onReadFloat()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbFloatType ? ui->cbFloatType->currentText() : "DD";
    uint16_t addr = ui->sbFloatAddress ? ui->sbFloatAddress->value() : 100;
    float value;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_read_typed(m_client, fullAddr, DATA_TYPE_FLOAT, &value) == 0) {
        if (ui->leFloatValue) ui->leFloatValue->setText(QString::number(value, 'f', 6));
        addLog(QString("✅ %1 = %2").arg(fullAddr).arg(value, 0, 'f', 6), "SUCCESS");
        updateRegResultsTable(fullAddr, "Float", QString::number(value, 'f', 6), true);
        showStatusBarSuccess(QString("%1 = %2").arg(fullAddr).arg(value, 0, 'f', 6));
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "Float", "", false);
        showStatusBarError(QString("Read failed: %1").arg(fullAddr));
    }
}

void MainWindow::onWriteFloat()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString device = ui->cbFloatType ? ui->cbFloatType->currentText() : "DD";
    uint16_t addr = ui->sbFloatAddress ? ui->sbFloatAddress->value() : 100;
    float value = ui->leFloatValue ? ui->leFloatValue->text().toFloat() : 0.0f;

    char fullAddr[20];
    sprintf(fullAddr, "%s%d", device.toUtf8().data(), addr);

    if (plc_client_write_typed(m_client, fullAddr, DATA_TYPE_FLOAT, &value) == 0) {
        addLog(QString("✅ %1 = %2 written").arg(fullAddr).arg(value, 0, 'f', 6), "SUCCESS");
        updateRegResultsTable(fullAddr, "Float", QString::number(value, 'f', 6), true);
        showStatusBarSuccess(QString("%1 = %2 written").arg(fullAddr).arg(value, 0, 'f', 6));
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(fullAddr, "Float", "", false);
        showStatusBarError(QString("Write failed: %1").arg(fullAddr));
    }
}

// ==================== String Address Batch ====================

void MainWindow::onStringAdd()
{
    if (!ui->twStringBatch) return;

    int row = ui->twStringBatch->rowCount();
    ui->twStringBatch->insertRow(row);
    ui->twStringBatch->setItem(row, 0, new QTableWidgetItem("D100"));
    ui->twStringBatch->setItem(row, 1, new QTableWidgetItem("0"));
    showStatusBarInfo("Added new address");
}

void MainWindow::onStringRemove()
{
    if (!ui->twStringBatch) return;

    int row = ui->twStringBatch->currentRow();
    if (row >= 0) {
        ui->twStringBatch->removeRow(row);
        showStatusBarInfo("Removed selected address");
    }
}

void MainWindow::onStringClear()
{
    if (!ui->twStringBatch) return;
    ui->twStringBatch->setRowCount(0);
    showStatusBarInfo("Cleared all addresses");
}

void MainWindow::onStringBatchRead()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }
    if (!ui->twStringBatch) return;

    int count = ui->twStringBatch->rowCount();
    if (count == 0) {
        addLog("No addresses to read", "WARNING");
        showStatusBarError("No addresses to read");
        return;
    }

    std::vector<QString> addressList;
    for (int i = 0; i < count; i++) {
        QTableWidgetItem* addrItem = ui->twStringBatch->item(i, 0);
        if (addrItem) {
            QString addr = addrItem->text().trimmed();
            if (!addr.isEmpty()) {
                addressList.push_back(addr);
            }
        }
    }

    if (addressList.empty()) {
        addLog("No valid addresses", "WARNING");
        showStatusBarError("No valid addresses");
        return;
    }

    std::vector<const char*> addrPtrs;
    std::vector<QByteArray> addrBytes;
    for (const QString& addr : addressList) {
        addrBytes.push_back(addr.toUtf8());
        addrPtrs.push_back(addrBytes.back().constData());
    }

    std::vector<uint32_t> values(addressList.size());

    if (plc_client_read_multiple_string(m_client, addrPtrs.data(), (int)addressList.size(), values.data()) == 0) {
        addLog(QString("✅ String batch read successful (%1 addresses)").arg(addressList.size()), "SUCCESS");

        for (size_t i = 0; i < addressList.size(); i++) {
            QString valueStr = QString::number(values[i]);
            if (ui->twStringBatch->rowCount() > (int)i) {
                QTableWidgetItem* valItem = ui->twStringBatch->item((int)i, 1);
                if (valItem) {
                    valItem->setText(valueStr);
                } else {
                    ui->twStringBatch->setItem((int)i, 1, new QTableWidgetItem(valueStr));
                }
            }
            updateRegResultsTable(addressList[i], "String Batch", valueStr, true);
        }
        showStatusBarSuccess(QString("Batch read %1 addresses").arg(addressList.size()));
    } else {
        addLog(QString("❌ String batch read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        showStatusBarError("String batch read failed");
    }
}

// ==================== Discrete Operations ====================

void MainWindow::onReadDiscrete()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    uint8_t device = ui->cbDiscDevice->currentData().toUInt();
    if (device == 0) {
        QString deviceText = ui->cbDiscDevice->currentText();
        if (deviceText.contains("X")) device = 0x58;
        else if (deviceText.contains("Y")) device = 0x59;
        else if (deviceText.contains("M")) device = 0x4D;
        else device = 0x58;
    }

    uint16_t addr = ui->sbDiscAddr ? ui->sbDiscAddr->value() : 0;
    uint8_t value;
    QString devName = ui->cbDiscDevice->currentText().split(" ").first();

    if (plc_client_read_discrete_single(m_client, device, addr, &value) == 0) {
        if (ui->cbDiscValue) ui->cbDiscValue->setCurrentIndex(value);
        QString statusText = value ? "ON" : "OFF";
        addLog(QString("✅ %1%2 = %3").arg(devName).arg(addr).arg(value), "SUCCESS");
        updateRegResultsTable(QString("%1%2").arg(devName).arg(addr), "Discrete", statusText, true);

        // Update group box title
        if (ui->gbSingleDisc) {
            ui->gbSingleDisc->setTitle(QString("Single Discrete - %1%2 = %3")
                                           .arg(devName).arg(addr).arg(statusText));
        }

        showStatusBarSuccess(QString("%1%2 = %3").arg(devName).arg(addr).arg(statusText));
    } else {
        addLog(QString("❌ Read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(QString("%1%2").arg(devName).arg(addr), "Discrete", "", false);
        showStatusBarError(QString("Read failed: %1%2").arg(devName).arg(addr));
    }
}

void MainWindow::onWriteDiscrete()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    uint8_t device = ui->cbDiscDevice->currentData().toUInt();
    if (device == 0) {
        QString deviceText = ui->cbDiscDevice->currentText();
        if (deviceText.contains("X")) device = 0x58;
        else if (deviceText.contains("Y")) device = 0x59;
        else if (deviceText.contains("M")) device = 0x4D;
        else device = 0x59;
    }

    uint16_t addr = ui->sbDiscAddr ? ui->sbDiscAddr->value() : 0;
    uint8_t value = ui->cbDiscValue ? ui->cbDiscValue->currentIndex() : 0;
    QString devName = ui->cbDiscDevice->currentText().split(" ").first();
    QString valueText = value ? "ON" : "OFF";

    if (plc_client_write_discrete_single(m_client, device, addr, value) == 0) {
        addLog(QString("✅ %1%2 = %3 written").arg(devName).arg(addr).arg(value), "SUCCESS");
        updateRegResultsTable(QString("%1%2").arg(devName).arg(addr), "Discrete", valueText, true);

        // Update group box title
        if (ui->gbSingleDisc) {
            ui->gbSingleDisc->setTitle(QString("Single Discrete - %1%2 = %3 (written)")
                                           .arg(devName).arg(addr).arg(valueText));
        }

        // Verify the write
        Sleep(100);
        uint8_t readValue;
        if (plc_client_read_discrete_single(m_client, device, addr, &readValue) == 0) {
            bool verified = (readValue == value);
            if (verified) {
                addLog(QString("✅ Verification: %1%2 = %3 (MATCH)").arg(devName).arg(addr).arg(readValue), "SUCCESS");
                showStatusBarSuccess(QString("%1%2 = %3 written ✓").arg(devName).arg(addr).arg(valueText));
            } else {
                addLog(QString("⚠️ Verification: %1%2 = %3 (MISMATCH)").arg(devName).arg(addr).arg(readValue), "WARNING");
                showStatusBarError(QString("%1%2 write mismatch").arg(devName).arg(addr));
            }
        } else {
            showStatusBarSuccess(QString("%1%2 = %3 written").arg(devName).arg(addr).arg(valueText));
        }
    } else {
        addLog(QString("❌ Write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        updateRegResultsTable(QString("%1%2").arg(devName).arg(addr), "Discrete", "", false);
        showStatusBarError(QString("Write failed: %1%2").arg(devName).arg(addr));
    }
}

void MainWindow::onBatchReadDiscrete()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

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
        showStatusBarSuccess(QString("Y0-Y7: %1").arg(pattern));
    } else {
        addLog(QString("❌ Batch read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        showStatusBarError("Batch read failed");
    }
}

void MainWindow::onBatchWriteDiscrete()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    QString pattern = ui->lePattern ? ui->lePattern->text() : "";

    // Validate pattern length
    if (pattern.length() != 8) {
        showStatusBarError(QString("Pattern must be 8 characters (current: %1)").arg(pattern.length()));
        return;
    }

    // Validate pattern contains only 0 and 1
    for (int i = 0; i < pattern.length(); i++) {
        if (pattern.at(i) != '0' && pattern.at(i) != '1') {
            showStatusBarError("Pattern must contain only 0 and 1");
            return;
        }
    }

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
        showStatusBarSuccess(QString("Pattern '%1' written").arg(pattern));
    } else {
        addLog(QString("❌ Batch write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        showStatusBarError("Batch write failed");
    }
}

void MainWindow::onReadEnableStatus()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    uint8_t enabled[8];
    if (plc_client_read_enable_status(m_client, 0x59, 0, 8, enabled) == 0) {
        QString status;
        for (int i = 0; i < 8; i++) {
            status += QString("Y%1:%2 ").arg(i).arg(enabled[i] ? "EN" : "DIS");
            updateRegResultsTable(QString("Y%1 Enable").arg(i), "Status", enabled[i] ? "ENABLED" : "DISABLED", true);
        }
        addLog(QString("✅ Enable Status: %1").arg(status), "SUCCESS");
        showStatusBarSuccess(status);
    } else {
        addLog(QString("❌ Read enable status failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        showStatusBarError("Read enable status failed");
    }
}

// ==================== Enable/Disable All ====================

void MainWindow::onEnableAll()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    for (int i = 0; i < 8; i++) {
        if (plc_client_control_discrete(m_client, 0x59, i, DISCRETE_ENABLE) != 0) {
            addLog(QString("❌ Failed to enable Y%1").arg(i), "ERROR");
            showStatusBarError(QString("Failed to enable Y%1").arg(i));
            return;
        }
        Sleep(50);
    }
    addLog("✅ All Y0-Y7 ENABLED", "SUCCESS");

    // Update LEDs
    uint8_t values[8] = {1, 1, 1, 1, 1, 1, 1, 1};
    updateLedDisplay(values);

    uint8_t enabled[8];
    if (plc_client_read_enable_status(m_client, 0x59, 0, 8, enabled) == 0) {
        for (int i = 0; i < 8; i++) {
            updateRegResultsTable(QString("Y%1 Enable").arg(i), "Status", enabled[i] ? "ENABLED" : "DISABLED", true);
        }
    }
    showStatusBarSuccess("All Y0-Y7 ENABLED");
}

void MainWindow::onDisableAll()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    for (int i = 0; i < 8; i++) {
        if (plc_client_control_discrete(m_client, 0x59, i, DISCRETE_DISABLE) != 0) {
            addLog(QString("❌ Failed to disable Y%1").arg(i), "ERROR");
            showStatusBarError(QString("Failed to disable Y%1").arg(i));
            return;
        }
        Sleep(50);
    }
    addLog("✅ All Y0-Y7 DISABLED", "SUCCESS");

    // Update LEDs
    uint8_t values[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    updateLedDisplay(values);

    uint8_t enabled[8];
    if (plc_client_read_enable_status(m_client, 0x59, 0, 8, enabled) == 0) {
        for (int i = 0; i < 8; i++) {
            updateRegResultsTable(QString("Y%1 Enable").arg(i), "Status", enabled[i] ? "ENABLED" : "DISABLED", true);
        }
    }
    showStatusBarSuccess("All Y0-Y7 DISABLED");
}

// ==================== Control Tab ====================

void MainWindow::onGetSystemStatus()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    PlcSystemStatus status;
    if (plc_client_get_system_status(m_client, &status) == 0) {
        QString text = QString(
                           "|==============================================================|\n"
                           "|                      PLC SYSTEM STATUS                       |\n"
                           "|==============================================================|\n"
                           "|  RUN:           %1                                           |\n"
                           "|  Battery Low:   %2                                           |\n"
                           "|  Checksum Err:  %3                                           |\n"
                           "|  SD Card:       %4                                           |\n"
                           "|  WDT Timeout:   %5                                           |\n"
                           "|  ID Set:        %6                                           |\n"
                           "|  Emergency Stop:%7                                           |\n"
                           "|==============================================================|")
                           .arg(status.isRunning ? "RUNNING" : "STOPPED", status.batteryLow ? "WARNING" : "OK", status.checksumError ? "ERROR" : "OK", status.memoryCardPresent ? "Present" : "None", status.watchdogTimeout ? "TIMEOUT" : "OK", status.idSet ? "Set" : "Not Set", status.emergencyStop ? "ACTIVE" : "Normal");

        if (ui->teStatus) ui->teStatus->setPlainText(text);
        addLog("✅ System status retrieved", "SUCCESS");
        showStatusBarSuccess(QString("PLC: %1").arg(status.isRunning ? "RUNNING" : "STOPPED"));
    } else {
        addLog(QString("❌ Get status failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        showStatusBarError("Get status failed");
    }
}

void MainWindow::onSetRun()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    if (plc_client_set_run_stop(m_client, 1) == 0) {
        addLog("✅ PLC RUNNING", "SUCCESS");
        showStatusBarSuccess("PLC RUNNING");
    } else {
        addLog("❌ Failed to start PLC", "ERROR");
        showStatusBarError("Failed to start PLC");
    }
}

void MainWindow::onSetStop()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    if (plc_client_set_run_stop(m_client, 0) == 0) {
        addLog("⚠️ PLC STOPPED", "WARNING");
        showStatusBarInfo("PLC STOPPED");
    } else {
        addLog("❌ Failed to stop PLC", "ERROR");
        showStatusBarError("Failed to stop PLC");
    }
}

void MainWindow::onControlDiscrete()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

    // Get device type from combo box
    uint8_t deviceType = 0x59; // Default to Y
    QString deviceName = "Y";
    if (ui->cbCtrlDevice) {
        QString deviceText = ui->cbCtrlDevice->currentText();
        if (deviceText.contains("X")) { deviceType = 0x58; deviceName = "X"; }
        else if (deviceText.contains("Y")) { deviceType = 0x59; deviceName = "Y"; }
        else if (deviceText.contains("M")) { deviceType = 0x4D; deviceName = "M"; }
    }

    uint16_t addr = ui->sbCtrlAddr ? ui->sbCtrlAddr->value() : 0;

    // Get action from combo box
    uint8_t action = 0x03; // Default to SET
    QString actionText = "SET";
    if (ui->cbCtrlAction) {
        actionText = ui->cbCtrlAction->currentText();
        if (actionText == "DISABLE") action = 0x01;
        else if (actionText == "ENABLE") action = 0x02;
        else if (actionText == "SET") action = 0x03;
        else if (actionText == "RESET") action = 0x04;
    }

    addLog(QString("Sending %1 to %2%3 (action=0x%4)")
               .arg(actionText, deviceName)
               .arg(addr)
               .arg(action, 2, 16, QChar('0')), "INFO");

    if (plc_client_control_discrete(m_client, deviceType, addr, action) == 0) {
        addLog(QString("✅ %1 command sent to %2%3")
                   .arg(actionText, deviceName)
                   .arg(addr), "SUCCESS");

        // Update control group box
        if (ui->gbSingleDiscrete) {
            ui->gbSingleDiscrete->setTitle(QString("Single Discrete Control - %1%2 = %3 sent")
                                               .arg(deviceName).arg(addr).arg(actionText));
        }

        // Verify the action
        uint8_t readValue;
        Sleep(100);
        if (plc_client_read_discrete_single(m_client, deviceType, addr, &readValue) == 0) {
            bool isOn = (readValue == 1);
            QString statusText = isOn ? "ON" : "OFF";

            // AUTO-UPDATE DISCRETE TAB!
            updateDiscreteTab(deviceType, addr, readValue);

            if ((action == 0x03 || action == 0x02) && isOn) {
                showStatusBarSuccess(QString("%1%2 = ON (SET) ✓ ").arg(deviceName).arg(addr));
            } else if ((action == 0x01 || action == 0x04) && !isOn) {
                showStatusBarSuccess(QString("%1%2 = OFF (RESET) ✓ ").arg(deviceName).arg(addr));
            } else {
                showStatusBarError(QString("%1%2 = %3 (unexpected)").arg(deviceName).arg(addr).arg(statusText));
            }
        } else {
            showStatusBarSuccess(QString("%1%2 command sent").arg(deviceName).arg(addr));
        }
    } else {
        QString errorMsg = QString("Control failed: %1").arg(plc_client_get_last_error_string(m_client));
        addLog(errorMsg, "ERROR");
        showStatusBarError(errorMsg);
    }
}

// ==================== Random Tab - ALL FUNCTIONS ====================

void MainWindow::onLoadReadTemplate()
{
    if (!ui->twRandomRead) return;

    ui->twRandomRead->setRowCount(0);
    ui->twRandomRead->setColumnCount(4);
    ui->twRandomRead->setHorizontalHeaderLabels({"Item", "Type", "Address", "Value"});
    ui->twRandomRead->horizontalHeader()->setStretchLastSection(true);

    struct ReadTemplate {
        QString type;
        uint32_t deviceType;
        uint16_t address;
    };

    ReadTemplate items[] = {
        {"D (16-bit Register)", 0x44, 100},
        {"M (Bit Internal)", 0x4D, 50},
        {"DD (32-bit Double Word)", 0x4444, 200},
        {"Y (Bit Output)", 0x59, 10},
        {"WS (16-bit Word Step)", 0x5753, 100},
        {"RT (16-bit Retentive Timer)", 0x5254, 50}
    };

    for (int i = 0; i < 6; i++) {
        int row = ui->twRandomRead->rowCount();
        ui->twRandomRead->insertRow(row);

        // Item number
        ui->twRandomRead->setItem(row, 0, new QTableWidgetItem(QString::number(i + 1)));

        // Type - Create combo box in cell
        QComboBox* typeCombo = createTypeComboBox(items[i].type, items[i].deviceType);
        ui->twRandomRead->setCellWidget(row, 1, typeCombo);

        // Address
        QTableWidgetItem* addrItem = new QTableWidgetItem(QString::number(items[i].address));
        addrItem->setTextAlignment(Qt::AlignCenter);
        ui->twRandomRead->setItem(row, 2, addrItem);

        // Value (empty for now)
        ui->twRandomRead->setItem(row, 3, new QTableWidgetItem(""));

        typeCombo->setProperty("deviceType", items[i].deviceType);
    }

    ui->twRandomRead->resizeColumnsToContents();
    ui->twRandomRead->setColumnWidth(0, 50);
    ui->twRandomRead->setColumnWidth(1, 180);
    ui->twRandomRead->setColumnWidth(2, 80);
    addLog("✅ Loaded default read template (6 items with type dropdown)", "SUCCESS");
    showStatusBarSuccess("Loaded default read template");
}

void MainWindow::onLoadWriteTemplate()
{
    if (!ui->twRandomWrite) return;

    ui->twRandomWrite->setRowCount(0);
    ui->twRandomWrite->setColumnCount(4);
    ui->twRandomWrite->setHorizontalHeaderLabels({"Item", "Type", "Address", "Value"});
    ui->twRandomWrite->horizontalHeader()->setStretchLastSection(true);

    struct WriteTemplate {
        QString type;
        uint32_t deviceType;
        uint16_t address;
        uint32_t value;
    };

    WriteTemplate items[] = {
        {"D (16-bit Register)", 0x44, 300, 9999},
        {"M (Bit Internal)", 0x4D, 100, 1},
        {"Y (Bit Output)", 0x59, 20, 0},
        {"DD (32-bit Double Word)", 0x4444, 400, 0x12345678},
        {"WS (16-bit Word Step)", 0x5753, 200, 4321},
        {"RT (16-bit Retentive Timer)", 0x5254, 100, 5678}
    };

    for (int i = 0; i < 6; i++) {
        int row = ui->twRandomWrite->rowCount();
        ui->twRandomWrite->insertRow(row);

        // Item number
        ui->twRandomWrite->setItem(row, 0, new QTableWidgetItem(QString::number(i + 1)));

        // Type - Create combo box in cell
        QComboBox* typeCombo = createTypeComboBox(items[i].type, items[i].deviceType);
        ui->twRandomWrite->setCellWidget(row, 1, typeCombo);

        // Address
        QTableWidgetItem* addrItem = new QTableWidgetItem(QString::number(items[i].address));
        addrItem->setTextAlignment(Qt::AlignCenter);
        ui->twRandomWrite->setItem(row, 2, addrItem);

        // Value
        QString valueStr;
        if (isBitDevice(items[i].deviceType)) {
            valueStr = items[i].value ? "1" : "0";
        } else if (is32BitDevice(items[i].deviceType)) {
            valueStr = QString("0x%1").arg(items[i].value, 8, 16, QChar('0'));
        } else {
            valueStr = QString::number(items[i].value);
        }
        QTableWidgetItem* valItem = new QTableWidgetItem(valueStr);
        valItem->setTextAlignment(Qt::AlignCenter);
        ui->twRandomWrite->setItem(row, 3, valItem);

        typeCombo->setProperty("deviceType", items[i].deviceType);
    }

    ui->twRandomWrite->resizeColumnsToContents();
    ui->twRandomWrite->setColumnWidth(0, 50);
    ui->twRandomWrite->setColumnWidth(1, 180);
    ui->twRandomWrite->setColumnWidth(2, 80);
    addLog("✅ Loaded default write template (6 items with type dropdown)", "SUCCESS");
    showStatusBarSuccess("Loaded default write template");
}

void MainWindow::onClearBoth()
{
    if (ui->twRandomRead) ui->twRandomRead->setRowCount(0);
    if (ui->twRandomWrite) ui->twRandomWrite->setRowCount(0);
    addLog("✅ Cleared both random tables", "INFO");
    showStatusBarInfo("Cleared both random tables");
}

// ==================== Random Tab - Helper Functions ====================

// Get all device type names for combo box
QStringList MainWindow::getDeviceTypeNames()
{
    return {
        "X (Bit Input)",
        "Y (Bit Output)",
        "M (Bit Internal)",
        "S (Bit Step)",
        "T (Bit Timer)",
        "C (Bit Counter)",
        "D (16-bit Register)",
        "R (16-bit Register)",
        "F (16-bit File)",
        "WX (16-bit Word Input)",
        "WY (16-bit Word Output)",
        "WM (16-bit Word Internal)",
        "WS (16-bit Word Step)",
        "WT (16-bit Word Timer)",
        "WC (16-bit Word Counter)",
        "RT (16-bit Retentive Timer)",
        "RC (16-bit Retentive Counter)",
        "DD (32-bit Double Word)",
        "DR (32-bit Double Register)",
        "DF (32-bit Double File)",
        "DWX (32-bit Double Word Input)",
        "DWY (32-bit Double Word Output)",
        "DWM (32-bit Double Word Internal)",
        "DWS (32-bit Double Word Step)",
        "DWT (32-bit Double Word Timer)",
        "DWC (32-bit Double Word Counter)",
        "DRT (32-bit Double Retentive Timer)",
        "DRC (32-bit Double Retentive Counter)"
    };
}

// Get device type code from display name
uint32_t MainWindow::getDeviceTypeCodeFromName(const QString& name)
{
    if (name == "X (Bit Input)") return 0x58;
    if (name == "Y (Bit Output)") return 0x59;
    if (name == "M (Bit Internal)") return 0x4D;
    if (name == "S (Bit Step)") return 0x53;
    if (name == "T (Bit Timer)") return 0x54;
    if (name == "C (Bit Counter)") return 0x43;
    if (name == "D (16-bit Register)") return 0x44;
    if (name == "R (16-bit Register)") return 0x52;
    if (name == "F (16-bit File)") return 0x46;
    if (name == "WX (16-bit Word Input)") return 0x5758;
    if (name == "WY (16-bit Word Output)") return 0x5759;
    if (name == "WM (16-bit Word Internal)") return 0x574D;
    if (name == "WS (16-bit Word Step)") return 0x5753;
    if (name == "WT (16-bit Word Timer)") return 0x5754;
    if (name == "WC (16-bit Word Counter)") return 0x5743;
    if (name == "RT (16-bit Retentive Timer)") return 0x5254;
    if (name == "RC (16-bit Retentive Counter)") return 0x5243;
    if (name == "DD (32-bit Double Word)") return 0x4444;
    if (name == "DR (32-bit Double Register)") return 0x4452;
    if (name == "DF (32-bit Double File)") return 0x4446;
    if (name == "DWX (32-bit Double Word Input)") return 0x445758;
    if (name == "DWY (32-bit Double Word Output)") return 0x445759;
    if (name == "DWM (32-bit Double Word Internal)") return 0x44574D;
    if (name == "DWS (32-bit Double Word Step)") return 0x445753;
    if (name == "DWT (32-bit Double Word Timer)") return 0x445754;
    if (name == "DWC (32-bit Double Word Counter)") return 0x445743;
    if (name == "DRT (32-bit Double Retentive Timer)") return 0x445254;
    if (name == "DRC (32-bit Double Retentive Counter)") return 0x445243;
    return 0x44; // Default to D
}

// Check if device type is bit
bool MainWindow::isBitDevice(uint32_t deviceType)
{
    return (deviceType == 0x58 || deviceType == 0x59 || deviceType == 0x4D ||
            deviceType == 0x53 || deviceType == 0x54 || deviceType == 0x43);
}

// Check if device type is 32-bit
bool MainWindow::is32BitDevice(uint32_t deviceType)
{
    return (deviceType == 0x4444 || deviceType == 0x4452 || deviceType == 0x4446 ||
            deviceType == 0x445758 || deviceType == 0x445759 || deviceType == 0x44574D ||
            deviceType == 0x445753 || deviceType == 0x445754 || deviceType == 0x445743 ||
            deviceType == 0x445254 || deviceType == 0x445243);
}

// Create a combo box for device type selection
QComboBox* MainWindow::createTypeComboBox(const QString& currentType, uint32_t deviceType)
{
    QComboBox* combo = new QComboBox();
    combo->addItems(getDeviceTypeNames());

    // Find and set current index
    QString currentDisplay = currentType;
    if (!currentDisplay.isEmpty()) {
        int index = combo->findText(currentDisplay);
        if (index >= 0) {
            combo->setCurrentIndex(index);
        } else {
            // Try to match by device type
            for (int i = 0; i < combo->count(); i++) {
                QString itemText = combo->itemText(i);
                if (getDeviceTypeCodeFromName(itemText) == deviceType) {
                    combo->setCurrentIndex(i);
                    break;
                }
            }
        }
    }

    return combo;
}

// ==================== Random Tab - Read Table Operations ====================

void MainWindow::onReadAdd()
{
    if (!ui->twRandomRead) return;

    int row = ui->twRandomRead->rowCount();
    ui->twRandomRead->insertRow(row);

    ui->twRandomRead->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));

    QComboBox* typeCombo = createTypeComboBox("D (16-bit Register)", 0x44);
    ui->twRandomRead->setCellWidget(row, 1, typeCombo);

    QTableWidgetItem* addrItem = new QTableWidgetItem("100");
    addrItem->setTextAlignment(Qt::AlignCenter);
    ui->twRandomRead->setItem(row, 2, addrItem);
    ui->twRandomRead->setItem(row, 3, new QTableWidgetItem(""));

    typeCombo->setProperty("deviceType", (uint32_t)0x44);

    ui->twRandomRead->resizeColumnsToContents();
    showStatusBarInfo("Added read item");
}

void MainWindow::onReadRemove()
{
    if (!ui->twRandomRead) return;

    int row = ui->twRandomRead->currentRow();
    if (row >= 0) {
        ui->twRandomRead->removeRow(row);
        for (int i = row; i < ui->twRandomRead->rowCount(); i++) {
            QTableWidgetItem* item = ui->twRandomRead->item(i, 0);
            if (item) {
                item->setText(QString::number(i + 1));
            }
        }
        showStatusBarInfo("Removed read item");
    }
}

void MainWindow::onReadClear()
{
    if (ui->twRandomRead) ui->twRandomRead->setRowCount(0);
    addLog("✅ Cleared random read table", "INFO");
    showStatusBarInfo("Cleared read table");
}

// ==================== Random Tab - Write Table Operations ====================

void MainWindow::onWriteAdd()
{
    if (!ui->twRandomWrite) return;

    int row = ui->twRandomWrite->rowCount();
    ui->twRandomWrite->insertRow(row);

    ui->twRandomWrite->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));

    QComboBox* typeCombo = createTypeComboBox("D (16-bit Register)", 0x44);
    ui->twRandomWrite->setCellWidget(row, 1, typeCombo);

    QTableWidgetItem* addrItem = new QTableWidgetItem("300");
    addrItem->setTextAlignment(Qt::AlignCenter);
    ui->twRandomWrite->setItem(row, 2, addrItem);

    QTableWidgetItem* valItem = new QTableWidgetItem("0");
    valItem->setTextAlignment(Qt::AlignCenter);
    ui->twRandomWrite->setItem(row, 3, valItem);

    typeCombo->setProperty("deviceType", (uint32_t)0x44);

    ui->twRandomWrite->resizeColumnsToContents();
    showStatusBarInfo("Added write item");
}

void MainWindow::onWriteRemove()
{
    if (!ui->twRandomWrite) return;

    int row = ui->twRandomWrite->currentRow();
    if (row >= 0) {
        ui->twRandomWrite->removeRow(row);
        for (int i = row; i < ui->twRandomWrite->rowCount(); i++) {
            QTableWidgetItem* item = ui->twRandomWrite->item(i, 0);
            if (item) {
                item->setText(QString::number(i + 1));
            }
        }
        showStatusBarInfo("Removed write item");
    }
}

void MainWindow::onWriteClear()
{
    if (ui->twRandomWrite) ui->twRandomWrite->setRowCount(0);
    addLog("✅ Cleared random write table", "INFO");
    showStatusBarInfo("Cleared write table");
}

void MainWindow::onRandomRead()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }
    if (!ui->twRandomRead) return;

    int count = ui->twRandomRead->rowCount();
    if (count == 0) {
        addLog("No items to read. Click 'Load Default Read' or add items.", "WARNING");
        showStatusBarError("No items to read");
        return;
    }

    addLog(QString("=== Random Mixed Read (CMD 48H) - %1 items ===").arg(count), "INFO");

    std::vector<RandomReadItem> items;
    std::vector<QString> displayNames;

    for (int i = 0; i < count; i++) {
        // Get type from combo box
        QComboBox* typeCombo = qobject_cast<QComboBox*>(ui->twRandomRead->cellWidget(i, 1));
        if (!typeCombo) {
            addLog(QString("Row %1: Invalid type selection").arg(i + 1), "WARNING");
            continue;
        }

        QString typeText = typeCombo->currentText();
        uint32_t deviceType = getDeviceTypeCodeFromName(typeText);

        // Get address
        QTableWidgetItem* addrItem = ui->twRandomRead->item(i, 2);
        if (!addrItem) continue;
        uint16_t address = addrItem->text().toUShort();

        // Determine if bit device
        uint8_t isBit = isBitDevice(deviceType) ? 1 : 0;

        RandomReadItem item;
        item.deviceType = deviceType;
        item.address = address;
        item.isBit = isBit;
        items.push_back(item);
        displayNames.push_back(typeText);
    }

    if (items.empty()) {
        addLog("No valid items to read", "WARNING");
        showStatusBarError("No valid items to read");
        return;
    }

    std::vector<RandomReadResult> results(items.size());

    if (plc_client_random_read(m_client, items.data(), (uint16_t)items.size(), results.data()) == 0) {
        addLog("✅ Random read successful:", "SUCCESS");

        for (size_t i = 0; i < results.size(); i++) {
            QString valueStr;
            if (items[i].isBit) {
                valueStr = results[i].value ? "ON" : "OFF";
            } else if (is32BitDevice(items[i].deviceType)) {
                valueStr = QString("%1 (0x%2)").arg(results[i].value).arg(results[i].value, 8, 16, QChar('0'));
            } else {
                valueStr = QString::number(results[i].value);
            }
            addLog(QString("  %1 = %2").arg(displayNames[i], valueStr), "INFO");

            // Update table with result
            if (i < (size_t)ui->twRandomRead->rowCount()) {
                QTableWidgetItem* valItem = ui->twRandomRead->item((int)i, 3);
                if (valItem) {
                    valItem->setText(valueStr);
                } else {
                    ui->twRandomRead->setItem((int)i, 3, new QTableWidgetItem(valueStr));
                }
                if (valItem) valItem->setForeground(QColor("green"));
            }
        }
        ui->twRandomRead->resizeColumnsToContents();
        showStatusBarSuccess(QString("Random read: %1 items").arg(items.size()));
    } else {
        addLog(QString("❌ Random read failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        showStatusBarError("Random read failed");
    }
}

void MainWindow::onRandomWrite()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }
    if (!ui->twRandomWrite) return;

    int count = ui->twRandomWrite->rowCount();
    if (count == 0) {
        addLog("No items to write. Click 'Load Default Write' or add items.", "WARNING");
        showStatusBarError("No items to write");
        return;
    }

    addLog(QString("=== Random Mixed Write (CMD 49H) - %1 items ===").arg(count), "INFO");

    std::vector<RandomWriteItem> items;
    std::vector<QString> displayNames;

    for (int i = 0; i < count; i++) {
        // Get type from combo box
        QComboBox* typeCombo = qobject_cast<QComboBox*>(ui->twRandomWrite->cellWidget(i, 1));
        if (!typeCombo) {
            addLog(QString("Row %1: Invalid type selection").arg(i + 1), "WARNING");
            continue;
        }

        QString typeText = typeCombo->currentText();
        uint32_t deviceType = getDeviceTypeCodeFromName(typeText);

        // Get address
        QTableWidgetItem* addrItem = ui->twRandomWrite->item(i, 2);
        if (!addrItem) continue;
        uint16_t address = addrItem->text().toUShort();

        // Get value
        QTableWidgetItem* valItem = ui->twRandomWrite->item(i, 3);
        if (!valItem) continue;
        QString valueText = valItem->text();

        // Determine if bit device
        uint8_t isBit = isBitDevice(deviceType) ? 1 : 0;

        // Parse value
        uint32_t value = 0;
        if (isBit) {
            value = (valueText.toLower() == "on" || valueText.toInt() == 1) ? 1 : 0;
        } else if (is32BitDevice(deviceType)) {
            if (valueText.startsWith("0x", Qt::CaseInsensitive)) {
                value = valueText.mid(2).toUInt(nullptr, 16);
            } else {
                value = valueText.toUInt();
            }
        } else {
            value = valueText.toUInt();
        }

        RandomWriteItem item;
        item.deviceType = deviceType;
        item.address = address;
        item.isBit = isBit;
        item.value = value;
        items.push_back(item);
        displayNames.push_back(typeText);
    }

    if (items.empty()) {
        addLog("No valid items to write", "WARNING");
        showStatusBarError("No valid items to write");
        return;
    }

    if (plc_client_random_write(m_client, items.data(), (uint16_t)items.size()) == 0) {
        addLog("✅ Random write successful!", "SUCCESS");
        for (size_t i = 0; i < items.size(); i++) {
            QString valueStr;
            if (items[i].isBit) {
                valueStr = items[i].value ? "ON" : "OFF";
            } else if (is32BitDevice(items[i].deviceType)) {
                valueStr = QString("0x%1").arg(items[i].value, 8, 16, QChar('0'));
            } else {
                valueStr = QString::number(items[i].value);
            }
            addLog(QString("  %1 = %2").arg(displayNames[i], valueStr), "INFO");
        }
        addLog(QString("  All %1 items written in ONE request!").arg(items.size()), "INFO");
        showStatusBarSuccess(QString("Random write: %1 items").arg(items.size()));
    } else {
        addLog(QString("❌ Random write failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        showStatusBarError("Random write failed");
    }
}

// ==================== Diagnostics Tab ====================

void MainWindow::onLoopbackTest()
{
    if (!m_connected) {
        addLog("Not connected", "ERROR");
        showStatusBarError("Not connected to PLC");
        return;
    }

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
            showStatusBarSuccess("Loopback PASSED!");
        } else {
            addLog("⚠️ Loopback completed but data mismatch", "WARNING");
            showStatusBarError("Loopback data mismatch");
        }
    } else {
        addLog(QString("❌ Loopback failed: %1").arg(plc_client_get_last_error_string(m_client)), "ERROR");
        showStatusBarError("Loopback failed");
    }
}

// ==================== Log Tab ====================

void MainWindow::onClearLog()
{
    if (ui->pteLog) ui->pteLog->clear();
    addLog("Log cleared", "INFO");
    showStatusBarInfo("Log cleared");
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
            showStatusBarSuccess("Log saved");
        } else {
            showStatusBarError("Failed to save log");
        }
    }
}

void MainWindow::onAutoScrollChanged(bool checked)
{
    addLog(QString("Auto-scroll %1").arg(checked ? "enabled" : "disabled"), "INFO");
    showStatusBarInfo(QString("Auto-scroll %1").arg(checked ? "enabled" : "disabled"));
}
