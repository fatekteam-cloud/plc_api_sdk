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

// ============================================================================
// Protocol Type
//
// The protocol is fixed at build time.
// a compile-time constant — see MPLC_PROTOCOL_NAME below.
// ============================================================================

// Compile-time protocol name. The protocol is fixed at build time; there is
// no runtime selection.
#if defined(FATEK_BUILD_ASCII)
    #define MPLC_PROTOCOL_NAME "ASCII (FBs Series)"
#else
    #define MPLC_PROTOCOL_NAME "Binary (M Series)"
#endif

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
//
// The protocol is fixed at build time, so no protocol field is needed here.
//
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
};

// ==================== Extended Device Types ====================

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

// ==================== Data Types ====================

enum class DataType : uint8_t {
    BIT = 0,
    BYTE = 1,
    WORD = 2,
    INT = 3,
    DWORD = 4,
    DINT = 5,
    FLOAT = 6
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

#if defined(FATEK_BUILD_ASCII)
// ==================== Detailed System Status (ASCII only) ====================
//
// Command "53" reads a 64-byte status block describing the PLC model, the
// firmware version and the memory layout. It is an FBs-series (ASCII) command
// only, so this type and getDetailSystemStatus() exist only in ASCII builds.

struct DetailSystemStatus {
    // STATUS 1 - status bits
    bool isRunning;
    bool batteryLow;
    bool checksumError;
    bool memoryCardPresent;
    bool watchdogTimeout;
    bool idSet;
    bool emergencyStop;

    // STATUS 2 - CPU type code: 0x00 = MA, 0x01 = MC
    uint8_t plcType;
    // STATUS 3 - I/O point code: 0x00 = 10, 0x01 = 14, 0x02 = 20
    uint8_t ioPointCode;
    // STATUS 4 - OS version: 0x40 = V4.0x, 0x41 = V4.1x
    uint8_t osVersion;

    // STATUS 5..28 - 16-bit big-endian values
    uint16_t ladderSize;        // ladder size in words
    uint16_t discreteInput;     // DI count
    uint16_t discreteOutput;    // DO count
    uint16_t registerInput;     // AI count
    uint16_t registerOutput;    // AO count
    uint16_t mRelay;
    uint16_t sRelay;
    uint16_t lRelay;
    uint16_t rRegister;
    uint16_t dRegister;
    uint16_t timer;
    uint16_t counter;

    // STATUS 1..64 exactly as received, for reserved and future fields.
    uint8_t raw[64];

    std::string toString() const;
};
#endif /* FATEK_BUILD_ASCII */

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

    PlcValue() : type(Type::BIT) { value.bitVal = false; }
    PlcValue(bool v) : type(Type::BIT) { value.bitVal = v; }
    PlcValue(uint16_t v) : type(Type::WORD) { value.wordVal = v; }
    PlcValue(int16_t v) : type(Type::INT) { value.intVal = v; }
    PlcValue(uint32_t v) : type(Type::DWORD) { value.dwordVal = v; }
    PlcValue(int32_t v) : type(Type::DINT) { value.dintVal = v; }
    PlcValue(float v) : type(Type::FLOAT) { value.floatVal = v; }

    bool asBit() const { return value.bitVal; }
    uint16_t asWord() const { return value.wordVal; }
    int16_t asInt() const { return value.intVal; }
    uint32_t asDWord() const { return value.dwordVal; }
    int32_t asDInt() const { return value.dintVal; }
    float asFloat() const { return value.floatVal; }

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

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    Client(Client&& other) noexcept;
    Client& operator=(Client&& other) noexcept;

    // ==================== Connection ====================
    void connect(const ConnectionParams& params);
    void connectEx(const ExtendedConnectionParams& params);

    // ==================== Primitive-Only Connect ====================
    void connectSerial(const std::string& portName,
                       int baudRate = 9600,
                       int dataBits = 7,
                       int stopBits = 1,
                       char parity  = 'E',
                       uint8_t stationId = 1,
                       int timeoutMs = 3000);

    void connectEthernet(const std::string& ipAddress,
                         int port = 500,
                         uint8_t stationId = 1,
                         int timeoutMs = 3000);

    void disconnect();
    bool isConnected() const noexcept;

    // ==================== Protocol Identification ====================
    std::string protocolName() const;   /* returns MPLC_PROTOCOL_NAME */

    // ==================== Word Device Operations ====================
    uint16_t readWordDevice(ExtendedDeviceType type, uint16_t address);
    void writeWordDevice(ExtendedDeviceType type, uint16_t address, uint16_t value);

    // ==================== Batch 32-bit operations ====================
    std::vector<uint32_t> readRegisters32(ExtendedDeviceType type, uint16_t startAddress, uint16_t count);
    void writeRegisters32(ExtendedDeviceType type, uint16_t startAddress, const std::vector<uint32_t>& values);

    void readRegistersEx(uint32_t deviceType, uint16_t startAddress, uint16_t count, std::vector<uint16_t>& values);
    void writeRegistersEx(uint32_t deviceType, uint16_t startAddress, uint16_t count, const uint16_t* values);
    void readRegisters32(uint32_t deviceType, uint16_t startAddress, uint16_t count, std::vector<uint32_t>& values);
    void writeRegisters32(uint32_t deviceType, uint16_t startAddress, uint16_t count, const uint32_t* values);

    // ==================== Discrete Operations ====================
    bool readDiscrete(uint8_t deviceType, uint16_t address);
    void writeDiscrete(uint8_t deviceType, uint16_t address, bool value);

    // ==================== PLC Control ====================
    SystemStatus getSystemStatus();
#if defined(FATEK_BUILD_ASCII)
    DetailSystemStatus getDetailSystemStatus();   // command "53", ASCII only
#endif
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

    // ==================== Type-Safe Operations ====================
    PlcValue readTyped(const std::string& address);
    void writeTyped(const std::string& address, const PlcValue& value);

    bool readBit(ExtendedDeviceType type, uint16_t address);
    uint16_t readUInt16(ExtendedDeviceType type, uint16_t address);
    int16_t readInt16(ExtendedDeviceType type, uint16_t address);
    uint32_t readUInt32(ExtendedDeviceType type, uint16_t address);
    int32_t readInt32(ExtendedDeviceType type, uint16_t address);
    float readFloat(ExtendedDeviceType type, uint16_t address);

    void writeBit(ExtendedDeviceType type, uint16_t address, bool value);
    void writeUInt16(ExtendedDeviceType type, uint16_t address, uint16_t value);
    void writeInt16(ExtendedDeviceType type, uint16_t address, int16_t value);
    void writeUInt32(ExtendedDeviceType type, uint16_t address, uint32_t value);
    void writeInt32(ExtendedDeviceType type, uint16_t address, int32_t value);
    void writeFloat(ExtendedDeviceType type, uint16_t address, float value);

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

    struct ParsedAddress {
        ExtendedDeviceType type;
        uint16_t address;
        bool is32Bit;
    };
    ParsedAddress parseAddress(const std::string& addr);
};

} // namespace MPlc

#endif // M_PLC_CLIENT_HPP