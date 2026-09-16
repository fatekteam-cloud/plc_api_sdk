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

// ==================== Protocol Type (NEW) ====================
// Selects which FATEK protocol to use for communication.
//   BINARY = M Series (default) - Binary protocol with CRC16
//   ASCII  = FBs Series         - ASCII protocol with LRC
//
// Default is BINARY to preserve backward compatibility.
//
enum class ProtocolType {
    BINARY = 0,
    ASCII  = 1
};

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

// ==================== Connection Type ====================

enum class ConnectionType : int {
    ETHERNET = 0,
    SERIAL = 1,
    USB = 2
};

// ==================== Serial Parameters ====================

struct SerialParams {
    std::string portName = "COM1";
    int baudRate = 9600;
    int dataBits = 8;
    int stopBits = 1;
    char parity = 'N';
};

// ==================== Extended Connection Parameters ====================

// NOTE: 'protocol' field is NEW. Users must initialize the struct
//       (e.g., ExtendedConnectionParams params{}; or = {0};) before
//       setting the protocol field to avoid undefined behavior.
//
// Alternatively, call Client::setProtocol() BEFORE connect() and the
// params.protocol field will be ignored.
struct ExtendedConnectionParams {
    ConnectionType type = ConnectionType::ETHERNET;
    int timeoutMs = 3000;
    int retryCount = 3;
    uint8_t stationId = 1;
    
    // Ethernet parameters
    std::string ipAddress = "192.168.2.4";
    int port = 501;
    
    // Serial/USB parameters
    SerialParams serial;

    // Protocol selection (NEW). Default = BINARY.
    ProtocolType protocol = ProtocolType::BINARY;
};

// ==================== Extended Device Types (UperLogic Compatible) ====================

enum class ExtendedDeviceType : uint32_t {
    // Bit devices
    X = 0x58, Y = 0x59, M = 0x4D, S = 0x53, T = 0x54, C = 0x43,
    
    // 16-bit registers
    D = 0x44, R = 0x52, F = 0x46,
    WX = 0x5758, WY = 0x5759, WM = 0x574D,
    WS = 0x5753, WT = 0x5754, WC = 0x5743,
    RT = 0x5254, RC = 0x5243,
    
    // 32-bit registers
    DD = 0x4444, DR = 0x4452, DF = 0x4446,
    DWX = 0x445758, DWY = 0x445759, DWM = 0x44574D,
    DWS = 0x445753, DWT = 0x445754, DWC = 0x445743,
    DRT = 0x445254, DRC = 0x445243
};

// Helper functions for ExtendedDeviceType
inline bool is32BitDevice(ExtendedDeviceType type) {
    uint32_t val = static_cast<uint32_t>(type);
    return (val == 0x4444 || val == 0x4452 || val == 0x4446 ||
            val == 0x445758 || val == 0x445759 || val == 0x44574D ||
            val == 0x445753 || val == 0x445754 || val == 0x445743 ||
            val == 0x445254 || val == 0x445243);
}

inline bool isBitDevice(ExtendedDeviceType type) {
    uint32_t val = static_cast<uint32_t>(type);
    return (val == 0x58 || val == 0x59 || val == 0x4D || 
            val == 0x53 || val == 0x54 || val == 0x43);
}

inline std::string deviceTypeToString(ExtendedDeviceType type) {
    switch (type) {
        case ExtendedDeviceType::X: return "X";
        case ExtendedDeviceType::Y: return "Y";
        case ExtendedDeviceType::M: return "M";
        case ExtendedDeviceType::S: return "S";
        case ExtendedDeviceType::T: return "T";
        case ExtendedDeviceType::C: return "C";
        case ExtendedDeviceType::D: return "D";
        case ExtendedDeviceType::R: return "R";
        case ExtendedDeviceType::F: return "F";
        case ExtendedDeviceType::WX: return "WX";
        case ExtendedDeviceType::WY: return "WY";
        case ExtendedDeviceType::WM: return "WM";
        case ExtendedDeviceType::WS: return "WS";
        case ExtendedDeviceType::WT: return "WT";
        case ExtendedDeviceType::WC: return "WC";
        case ExtendedDeviceType::RT: return "RT";
        case ExtendedDeviceType::RC: return "RC";
        case ExtendedDeviceType::DD: return "DD";
        case ExtendedDeviceType::DR: return "DR";
        case ExtendedDeviceType::DF: return "DF";
        case ExtendedDeviceType::DWX: return "DWX";
        case ExtendedDeviceType::DWY: return "DWY";
        case ExtendedDeviceType::DWM: return "DWM";
        case ExtendedDeviceType::DWS: return "DWS";
        case ExtendedDeviceType::DWT: return "DWT";
        case ExtendedDeviceType::DWC: return "DWC";
        case ExtendedDeviceType::DRT: return "DRT";
        case ExtendedDeviceType::DRC: return "DRC";
        default: return "UNKNOWN";
    }
}

// ==================== Data Types (UperLogic Compatible) ====================

enum class DataType : uint8_t {
    BIT = 0,        // BOOL - 1 bit
    BYTE = 1,       // 8-bit unsigned
    WORD = 2,       // UINT16 - 16-bit unsigned
    INT = 3,        // INT16 - 16-bit signed
    DWORD = 4,      // UINT32 - 32-bit unsigned
    DINT = 5,       // INT32 - 32-bit signed
    FLOAT = 6       // FLOAT - 32-bit float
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
// NOTE: 'protocol' field is NEW. Users must initialize the struct
//       (ConnectionParams params{};) before setting the protocol field.
//       Alternatively, call Client::setProtocol() BEFORE connect().
struct ConnectionParams {
    std::string ipAddress = "192.168.1.100";
    int port = 500;
    int timeoutMs = 3000;
    int retryCount = 3;
    uint8_t stationId = 1;

    // Protocol selection (NEW). Default = BINARY.
    ProtocolType protocol = ProtocolType::BINARY;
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

// ==================== Type-Safe Value Union ====================

struct PlcValue {
    enum class Type { BIT, WORD, INT, DWORD, DINT, FLOAT } type;
    union {
        bool bitVal;
        uint16_t wordVal;
        int16_t intVal;
        uint32_t dwordVal;
        int32_t dintVal;
        float floatVal;
    } value;
    
    // Constructors
    PlcValue() : type(Type::BIT) { value.bitVal = false; }
    PlcValue(bool v) : type(Type::BIT) { value.bitVal = v; }
    PlcValue(uint16_t v) : type(Type::WORD) { value.wordVal = v; }
    PlcValue(int16_t v) : type(Type::INT) { value.intVal = v; }
    PlcValue(uint32_t v) : type(Type::DWORD) { value.dwordVal = v; }
    PlcValue(int32_t v) : type(Type::DINT) { value.dintVal = v; }
    PlcValue(float v) : type(Type::FLOAT) { value.floatVal = v; }
    
    // Getters
    bool asBit() const { return value.bitVal; }
    uint16_t asWord() const { return value.wordVal; }
    int16_t asInt() const { return value.intVal; }
    uint32_t asDWord() const { return value.dwordVal; }
    int32_t asDInt() const { return value.dintVal; }
    float asFloat() const { return value.floatVal; }
    
    // Type checking
    bool isBit() const { return type == Type::BIT; }
    bool isWord() const { return type == Type::WORD; }
    bool isInt() const { return type == Type::INT; }
    bool isDWord() const { return type == Type::DWORD; }
    bool isDInt() const { return type == Type::DINT; }
    bool isFloat() const { return type == Type::FLOAT; }
};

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
    void connectEx(const ExtendedConnectionParams& params);
    void disconnect();
    bool isConnected() const noexcept;

    // ==================== Protocol Selection (NEW) ====================
    //
    // setProtocol: Selects the FATEK protocol (BINARY or ASCII).
    //              Thread-safe. Recommended to call BEFORE connect().
    //              Changing protocol while connected is discouraged.
    //
    // getProtocol: Returns the current protocol.
    //
    // protocolName: Human-readable protocol name.
    //
    void setProtocol(ProtocolType protocol);
    ProtocolType getProtocol() const noexcept;
    std::string protocolName() const;
    
    // ==================== Word Device Operations (16-bit) ====================
    uint16_t readWordDevice(ExtendedDeviceType type, uint16_t address);
    void writeWordDevice(ExtendedDeviceType type, uint16_t address, uint16_t value);
    
    // ==================== Batch 32-bit operations ====================
    std::vector<uint32_t> readRegisters32(ExtendedDeviceType type, uint16_t startAddress, uint16_t count);
    void writeRegisters32(ExtendedDeviceType type, uint16_t startAddress, const std::vector<uint32_t>& values);

    // ==================== Batch Operations for any device type ====================
    void readRegistersEx(uint32_t deviceType, uint16_t startAddress, uint16_t count, std::vector<uint16_t>& values);
    void writeRegistersEx(uint32_t deviceType, uint16_t startAddress, uint16_t count, const uint16_t* values);
    void readRegisters32(uint32_t deviceType, uint16_t startAddress, uint16_t count, std::vector<uint32_t>& values);
    void writeRegisters32(uint32_t deviceType, uint16_t startAddress, uint16_t count, const uint32_t* values);
    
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
    SubscriptionHandle subscribeRegisterEx(uint32_t deviceType, uint16_t address, DataChangeCallback callback, int intervalMs = 1000);
    SubscriptionHandle subscribeDiscrete(uint8_t deviceType, uint16_t address, DataChangeCallback callback, int intervalMs = 1000);
    void unsubscribe(SubscriptionHandle handle);
    void unsubscribeAll();
    
    void setConnectionCallback(ConnectionStatusCallback callback);
    void setErrorCallback(ErrorCallback callback);

    // ==================== High-level String Address Operations ====================
    uint32_t read(const std::string& address);
    void write(const std::string& address, uint32_t value);
    std::vector<uint32_t> readMultiple(const std::vector<std::string>& addresses);
    void writeMultiple(const std::vector<std::string>& addresses, 
                       const std::vector<uint32_t>& values);
    
    // ==================== Type-Safe Operations (UperLogic Compatible) ====================
    PlcValue readTyped(const std::string& address);
    void writeTyped(const std::string& address, const PlcValue& value);
    
    // Typed read methods by device type and address (ALL device types supported)
    bool readBit(ExtendedDeviceType type, uint16_t address);
    uint16_t readUInt16(ExtendedDeviceType type, uint16_t address);
    int16_t readInt16(ExtendedDeviceType type, uint16_t address);
    uint32_t readUInt32(ExtendedDeviceType type, uint16_t address);
    int32_t readInt32(ExtendedDeviceType type, uint16_t address);
    float readFloat(ExtendedDeviceType type, uint16_t address);
    
    // Typed write methods (ALL device types supported)
    void writeBit(ExtendedDeviceType type, uint16_t address, bool value);
    void writeUInt16(ExtendedDeviceType type, uint16_t address, uint16_t value);
    void writeInt16(ExtendedDeviceType type, uint16_t address, int16_t value);
    void writeUInt32(ExtendedDeviceType type, uint16_t address, uint32_t value);
    void writeInt32(ExtendedDeviceType type, uint16_t address, int32_t value);
    void writeFloat(ExtendedDeviceType type, uint16_t address, float value);
    
    // Convenience methods using string addresses
    float readFloat(const std::string& address);
    void writeFloat(const std::string& address, float value);
    uint32_t readUInt32(const std::string& address);
    void writeUInt32(const std::string& address, uint32_t value);
    uint16_t readUInt16(const std::string& address);
    void writeUInt16(const std::string& address, uint16_t value);
    bool readBit(const std::string& address);
    void writeBit(const std::string& address, bool value);
    
private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
    uint32_t read_nolock(const std::string& address);
    
    // Helper to parse address string (COMPLETE with all device types)
    struct ParsedAddress {
        ExtendedDeviceType type;
        uint16_t address;
        bool is32Bit;
    };
    ParsedAddress parseAddress(const std::string& addr);
};

} // namespace MPlc

#endif // M_PLC_CLIENT_HPP