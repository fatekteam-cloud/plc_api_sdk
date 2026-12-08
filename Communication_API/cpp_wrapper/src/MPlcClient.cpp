#include "MPlcClient.hpp"

#if defined(FATEK_BUILD_ASCII)
#include "plc_client_ascii.h"
#else
#include "plc_client_binary.h"
#endif
#include <cstring>
#include <cstdio>
#include <algorithm>

namespace MPlc {

// ==================== SystemStatus Implementation ====================

std::string SystemStatus::toString() const {
    std::string result;
    result += "PLC Status:\n";
    result += "  RUN:           " + std::string(isRunning ? "RUNNING" : "STOPPED") + "\n";
    result += "  Battery Low:   " + std::string(batteryLow ? "WARNING" : "OK") + "\n";
    result += "  Checksum Err:  " + std::string(checksumError ? "ERROR" : "OK") + "\n";
    result += "  SD Card:       " + std::string(memoryCardPresent ? "Present" : "None") + "\n";
    result += "  WDT Timeout:   " + std::string(watchdogTimeout ? "TIMEOUT" : "OK") + "\n";
    result += "  ID Set:        " + std::string(idSet ? "Set" : "Not Set") + "\n";
    result += "  Emergency Stop:" + std::string(emergencyStop ? "ACTIVE" : "Normal") + "\n";
    return result;
}

#if defined(FATEK_BUILD_ASCII)

std::string DetailSystemStatus::toString() const {
    // Status 2: 0x00 = MA, 0x01 = MC. Status 3: 0x00 = 10, 0x01 = 14, 0x02 = 20.
    const char* cpuType = (plcType == 0x00) ? "MA"
                        : (plcType == 0x01) ? "MC"
                        : "reserved";
    const char* ioPoints = (ioPointCode == 0x00) ? "10"
                         : (ioPointCode == 0x01) ? "14"
                         : (ioPointCode == 0x02) ? "20"
                         : "reserved";

    char osVersionText[16];
    std::snprintf(osVersionText, sizeof(osVersionText), "V%u.%ux",
                  (unsigned)(osVersion >> 4), (unsigned)(osVersion & 0x0F));

    std::string result;
    result += "PLC Detailed Status:\n";
    result += "  RUN:            " + std::string(isRunning ? "RUNNING" : "STOPPED") + "\n";
    result += "  Battery Low:    " + std::string(batteryLow ? "WARNING" : "OK") + "\n";
    result += "  Checksum Err:   " + std::string(checksumError ? "ERROR" : "OK") + "\n";
    result += "  SD Card:        " + std::string(memoryCardPresent ? "Present" : "None") + "\n";
    result += "  WDT Timeout:    " + std::string(watchdogTimeout ? "TIMEOUT" : "OK") + "\n";
    result += "  ID Set:         " + std::string(idSet ? "Set" : "Not Set") + "\n";
    result += "  Emergency Stop: " + std::string(emergencyStop ? "ACTIVE" : "Normal") + "\n";
    result += "  CPU type:       " + std::string(cpuType) + "\n";
    result += "  I/O points:     " + std::string(ioPoints) + "\n";
    result += "  OS version:     " + std::string(osVersionText) + "\n";
    result += "  Ladder size:    " + std::to_string(ladderSize) + " words\n";
    result += "  Discrete in:    " + std::to_string(discreteInput) + "\n";
    result += "  Discrete out:   " + std::to_string(discreteOutput) + "\n";
    result += "  Register in:    " + std::to_string(registerInput) + "\n";
    result += "  Register out:   " + std::to_string(registerOutput) + "\n";
    result += "  M relay:        " + std::to_string(mRelay) + "\n";
    result += "  S relay:        " + std::to_string(sRelay) + "\n";
    result += "  L relay:        " + std::to_string(lRelay) + "\n";
    result += "  R register:     " + std::to_string(rRegister) + "\n";
    result += "  D register:     " + std::to_string(dRegister) + "\n";
    result += "  Timer:          " + std::to_string(timer) + "\n";
    result += "  Counter:        " + std::to_string(counter) + "\n";
    return result;
}

#endif /* FATEK_BUILD_ASCII */

// ==================== Client Implementation ====================

struct Client::Impl {
    PlcClient* client = nullptr;
    ExtendedConnectionParams params;

    struct Subscription {
        SubscriptionHandle handle;
        std::string name;
        DataChangeCallback callback;
        int intervalMs;
        uint32_t lastValue;
        bool isRegister;
        uint32_t deviceType;
        uint16_t address;
        std::atomic<bool> active;
        std::unique_ptr<std::thread> thread;
    };

    std::unordered_map<SubscriptionHandle, std::unique_ptr<Subscription>> subscriptions;
    std::atomic<SubscriptionHandle> nextHandle{1};
    std::mutex subscriptionsMutex;
    std::atomic<bool> stopAll{false};

    std::function<void(bool, const std::string&)> connectionCallback;
    std::function<void(int, const std::string&)> errorCallback;

    Impl() {
        client = plc_client_create();
        if (!client) {
            throw PlcException("Failed to create PLC client");
        }
    }

    ~Impl() {
        stopAll = true;
        {
            std::lock_guard<std::mutex> lock(subscriptionsMutex);
            for (auto& pair : subscriptions) {
                if (pair.second->thread && pair.second->thread->joinable()) {
                    pair.second->thread->join();
                }
            }
            subscriptions.clear();
        }
        if (client) {
            plc_client_disconnect(client);
            plc_client_destroy(client);
        }
    }
    
    // FIXED: runSubscription now uses read_register_ex
    void runSubscription(Subscription* sub) {
        while (sub->active && !stopAll) {
            std::this_thread::sleep_for(std::chrono::milliseconds(sub->intervalMs));

            if (!plc_client_is_connected(client)) {
                continue;
            }

            uint32_t currentValue = 0;
            int result = -1;

            if (sub->isRegister) {
                uint16_t val;
                result = plc_client_read_register_ex(client, sub->deviceType, sub->address, &val);
                currentValue = val;
            } else {
                uint8_t val;
                result = plc_client_read_discrete_single(client, static_cast<uint8_t>(sub->deviceType), sub->address, &val);
                currentValue = val;
            }

            if (result == 0 && currentValue != sub->lastValue) {
                sub->lastValue = currentValue;
                if (sub->callback) {
                    sub->callback(sub->name, currentValue);
                }
            }
        }
    }

    void checkConnected() {
        if (!plc_client_is_connected(client)) {
            throw PlcException("Not connected to PLC");
        }
    }

    void checkResult(int result, const std::string& operation) {
        if (result != 0) {
            std::string error = plc_client_get_last_error_string(client);
            if (errorCallback) {
                errorCallback(plc_client_get_last_error(client), error);
            }
            throw PlcException(operation + " failed: " + error,
                              plc_client_get_last_error(client));
        }
    }
};

// ==================== Constructor / Destructor ====================

Client::Client() : m_impl(std::make_unique<Impl>()) {}
Client::~Client() = default;
Client::Client(Client&& other) noexcept = default;
Client& Client::operator=(Client&& other) noexcept = default;


// ==================== Protocol Identification ====================

std::string Client::protocolName() const {
    return MPLC_PROTOCOL_NAME;
}

// ==================== Connection ====================
void Client::connect(const ConnectionParams& params) {
    ExtendedConnectionParams extParams;
    extParams.type = ConnectionType::ETHERNET;
    extParams.ipAddress = params.ipAddress;
    extParams.port = params.port;
    extParams.timeoutMs = params.timeoutMs;
    extParams.retryCount = params.retryCount;
    extParams.stationId = params.stationId;

    connectEx(extParams);
}

void Client::connectEx(const ExtendedConnectionParams& params) {

    ::ExtendedConnectionParams cParams;
    std::memset(&cParams, 0, sizeof(cParams));
    cParams.type = static_cast<::ConnectionType>(params.type);
    cParams.timeoutMs = params.timeoutMs;
    cParams.retryCount = params.retryCount;
    cParams.stationId = params.stationId;

    if (params.type == ConnectionType::ETHERNET) {
        cParams.connection.ethernet.ipAddress =
            const_cast<char*>(params.ipAddress.c_str());
        cParams.connection.ethernet.port = params.port;
    } else {
        std::strncpy(cParams.connection.serial.portName,
                     params.serial.portName.c_str(), 15);
        cParams.connection.serial.portName[15] = '\0';
        cParams.connection.serial.baudRate = params.serial.baudRate;
        cParams.connection.serial.dataBits = params.serial.dataBits;
        cParams.connection.serial.stopBits = params.serial.stopBits;
        cParams.connection.serial.parity   = params.serial.parity;
    }
    
    int result = plc_client_connect_ex(m_impl->client, &cParams);
    if (result != 0) {
        std::string error = plc_client_get_last_error_string(m_impl->client);
        if (m_impl->errorCallback) {
            m_impl->errorCallback(result, error);
        }
        throw PlcException("Connection failed: " + error);
    }
    m_impl->params = params;

    if (m_impl->connectionCallback) {
        std::string msg = (params.type == ConnectionType::ETHERNET) ?
                          "Connected to " + params.ipAddress :
                          "Connected to " + params.serial.portName;
        m_impl->connectionCallback(true, msg);
    }
}

// ==================== Primitive-Only Connect ====================

void Client::connectSerial(const std::string& portName,
                           int baudRate, int dataBits, int stopBits,
                           char parity, uint8_t stationId, int timeoutMs) {
    int result = plc_client_connect_serial(
                    m_impl->client, portName.c_str(),
                    baudRate, dataBits, stopBits, parity,
                    stationId, timeoutMs);

    if (result != 0) {
        std::string error = plc_client_get_last_error_string(m_impl->client);
        if (m_impl->errorCallback) m_impl->errorCallback(result, error);
        throw PlcException("Serial connection failed: " + error);
    }

    m_impl->params.type      = ConnectionType::SERIAL;
    m_impl->params.timeoutMs = timeoutMs;
    m_impl->params.stationId = stationId;
    m_impl->params.serial.portName = portName;
    m_impl->params.serial.baudRate = baudRate;
    m_impl->params.serial.dataBits = dataBits;
    m_impl->params.serial.stopBits = stopBits;
    m_impl->params.serial.parity   = parity;

    if (m_impl->connectionCallback) {
        m_impl->connectionCallback(true, "Connected to " + portName);
    }
}

void Client::connectEthernet(const std::string& ipAddress, int port,
                             uint8_t stationId, int timeoutMs) {
    int result = plc_client_connect_ethernet(
                    m_impl->client, ipAddress.c_str(),
                    port, stationId, timeoutMs);

    if (result != 0) {
        std::string error = plc_client_get_last_error_string(m_impl->client);
        if (m_impl->errorCallback) m_impl->errorCallback(result, error);
        throw PlcException("Ethernet connection failed: " + error);
    }

    m_impl->params.type      = ConnectionType::ETHERNET;
    m_impl->params.timeoutMs = timeoutMs;
    m_impl->params.stationId = stationId;
    m_impl->params.ipAddress = ipAddress;
    m_impl->params.port      = port;

    if (m_impl->connectionCallback) {
        m_impl->connectionCallback(true, "Connected to " + ipAddress);
    }
}



void Client::disconnect() {
    plc_client_disconnect(m_impl->client);
}

bool Client::isConnected() const noexcept {
    return plc_client_is_connected(m_impl->client) != 0;
}

// ==================== Word Device Operations (16-bit) ====================

uint16_t Client::readWordDevice(ExtendedDeviceType type, uint16_t address) {
    m_impl->checkConnected();
    uint16_t value;
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_read_register_ex(m_impl->client, deviceTypeVal, address, &value);
    m_impl->checkResult(result, "Read word device");
    return value;
}

void Client::writeWordDevice(ExtendedDeviceType type, uint16_t address, uint16_t value) {
    m_impl->checkConnected();
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_write_register_ex(m_impl->client, deviceTypeVal, address, value);
    m_impl->checkResult(result, "Write word device");
}

// ==================== Batch 32-bit operations ====================

std::vector<uint32_t> Client::readRegisters32(ExtendedDeviceType type,
                                               uint16_t startAddress, uint16_t count) {
    std::vector<uint32_t> values(count);
    readRegisters32(static_cast<uint32_t>(type), startAddress, count, values);
    return values;
}

void Client::writeRegisters32(ExtendedDeviceType type, uint16_t startAddress,
                               const std::vector<uint32_t>& values) {
    writeRegisters32(static_cast<uint32_t>(type), startAddress,
                     static_cast<uint16_t>(values.size()), values.data());
}

// ==================== Batch Operations for any device type ====================

void Client::readRegistersEx(uint32_t deviceType, uint16_t startAddress,
                              uint16_t count, std::vector<uint16_t>& values) {
    m_impl->checkConnected();
    values.resize(count);
    int result = plc_client_read_registers_ex(m_impl->client, deviceType,
                                               startAddress, count, values.data());
    m_impl->checkResult(result, "Read registers ex");
}

void Client::writeRegistersEx(uint32_t deviceType, uint16_t startAddress,
                               uint16_t count, const uint16_t* values) {
    m_impl->checkConnected();
    int result = plc_client_write_registers_ex(m_impl->client, deviceType,
                                                startAddress, count, values);
    m_impl->checkResult(result, "Write registers ex");
}

void Client::readRegisters32(uint32_t deviceType, uint16_t startAddress,
                              uint16_t count, std::vector<uint32_t>& values) {
    m_impl->checkConnected();
    values.resize(count);
    int result = plc_client_read_registers_32(m_impl->client, deviceType,
                                               startAddress, count, values.data());
    m_impl->checkResult(result, "Read registers 32");
}

void Client::writeRegisters32(uint32_t deviceType, uint16_t startAddress,
                               uint16_t count, const uint32_t* values) {
    m_impl->checkConnected();
    int result = plc_client_write_registers_32(m_impl->client, deviceType,
                                                startAddress, count, values);
    m_impl->checkResult(result, "Write registers 32");
}

// ==================== Discrete Operations ====================

bool Client::readDiscrete(uint8_t deviceType, uint16_t address) {
    m_impl->checkConnected();
    uint8_t value;
    int result = plc_client_read_discrete_single(m_impl->client, deviceType, address, &value);
    m_impl->checkResult(result, "Read discrete");
    return value != 0;
}

void Client::writeDiscrete(uint8_t deviceType, uint16_t address, bool value) {
    m_impl->checkConnected();
    uint8_t val = value ? 1 : 0;
    int result = plc_client_write_discrete_single(m_impl->client, deviceType, address, val);
    m_impl->checkResult(result, "Write discrete");
}

// ==================== PLC Control ====================

SystemStatus Client::getSystemStatus() {
    m_impl->checkConnected();

    PlcSystemStatus cStatus;
    int result = plc_client_get_system_status(m_impl->client, &cStatus);
    m_impl->checkResult(result, "Get system status");

    SystemStatus status;
    status.isRunning = cStatus.isRunning != 0;
    status.batteryLow = cStatus.batteryLow != 0;
    status.checksumError = cStatus.checksumError != 0;
    status.memoryCardPresent = cStatus.memoryCardPresent != 0;
    status.watchdogTimeout = cStatus.watchdogTimeout != 0;
    status.idSet = cStatus.idSet != 0;
    status.emergencyStop = cStatus.emergencyStop != 0;
    return status;
}

void Client::setRunStop(bool run) {
    m_impl->checkConnected();
    int result = plc_client_set_run_stop(m_impl->client, run ? 1 : 0);
    m_impl->checkResult(result, "Set RUN/STOP");
}

#if defined(FATEK_BUILD_ASCII)
DetailSystemStatus Client::getDetailSystemStatus() {
    m_impl->checkConnected();

    PlcDetailSystemStatus cStatus;
    int result = plc_client_get_detail_system_status(m_impl->client, &cStatus);
    m_impl->checkResult(result, "Get detailed system status");

    DetailSystemStatus status;
    status.isRunning         = cStatus.isRunning         != 0;
    status.batteryLow        = cStatus.batteryLow        != 0;
    status.checksumError     = cStatus.checksumError     != 0;
    status.memoryCardPresent = cStatus.memoryCardPresent != 0;
    status.watchdogTimeout   = cStatus.watchdogTimeout   != 0;
    status.idSet             = cStatus.idSet             != 0;
    status.emergencyStop     = cStatus.emergencyStop     != 0;

    status.plcType      = cStatus.plcType;
    status.ioPointCode  = cStatus.ioPointCode;
    status.osVersion    = cStatus.osVersion;

    status.ladderSize     = cStatus.ladderSize;
    status.discreteInput  = cStatus.discreteInput;
    status.discreteOutput = cStatus.discreteOutput;
    status.registerInput  = cStatus.registerInput;
    status.registerOutput = cStatus.registerOutput;
    status.mRelay         = cStatus.mRelay;
    status.sRelay         = cStatus.sRelay;
    status.lRelay         = cStatus.lRelay;
    status.rRegister      = cStatus.rRegister;
    status.dRegister      = cStatus.dRegister;
    status.timer          = cStatus.timer;
    status.counter        = cStatus.counter;

    std::memcpy(status.raw, cStatus.raw, sizeof(status.raw));
    return status;
}
#endif /* FATEK_BUILD_ASCII */

void Client::controlDiscrete(uint8_t deviceType, uint16_t address, uint8_t action) {
    m_impl->checkConnected();
    int result = plc_client_control_discrete(m_impl->client, deviceType, address, action);
    m_impl->checkResult(result, "Control discrete");
}

std::vector<bool> Client::readEnableStatus(uint8_t deviceType, uint16_t startAddress, uint16_t count) {
    m_impl->checkConnected();
    std::vector<uint8_t> enabled(count);
    int result = plc_client_read_enable_status(m_impl->client, deviceType, startAddress, count, enabled.data());
    m_impl->checkResult(result, "Read enable status");

    std::vector<bool> results(count);
    for (size_t i = 0; i < count; i++) {
        results[i] = enabled[i] != 0;
    }
    return results;
}

// ==================== Diagnostics ====================

std::vector<uint8_t> Client::loopbackTest(const std::vector<uint8_t>& data) {
    m_impl->checkConnected();

    std::vector<uint8_t> response(data.size());
    size_t responseLen;
    int result = plc_client_loopback_test(m_impl->client, data.data(), data.size(),
                                           response.data(), &responseLen);
    m_impl->checkResult(result, "Loopback test");

    response.resize(responseLen);
    return response;
}

std::string Client::getLastError() const {
    return plc_client_get_last_error_string(m_impl->client);
}

// ==================== Configuration ====================

void Client::setTimeout(int timeoutMs) {
    plc_client_set_timeout(m_impl->client, timeoutMs);
}

void Client::setRetryCount(int retryCount) {
    plc_client_set_retry_count(m_impl->client, retryCount);
}

// ==================== Subscription Implementation ====================

SubscriptionHandle Client::subscribeRegister(uint16_t address, DataChangeCallback callback, int intervalMs) {
    return subscribeRegisterEx(0x44, address, callback, intervalMs);
}

SubscriptionHandle Client::subscribeRegisterEx(uint32_t deviceType, uint16_t address, DataChangeCallback callback, int intervalMs) {
    m_impl->checkConnected();

    auto sub = std::make_unique<Impl::Subscription>();
    SubscriptionHandle handle = m_impl->nextHandle++;

    std::string deviceName;
    if (deviceType == 0x44) deviceName = "D";
    else if (deviceType == 0x52) deviceName = "R";
    else if (deviceType == 0x46) deviceName = "F";
    else if (deviceType == 0x5758) deviceName = "WX";
    else if (deviceType == 0x5759) deviceName = "WY";
    else if (deviceType == 0x574D) deviceName = "WM";
    else if (deviceType == 0x5753) deviceName = "WS";
    else if (deviceType == 0x5754) deviceName = "WT";
    else if (deviceType == 0x5743) deviceName = "WC";
    else if (deviceType == 0x5254) deviceName = "RT";
    else if (deviceType == 0x5243) deviceName = "RC";
    else deviceName = "REG";
    
    sub->handle = handle;
    sub->name = deviceName + std::to_string(address);
    sub->callback = callback;
    sub->intervalMs = intervalMs;
    sub->lastValue = 0;
    sub->isRegister = true;
    sub->deviceType = deviceType;
    sub->address = address;
    sub->active = true;

    uint16_t initialValue;
    if (plc_client_read_register_ex(m_impl->client, deviceType, address, &initialValue) == 0) {
        sub->lastValue = initialValue;
    }

    sub->thread = std::make_unique<std::thread>([this, sub = sub.get()]() {
        m_impl->runSubscription(sub);
    });

    std::lock_guard<std::mutex> lock(m_impl->subscriptionsMutex);
    m_impl->subscriptions[handle] = std::move(sub);

    return handle;
}

SubscriptionHandle Client::subscribeDiscrete(uint8_t deviceType, uint16_t address, DataChangeCallback callback, int intervalMs) {
    m_impl->checkConnected();

    auto sub = std::make_unique<Impl::Subscription>();
    SubscriptionHandle handle = m_impl->nextHandle++;

    std::string deviceName;
    switch (deviceType) {
        case 0x58: deviceName = "X"; break;
        case 0x59: deviceName = "Y"; break;
        case 0x4D: deviceName = "M"; break;
        case 0x53: deviceName = "S"; break;
        case 0x54: deviceName = "T"; break;
        case 0x43: deviceName = "C"; break;
        default: deviceName = "?";
    }

    sub->handle = handle;
    sub->name = deviceName + std::to_string(address);
    sub->callback = callback;
    sub->intervalMs = intervalMs;
    sub->lastValue = 0;
    sub->isRegister = false;
    sub->deviceType = static_cast<uint32_t>(deviceType);
    sub->address = address;
    sub->active = true;
    
    // Read initial value
    uint8_t initialValue;
    if (plc_client_read_discrete_single(m_impl->client, deviceType, address, &initialValue) == 0) {
        sub->lastValue = initialValue;
    }

    sub->thread = std::make_unique<std::thread>([this, sub = sub.get()]() {
        m_impl->runSubscription(sub);
    });

    std::lock_guard<std::mutex> lock(m_impl->subscriptionsMutex);
    m_impl->subscriptions[handle] = std::move(sub);

    return handle;
}

void Client::unsubscribe(SubscriptionHandle handle) {
    std::lock_guard<std::mutex> lock(m_impl->subscriptionsMutex);
    auto it = m_impl->subscriptions.find(handle);
    if (it != m_impl->subscriptions.end()) {
        it->second->active = false;
        if (it->second->thread && it->second->thread->joinable()) {
            it->second->thread->join();
        }
        m_impl->subscriptions.erase(it);
    }
}

void Client::unsubscribeAll() {
    std::lock_guard<std::mutex> lock(m_impl->subscriptionsMutex);
    for (auto& pair : m_impl->subscriptions) {
        pair.second->active = false;
        if (pair.second->thread && pair.second->thread->joinable()) {
            pair.second->thread->join();
        }
    }
    m_impl->subscriptions.clear();
}

void Client::setConnectionCallback(std::function<void(bool connected, const std::string& message)> callback) {
    m_impl->connectionCallback = callback;
}

void Client::setErrorCallback(std::function<void(int errorCode, const std::string& message)> callback) {
    m_impl->errorCallback = callback;
}

// ==================== String Address Operations ====================

uint32_t Client::read(const std::string& address) {
    m_impl->checkConnected();
    uint32_t value;
    int result = plc_client_read_string(m_impl->client, address.c_str(), &value);
    m_impl->checkResult(result, "Read " + address);
    return value;
}

void Client::write(const std::string& address, uint32_t value) {
    m_impl->checkConnected();
    int result = plc_client_write_string(m_impl->client, address.c_str(), value);
    m_impl->checkResult(result, "Write " + address);
}

std::vector<uint32_t> Client::readMultiple(const std::vector<std::string>& addresses) {
    m_impl->checkConnected();

    std::vector<const char*> addrPtrs;
    for (const auto& addr : addresses) {
        addrPtrs.push_back(addr.c_str());
    }

    std::vector<uint32_t> values(addresses.size());
    int result = plc_client_read_multiple_string(m_impl->client, addrPtrs.data(),
                                                   (int)addresses.size(), values.data());
    m_impl->checkResult(result, "Read multiple");
    return values;
}

void Client::writeMultiple(const std::vector<std::string>& addresses,
                           const std::vector<uint32_t>& values) {
    if (addresses.size() != values.size()) {
        throw PlcException("Address and value count mismatch");
    }

    m_impl->checkConnected();

    std::vector<const char*> addrPtrs;
    for (const auto& addr : addresses) {
        addrPtrs.push_back(addr.c_str());
    }

    int result = plc_client_write_multiple_string(m_impl->client, addrPtrs.data(),
                                                    values.data(), (int)addresses.size());
    m_impl->checkResult(result, "Write multiple");
}

// ==================== Convenience String Address Methods ====================

float Client::readFloat(const std::string& address) {
    m_impl->checkConnected();
    float value;
    int result = plc_client_read_typed(m_impl->client, address.c_str(), DATA_TYPE_FLOAT, &value);
    m_impl->checkResult(result, "Read float from " + address);
    return value;
}

void Client::writeFloat(const std::string& address, float value) {
    m_impl->checkConnected();
    int result = plc_client_write_typed(m_impl->client, address.c_str(), DATA_TYPE_FLOAT, &value);
    m_impl->checkResult(result, "Write float to " + address);
}

uint32_t Client::readUInt32(const std::string& address) {
    return read(address);
}

void Client::writeUInt32(const std::string& address, uint32_t value) {
    write(address, value);
}

uint16_t Client::readUInt16(const std::string& address) {
    return static_cast<uint16_t>(read(address));
}

void Client::writeUInt16(const std::string& address, uint16_t value) {
    write(address, value);
}

bool Client::readBit(const std::string& address) {
    m_impl->checkConnected();
    uint8_t value;
    int result = plc_client_read_typed(m_impl->client, address.c_str(), DATA_TYPE_BIT, &value);
    m_impl->checkResult(result, "Read bit from " + address);
    return value != 0;
}

void Client::writeBit(const std::string& address, bool value) {
    m_impl->checkConnected();
    uint8_t val = value ? 1 : 0;
    int result = plc_client_write_typed(m_impl->client, address.c_str(), DATA_TYPE_BIT, &val);
    m_impl->checkResult(result, "Write bit to " + address);
}

// ==================== Type-Safe Implementation ====================

Client::ParsedAddress Client::parseAddress(const std::string& addr) {
    ParsedAddress result;
    result.is32Bit = false;
    
    if (addr.empty()) {
        throw PlcException("Empty address string");
    }
    
    // ===== 3-character prefixes (highest priority) =====
    if (addr.size() >= 3) {
        std::string prefix3 = addr.substr(0, 3);
        
        // DWX, DWY, DWM, DWS, DWT, DWC
        if (prefix3 == "DWX") { result.type = ExtendedDeviceType::DWX; result.is32Bit = true; }
        else if (prefix3 == "DWY") { result.type = ExtendedDeviceType::DWY; result.is32Bit = true; }
        else if (prefix3 == "DWM") { result.type = ExtendedDeviceType::DWM; result.is32Bit = true; }
        else if (prefix3 == "DWS") { result.type = ExtendedDeviceType::DWS; result.is32Bit = true; }
        else if (prefix3 == "DWT") { result.type = ExtendedDeviceType::DWT; result.is32Bit = true; }
        else if (prefix3 == "DWC") { result.type = ExtendedDeviceType::DWC; result.is32Bit = true; }
        else if (prefix3 == "DRT") { result.type = ExtendedDeviceType::DRT; result.is32Bit = true; }
        else if (prefix3 == "DRC") { result.type = ExtendedDeviceType::DRC; result.is32Bit = true; }
        else {
            goto two_char_prefix;
        }
        
        result.address = static_cast<uint16_t>(std::stoi(addr.substr(3)));
        return result;
    }
    
two_char_prefix:
    // ===== 2-character prefixes =====
    if (addr.size() >= 2) {
        std::string prefix2 = addr.substr(0, 2);
        
        // 32-bit registers
        if (prefix2 == "DD") { result.type = ExtendedDeviceType::DD; result.is32Bit = true; }
        else if (prefix2 == "DR") { result.type = ExtendedDeviceType::DR; result.is32Bit = true; }
        else if (prefix2 == "DF") { result.type = ExtendedDeviceType::DF; result.is32Bit = true; }
        // 16-bit word devices - FIXED: added RT and RC
        else if (prefix2 == "WS") { result.type = ExtendedDeviceType::WS; }
        else if (prefix2 == "WT") { result.type = ExtendedDeviceType::WT; }
        else if (prefix2 == "WC") { result.type = ExtendedDeviceType::WC; }
        else if (prefix2 == "RT") { result.type = ExtendedDeviceType::RT; }  // ADDED
        else if (prefix2 == "RC") { result.type = ExtendedDeviceType::RC; }  // ADDED
        else if (prefix2 == "WX") { result.type = ExtendedDeviceType::WX; }
        else if (prefix2 == "WY") { result.type = ExtendedDeviceType::WY; }
        else if (prefix2 == "WM") { result.type = ExtendedDeviceType::WM; }
        else {
            goto one_char_prefix;
        }
        
        result.address = static_cast<uint16_t>(std::stoi(addr.substr(2)));
        return result;
    }
    
one_char_prefix:
    // ===== 1-character prefixes =====
    char first = addr[0];
    switch (first) {
        // 16-bit registers
        case 'D': result.type = ExtendedDeviceType::D; break;
        case 'R': result.type = ExtendedDeviceType::R; break;
        case 'F': result.type = ExtendedDeviceType::F; break;
        // Bit devices
        case 'X': result.type = ExtendedDeviceType::X; break;
        case 'Y': result.type = ExtendedDeviceType::Y; break;
        case 'M': result.type = ExtendedDeviceType::M; break;
        case 'S': result.type = ExtendedDeviceType::S; break;
        case 'T': result.type = ExtendedDeviceType::T; break;
        case 'C': result.type = ExtendedDeviceType::C; break;
        default:
            throw PlcException("Unknown address format: " + addr);
    }
    
    result.address = static_cast<uint16_t>(std::stoi(addr.substr(1)));
    return result;
}

// ==================== Typed Read/Write by Device Type ====================

bool Client::readBit(ExtendedDeviceType type, uint16_t address) {
    return readDiscrete(static_cast<uint8_t>(type), address);
}

uint16_t Client::readUInt16(ExtendedDeviceType type, uint16_t address) {
    m_impl->checkConnected();
    uint16_t value;
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_read_register_ex(m_impl->client, deviceTypeVal, address, &value);
    m_impl->checkResult(result, "Read UInt16");
    return value;
}

int16_t Client::readInt16(ExtendedDeviceType type, uint16_t address) {
    return static_cast<int16_t>(readUInt16(type, address));
}

uint32_t Client::readUInt32(ExtendedDeviceType type, uint16_t address) {
    m_impl->checkConnected();
    uint32_t value;
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_read_register_32(m_impl->client, deviceTypeVal, address, &value);
    m_impl->checkResult(result, "Read UInt32");
    return value;
}

int32_t Client::readInt32(ExtendedDeviceType type, uint16_t address) {
    return static_cast<int32_t>(readUInt32(type, address));
}

float Client::readFloat(ExtendedDeviceType type, uint16_t address) {
    uint32_t intValue = readUInt32(type, address);
    float result;
    memcpy(&result, &intValue, sizeof(float));
    return result;
}

void Client::writeBit(ExtendedDeviceType type, uint16_t address, bool value) {
    writeDiscrete(static_cast<uint8_t>(type), address, value);
}

void Client::writeUInt16(ExtendedDeviceType type, uint16_t address, uint16_t value) {
    m_impl->checkConnected();
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_write_register_ex(m_impl->client, deviceTypeVal, address, value);
    m_impl->checkResult(result, "Write UInt16");
}

void Client::writeInt16(ExtendedDeviceType type, uint16_t address, int16_t value) {
    writeUInt16(type, address, static_cast<uint16_t>(value));
}

void Client::writeUInt32(ExtendedDeviceType type, uint16_t address, uint32_t value) {
    m_impl->checkConnected();
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_write_register_32(m_impl->client, deviceTypeVal, address, value);
    m_impl->checkResult(result, "Write UInt32");
}

void Client::writeInt32(ExtendedDeviceType type, uint16_t address, int32_t value) {
    writeUInt32(type, address, static_cast<uint32_t>(value));
}

void Client::writeFloat(ExtendedDeviceType type, uint16_t address, float value) {
    uint32_t intValue;
    memcpy(&intValue, &value, sizeof(float));
    writeUInt32(type, address, intValue);
}

PlcValue Client::readTyped(const std::string& address) {
    auto parsed = parseAddress(address);
    
    if (isBitDevice(parsed.type)) {
        return PlcValue(readBit(parsed.type, parsed.address));
    }
    
    if (parsed.is32Bit || is32BitDevice(parsed.type)) {
        return PlcValue(readFloat(parsed.type, parsed.address));
    }
    
    return PlcValue(readUInt16(parsed.type, parsed.address));
}

void Client::writeTyped(const std::string& address, const PlcValue& value) {
    auto parsed = parseAddress(address);
    
    if (value.isBit()) {
        writeBit(parsed.type, parsed.address, value.asBit());
    } else if (value.isWord()) {
        writeUInt16(parsed.type, parsed.address, value.asWord());
    } else if (value.isInt()) {
        writeInt16(parsed.type, parsed.address, value.asInt());
    } else if (value.isDWord()) {
        writeUInt32(parsed.type, parsed.address, value.asDWord());
    } else if (value.isDInt()) {
        writeInt32(parsed.type, parsed.address, value.asDInt());
    } else if (value.isFloat()) {
        writeFloat(parsed.type, parsed.address, value.asFloat());
    }
}

} // namespace MPlc