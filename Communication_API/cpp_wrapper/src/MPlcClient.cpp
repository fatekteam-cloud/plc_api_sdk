#include "MPlcClient.hpp"
#include "plc_client.h"
#include <cstring>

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

// ==================== Client Implementation ====================
struct Client::Impl {
    PlcClient* client = nullptr;
    ConnectionParams params;
    
    // Subscription management
    struct Subscription {
        SubscriptionHandle handle;
        std::string name;
        DataChangeCallback callback;
        int intervalMs;
        uint32_t lastValue;
        bool isRegister;  // true=register, false=discrete
        uint8_t deviceType;
        uint16_t address;
        std::atomic<bool> active;
        std::unique_ptr<std::thread> thread;
    };
    
    std::unordered_map<SubscriptionHandle, std::unique_ptr<Subscription>> subscriptions;
    std::atomic<SubscriptionHandle> nextHandle{1};
    std::mutex subscriptionsMutex;
    std::atomic<bool> stopAll{false};
    
    // Callbacks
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
                result = plc_client_read_register(client, sub->address, &val);
                currentValue = val;
            } else {
                uint8_t val;
                result = plc_client_read_discrete_single(client, sub->deviceType, sub->address, &val);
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

// ==================== Connection ====================

void Client::connect(const ConnectionParams& params) {
    ::ConnectionParams cParams;
    cParams.ipAddress = const_cast<char*>(params.ipAddress.c_str());
    cParams.port = params.port;
    cParams.timeoutMs = params.timeoutMs;
    cParams.retryCount = params.retryCount;
    cParams.stationId = params.stationId;
    
    int result = plc_client_connect(m_impl->client, &cParams);
    if (result != 0) {
        std::string error = plc_client_get_last_error_string(m_impl->client);
        if (m_impl->errorCallback) {
            m_impl->errorCallback(result, error);
        }
        throw PlcException("Connection failed: " + error);
    }
    m_impl->params = params;
    
    if (m_impl->connectionCallback) {
        m_impl->connectionCallback(true, "Connected to " + params.ipAddress);
    }
}

void Client::disconnect() {
    plc_client_disconnect(m_impl->client);
}

bool Client::isConnected() const noexcept {
    return plc_client_is_connected(m_impl->client) != 0;
}

// ==================== Register Operations ====================

uint16_t Client::readRegister(uint16_t address) {
    m_impl->checkConnected();
    uint16_t value;
    int result = plc_client_read_register(m_impl->client, address, &value);
    m_impl->checkResult(result, "Read register");
    return value;
}

void Client::writeRegister(uint16_t address, uint16_t value) {
    m_impl->checkConnected();
    int result = plc_client_write_register(m_impl->client, address, value);
    m_impl->checkResult(result, "Write register");
}

std::vector<uint16_t> Client::readRegisters(uint16_t startAddress, uint16_t count) {
    m_impl->checkConnected();
    std::vector<uint16_t> values(count);
    int result = plc_client_read_registers(m_impl->client, startAddress, count, values.data());
    m_impl->checkResult(result, "Read registers");
    return values;
}

void Client::writeRegisters(uint16_t startAddress, const std::vector<uint16_t>& values) {
    m_impl->checkConnected();
    int result = plc_client_write_registers(m_impl->client, startAddress, 
                                             static_cast<uint16_t>(values.size()), 
                                             values.data());
    m_impl->checkResult(result, "Write registers");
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
    m_impl->checkConnected();
    
    auto sub = std::make_unique<Impl::Subscription>();
    SubscriptionHandle handle = m_impl->nextHandle++;
    
    sub->handle = handle;
    sub->name = "D" + std::to_string(address);
    sub->callback = callback;
    sub->intervalMs = intervalMs;
    sub->lastValue = 0;
    sub->isRegister = true;
    sub->deviceType = 0;
    sub->address = address;
    sub->active = true;
    
    // Read initial value
    uint16_t initialValue;
    if (plc_client_read_register(m_impl->client, address, &initialValue) == 0) {
        sub->lastValue = initialValue;
    }
    
    // Start polling thread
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
    
    // Device type to string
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
    sub->deviceType = deviceType;
    sub->address = address;
    sub->active = true;
    
    // Read initial value
    uint8_t initialValue;
    if (plc_client_read_discrete_single(m_impl->client, deviceType, address, &initialValue) == 0) {
        sub->lastValue = initialValue;
    }
    
    // Start polling thread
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

// ==================== Type-Safe Implementation ====================

Client::ParsedAddress Client::parseAddress(const std::string& addr) {
    ParsedAddress result;
    result.is32Bit = false;
    
    // Parse DD100, DR200, DF300 (32-bit)
    if (addr.size() >= 3 && addr[0] == 'D' && (addr[1] == 'D' || addr[1] == 'R' || addr[1] == 'F')) {
        if (addr[1] == 'D') result.type = ExtendedDeviceType::DD;
        else if (addr[1] == 'R') result.type = ExtendedDeviceType::DR;
        else result.type = ExtendedDeviceType::DF;
        result.address = static_cast<uint16_t>(std::stoi(addr.substr(2)));
        result.is32Bit = true;
        return result;
    }
    // Parse WX100, WY200, WM300 (16-bit word)
    if (addr.size() >= 3 && addr[0] == 'W') {
        if (addr[1] == 'X') result.type = ExtendedDeviceType::WX;
        else if (addr[1] == 'Y') result.type = ExtendedDeviceType::WY;
        else result.type = ExtendedDeviceType::WM;
        result.address = static_cast<uint16_t>(std::stoi(addr.substr(2)));
        return result;
    }
    // Parse D100, R200, F300 (16-bit register)
    if (addr[0] == 'D') result.type = ExtendedDeviceType::D;
    else if (addr[0] == 'R') result.type = ExtendedDeviceType::R;
    else if (addr[0] == 'F') result.type = ExtendedDeviceType::F;
    // Parse X0, Y10, M100 (bit)
    else if (addr[0] == 'X') result.type = ExtendedDeviceType::X;
    else if (addr[0] == 'Y') result.type = ExtendedDeviceType::Y;
    else if (addr[0] == 'M') result.type = ExtendedDeviceType::M;
    else if (addr[0] == 'S') result.type = ExtendedDeviceType::S;
    else if (addr[0] == 'T') result.type = ExtendedDeviceType::T;
    else if (addr[0] == 'C') result.type = ExtendedDeviceType::C;
    else {
        throw PlcException("Unknown address format: " + addr);
    }
    result.address = static_cast<uint16_t>(std::stoi(addr.substr(1)));
    return result;
}

PlcValue Client::readTyped(const std::string& address) {
    auto parsed = parseAddress(address);
    
    // Check if it's a bit device
    uint32_t typeVal = static_cast<uint32_t>(parsed.type);
    if (typeVal == 0x58 || typeVal == 0x59 || typeVal == 0x4D ||
        typeVal == 0x53 || typeVal == 0x54 || typeVal == 0x43) {
        return PlcValue(readBit(parsed.type, parsed.address));
    }
    
    // Check if it's a 32-bit device
    if (parsed.is32Bit || typeVal == 0x4444 || typeVal == 0x4452 || typeVal == 0x4446) {
        return PlcValue(readFloat(parsed.type, parsed.address));
    }
    
    // Default to 16-bit unsigned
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

bool Client::readBit(ExtendedDeviceType type, uint16_t address) {
    return readDiscrete(static_cast<uint8_t>(type), address);
}

uint16_t Client::readUInt16(ExtendedDeviceType type, uint16_t address) {
    return readRegister(address);
}

int16_t Client::readInt16(ExtendedDeviceType type, uint16_t address) {
    return static_cast<int16_t>(readUInt16(type, address));
}

uint32_t Client::readUInt32(ExtendedDeviceType type, uint16_t address) {
    uint16_t high = readUInt16(type, address);
    uint16_t low = readUInt16(type, address + 1);
    return (static_cast<uint32_t>(high) << 16) | low;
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
    writeRegister(address, value);
}

void Client::writeInt16(ExtendedDeviceType type, uint16_t address, int16_t value) {
    writeUInt16(type, address, static_cast<uint16_t>(value));
}

void Client::writeUInt32(ExtendedDeviceType type, uint16_t address, uint32_t value) {
    uint16_t high = static_cast<uint16_t>((value >> 16) & 0xFFFF);
    uint16_t low = static_cast<uint16_t>(value & 0xFFFF);
    writeUInt16(type, address, high);
    writeUInt16(type, address + 1, low);
}

void Client::writeInt32(ExtendedDeviceType type, uint16_t address, int32_t value) {
    writeUInt32(type, address, static_cast<uint32_t>(value));
}

void Client::writeFloat(ExtendedDeviceType type, uint16_t address, float value) {
    uint32_t intValue;
    memcpy(&intValue, &value, sizeof(float));
    writeUInt32(type, address, intValue);
}


} // namespace MPlc