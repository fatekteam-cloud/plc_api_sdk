#ifndef M_PLC_CLIENT_HPP
#define M_PLC_CLIENT_HPP

#include <memory>
#include <string>
#include <vector>
#include <functional>
#include <stdexcept>
#include <cstdint>
#include <unordered_map>
#include <thread>
#include <atomic>
#include <mutex>

// Forward declare C struct
struct PlcClient;

namespace MPlc {

// ==================== Enumerations ====================

enum class DeviceType : uint8_t {
    X = 0x58,   // Input
    Y = 0x59,   // Output
    M = 0x4D,   // Internal relay
    S = 0x53,   // Step relay
    T = 0x54,   // Timer contact
    C = 0x43    // Counter contact
};

enum class RegisterType : uint8_t {
    D = 0x44,   // Data register (16-bit)
    R = 0x52,   // Register (16-bit)
    F = 0x46    // File register (16-bit)
};

enum class DiscreteAction : uint8_t {
    Disable = 0x01,
    Enable  = 0x02,
    Set     = 0x03,
    Reset   = 0x04
};

// ==================== Exception Class ====================

class PlcException : public std::runtime_error {
public:
    PlcException(const std::string& message, int errorCode = 0)
        : std::runtime_error(message), m_errorCode(errorCode) {}
    
    int errorCode() const noexcept { return m_errorCode; }
    
private:
    int m_errorCode;
};

// ==================== Connection Parameters ====================

struct ConnectionParams {
    std::string ipAddress = "192.168.1.100";
    int port = 500;
    int timeoutMs = 3000;
    int retryCount = 3;
    uint8_t stationId = 1;
};

// ==================== System Status ====================

struct SystemStatus {
    bool isRunning;
    bool batteryLow;
    bool checksumError;
    bool memoryCardPresent;
    bool watchdogTimeout;
    bool idSet;
    bool emergencyStop;
    
    std::string toString() const;
};

// ==================== Callback Types ====================

using DataChangeCallback = std::function<void(const std::string& address, uint32_t value)>;
using ConnectionStatusCallback = std::function<void(bool connected, const std::string& message)>;
using ErrorCallback = std::function<void(int errorCode, const std::string& message)>;
using SubscriptionHandle = uint64_t;

// ==================== Main Client Class ====================

class Client {
public:
    Client();
    ~Client();
    
    // No copying
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
    
    // Move allowed
    Client(Client&& other) noexcept;
    Client& operator=(Client&& other) noexcept;
    
    // ==================== Connection ====================
    void connect(const ConnectionParams& params);
    void disconnect();
    bool isConnected() const noexcept;
    
    // ==================== Register Operations ====================
    uint16_t readRegister(uint16_t address);
    void writeRegister(uint16_t address, uint16_t value);
    std::vector<uint16_t> readRegisters(uint16_t startAddress, uint16_t count);
    void writeRegisters(uint16_t startAddress, const std::vector<uint16_t>& values);
    
    // ==================== Discrete Operations ====================
    bool readDiscrete(uint8_t deviceType, uint16_t address);
    void writeDiscrete(uint8_t deviceType, uint16_t address, bool value);
    
    // ==================== PLC Control ====================
    SystemStatus getSystemStatus();
    void setRunStop(bool run);
    void controlDiscrete(uint8_t deviceType, uint16_t address, uint8_t action);
    std::vector<bool> readEnableStatus(uint8_t deviceType, uint16_t startAddress, uint16_t count);
    
    // ==================== Diagnostics ====================
    std::vector<uint8_t> loopbackTest(const std::vector<uint8_t>& data);
    std::string getLastError() const;
    
    // ==================== Configuration ====================
    void setTimeout(int timeoutMs);
    void setRetryCount(int retryCount);
    
    // ==================== Subscription with Callbacks ====================
    SubscriptionHandle subscribeRegister(uint16_t address, DataChangeCallback callback, int intervalMs = 1000);
    SubscriptionHandle subscribeDiscrete(uint8_t deviceType, uint16_t address, DataChangeCallback callback, int intervalMs = 1000);
    void unsubscribe(SubscriptionHandle handle);
    void unsubscribeAll();
    
    void setConnectionCallback(ConnectionStatusCallback callback);
    void setErrorCallback(ErrorCallback callback);

    // High-level string address operations
    uint32_t read(const std::string& address);
    void write(const std::string& address, uint32_t value);
    std::vector<uint32_t> readMultiple(const std::vector<std::string>& addresses);
    void writeMultiple(const std::vector<std::string>& addresses, 
                       const std::vector<uint32_t>& values);
    
private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace MPlc

#endif // M_PLC_CLIENT_HPP