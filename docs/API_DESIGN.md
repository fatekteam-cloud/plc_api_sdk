# M-PLC Communication API - Design Specification

## 1. Project Objective
Building a professional-grade communication SDK for Fatek M-Series PLCs that can be packaged as a complete solution (DLLs + Headers + Documentation + Examples).

## 2. Core Design Principles
- **Simple API** - Easy to learn and use
- **Thread-safe** - Safe for multi-threaded applications  
- **Cross-platform** - Windows, Linux support
- **Well-documented** - Clear function descriptions with examples
- **Modern C++17** - RAII, smart pointers, lambdas
- **Multi-language Ready** - C API wrapper for Python/C# bindings

## 3. API Interface Definition

### 3.1 Main Interface - IPlcClient
```cpp
    namespace MPlc {

    /**
    * @brief Main PLC communication interface
    * 
    * Implements RAII pattern - resources automatically freed on destruction
    * Thread-safe for all public methods
    * Designed for multi-language binding (C API wrapper available)
    */
    class IPlcClient {
    public:
        virtual ~IPlcClient() = default;
        
        // ==================== Connection Management ====================
        
        /**
        * @brief Connect to PLC
        * @param params Connection parameters
        * @return true if connection successful
        * @throws PlcException on failure
        */
        virtual bool connect(const ConnectionParams& params) = 0;
        
        /**
        * @brief Disconnect from PLC (automatically unsubscribes all)
        */
        virtual void disconnect() = 0;
        
        /**
        * @brief Check connection status
        * @return true if connected and communication active
        */
        virtual bool isConnected() const = 0;
        
        // ==================== Basic Data Operations ====================
        
        /**
        * @brief Read single value from PLC
        * @param address PLC address (e.g., "D100", "M0", "X10", "DD100")
        * @param type Expected data type (auto-detected if not specified)
        * @return Value as QVariant
        */
        virtual QVariant read(const QString& address, 
                            DataType type = DataType::Auto) = 0;
        
        /**
        * @brief Write single value to PLC
        * @param address PLC address
        * @param value Value to write
        * @param type Data type (auto-detected if not specified)
        * @return true if write successful
        */
        virtual bool write(const QString& address, 
                        const QVariant& value,
                        DataType type = DataType::Auto) = 0;
        
        // ==================== Batch Operations ====================
        
        /**
        * @brief Read multiple contiguous values efficiently
        * @param startAddress Starting PLC address
        * @param count Number of values to read
        * @param type Data type for all values
        * @return List of values
        */
        virtual QList<QVariant> readContiguous(const QString& startAddress, 
                                                int count,
                                                DataType type = DataType::Auto) = 0;
        
        /**
        * @brief Write multiple contiguous values efficiently
        * @param startAddress Starting PLC address
        * @param values List of values to write
        * @param type Data type for all values
        * @return true if all writes successful
        */
        virtual bool writeContiguous(const QString& startAddress,
                                    const QList<QVariant>& values,
                                    DataType type = DataType::Auto) = 0;
        
        /**
        * @brief Read multiple non-contiguous addresses (Random Read - CMD 48H)
        * @param items List of address/type pairs
        * @return List of values in same order
        */
        virtual QList<QVariant> readRandom(const QList<ReadItem>& items) = 0;
        
        /**
        * @brief Write multiple non-contiguous addresses (Random Write - CMD 49H)
        * @param items List of address/value/type tuples
        * @return true if all writes successful
        */
        virtual bool writeRandom(const QList<WriteItem>& items) = 0;
        
        // ==================== Fatek-Specific Commands ====================
        
        /**
        * @brief Get PLC system status (CMD 40H)
        * @return SystemStatus structure with detailed PLC state
        */
        virtual SystemStatus getSystemStatus() = 0;
        
        /**
        * @brief Control PLC RUN/STOP (CMD 41H)
        * @param run true for RUN, false for STOP
        * @return true if successful
        */
        virtual bool setRunStop(bool run) = 0;
        
        /**
        * @brief Single discrete control (CMD 42H - SET/RESET/ENABLE/DISABLE)
        * @param address PLC address (X, Y, M, etc.)
        * @param action Control action
        * @return true if successful
        */
        virtual bool controlDiscrete(const QString& address, DiscreteAction action) = 0;
        
        /**
        * @brief Read enable/disable status of continuous discrete (CMD 43H)
        * @param startAddress Starting address
        * @param count Number of points to read (max 256)
        * @return List of enable/disable statuses (true=ENABLE, false=DISABLE)
        */
        virtual QList<bool> readEnableStatus(const QString& startAddress, int count) = 0;
        
        /**
        * @brief Write set/reset status to continuous discrete (CMD 45H)
        * @param startAddress Starting address
        * @param statuses List of statuses to write (true=SET, false=RESET)
        * @return true if successful
        */
        virtual bool writeSetStatus(const QString& startAddress, const QList<bool>& statuses) = 0;
        
        /**
        * @brief Loopback test for communication verification (CMD 4EH)
        * @param testData Data to send (max 256 bytes)
        * @return Received data (should match testData)
        */
        virtual QByteArray loopbackTest(const QByteArray& testData) = 0;
        
        // ==================== Subscription (Real-time Monitoring) ====================
        
        /**
        * @brief Subscribe to address changes
        * @param address PLC address to monitor
        * @param callback Function called on value change
        * @param intervalMs Polling interval (default 1000ms)
        * @return Handle for unsubscribe operation
        */
        virtual SubscriptionHandle subscribe(const QString& address,
                                            DataChangeCallback callback,
                                            int intervalMs = 1000) = 0;
        
        /**
        * @brief Subscribe to multiple addresses
        * @param addresses List of PLC addresses
        * @param callback Function called when any changes
        * @param intervalMs Polling interval
        * @return Handle for unsubscribe
        */
        virtual SubscriptionHandle subscribeMultiple(const QStringList& addresses,
                                                    MultiDataChangeCallback callback,
                                                    int intervalMs = 1000) = 0;
        
        /**
        * @brief Unsubscribe from address monitoring
        * @param handle Handle returned from subscribe()
        */
        virtual void unsubscribe(SubscriptionHandle handle) = 0;
        
        /**
        * @brief Unsubscribe from all monitored addresses
        */
        virtual void unsubscribeAll() = 0;
        
        // ==================== Configuration ====================
        
        /**
        * @brief Set operation timeout
        * @param ms Timeout in milliseconds (default 3000)
        */
        virtual void setTimeout(int ms) = 0;
        
        /**
        * @brief Get current timeout setting
        */
        virtual int getTimeout() const = 0;
        
        /**
        * @brief Set retry count for failed operations
        * @param count Number of retries (default 3)
        */
        virtual void setRetryCount(int count) = 0;
        
        /**
        * @brief Get current retry count
        */
        virtual int getRetryCount() const = 0;
        
        /**
        * @brief Enable/disable auto-reconnection
        * @param enable true to auto-reconnect on connection loss
        * @param intervalMs Reconnection attempt interval
        */
        virtual void setAutoReconnect(bool enable, int intervalMs = 5000) = 0;
        
        // ==================== Diagnostics & Statistics ====================
        
        /**
        * @brief Get last error information
        */
        virtual ErrorInfo getLastError() const = 0;
        
        /**
        * @brief Get communication statistics
        */
        virtual Statistics getStatistics() const = 0;
        
        /**
        * @brief Get client information string
        */
        virtual QString getInfo() const = 0;
        
        /**
        * @brief Reset communication statistics
        */
        virtual void resetStatistics() = 0;
        
        // ==================== Callbacks ====================
        
        /**
        * @brief Set connection status callback
        * @param callback Called when connection state changes
        */
        virtual void setConnectionCallback(ConnectionCallback callback) = 0;
        
        /**
        * @brief Set error callback
        * @param callback Called when errors occur
        */
        virtual void setErrorCallback(ErrorCallback callback) = 0;
    };

    } // namespace MPlc
```
---
#### 2. **Data Structures** 
```cpp
    namespace MPlc {

    // ==================== Supported Protocols ====================
    enum class ProtocolType {
        Auto,           // Auto-detect (default)
        ModbusTCP,      // Modbus TCP/IP (port 502)
        ModbusRTU,      // Modbus RTU (serial)
        FatekBinary,    // Native Fatek binary protocol (port 500)
        FatekModbus     // Fatek Modbus mode
    };

    // ==================== Supported Data Types ====================
    enum class DataType {
        Auto,           // Auto-detect from value/address
        Bit,            // Single bit (0/1) - X, Y, M, S, T, C
        Byte,           // 8-bit unsigned
        Word,           // 16-bit unsigned - D, R, WX, WY, WM, WS, WT, WC
        Int,            // 16-bit signed
        DWord,          // 32-bit unsigned - DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC
        DInt,           // 32-bit signed
        Float,          // 32-bit floating point
        String,         // ASCII string
        BCD             // Binary coded decimal
    };

    // ==================== Connection Parameters ====================
    struct ConnectionParams {
        ProtocolType protocol = ProtocolType::FatekBinary;
        QString ipAddress = "192.168.1.100";
        int port = 500;                     // 500 for Fatek, 502 for Modbus
        int timeoutMs = 3000;
        int retryCount = 3;
        int stationId = 1;                  // STN byte for Fatek protocol (1-254)
        QString serialPort;                 // For RTU mode
        int baudRate = 19200;               // For RTU mode
        
        // Protocol-specific custom parameters
        QVariantMap customParams;
    };

    // ==================== System Status (CMD 40H Response) ====================
    struct SystemStatus {
        bool isRunning;           // B0: RUN=1, STOP=0
        bool batteryLow;          // B1: Battery Low
        bool checksumError;       // B2: Ladder checksum error
        bool memoryCardPresent;   // B3: SD card present
        bool watchdogTimeout;     // B4: WDT timeout
        bool idSet;               // B5: ID is set
        bool emergencyStop;       // B6: Emergency stop active
        
        QString toString() const;
    };

    // ==================== Discrete Control Actions (CMD 42H) ====================
    enum class DiscreteAction : uint8_t {
        Disable = 0x01,   // Force OFF
        Enable  = 0x02,   // Force ON
        Set     = 0x03,   // Set (for flip-flop)
        Reset   = 0x04    // Reset (for flip-flop)
    };

    // ==================== Read/Write Items ====================
    struct ReadItem {
        QString address;
        DataType type = DataType::Auto;
    };

    struct WriteItem {
        QString address;
        QVariant value;
        DataType type = DataType::Auto;
    };

    // ==================== Error Handling ====================
    enum class ErrorCode : uint16_t {
        Success = 0,
        
        // Connection errors (100-199)
        ConnectionFailed = 100,
        ConnectionLost = 101,
        ConnectionTimeout = 102,
        ConnectionRefused = 103,
        
        // Protocol errors (200-299)
        InvalidAddress = 200,
        InvalidDataType = 201,
        InvalidValue = 202,
        ProtocolError = 203,
        CRCError = 204,
        FrameError = 205,
        
        // Device errors (300-399) - Maps to Fatek ERR codes
        DeviceNoError = 300,                // 00H
        DeviceIllegalValue = 302,           // 02H
        DeviceIllegalFormat = 304,          // 04H
        DeviceChecksumError = 305,          // 05H
        DeviceIDMismatch = 306,             // 06H
        DeviceSyntaxError = 307,            // 07H
        DeviceFunctionNotSupported = 309,   // 09H
        DeviceIllegalAddress = 310,         // 0AH
        
        // Operation errors (400-499)
        NotConnected = 400,
        AlreadyConnected = 401,
        OperationTimeout = 402,
        OperationCancelled = 403,
        
        // Subscription errors (500-599)
        SubscriptionFailed = 500,
        InvalidHandle = 501,
        SubscriptionLimitReached = 502,
        
        // Internal errors (900-999)
        InternalError = 900,
        NotInitialized = 901,
        ResourceExhausted = 902
    };

    struct ErrorInfo {
        ErrorCode code = ErrorCode::Success;
        QString message;
        QDateTime timestamp;
    };

    class PlcException : public std::exception {
    public:
        PlcException(ErrorCode code, const QString& message);
        ErrorCode code() const noexcept;
        const char* what() const noexcept override;
        QString message() const;
    };

    // ==================== Statistics ====================
    struct Statistics {
        uint64_t totalRequests = 0;
        uint64_t successfulRequests = 0;
        uint64_t failedRequests = 0;
        uint64_t timeoutErrors = 0;
        uint64_t crcErrors = 0;
        uint64_t protocolErrors = 0;
        uint64_t bytesSent = 0;
        uint64_t bytesReceived = 0;
        double averageResponseTimeMs = 0.0;
        QDateTime lastSuccessfulCommunication;
        
        void reset();
        QString toString() const;
    };

    // ==================== Callback Types ====================
    using SubscriptionHandle = uint64_t;
    using DataChangeCallback = std::function<void(const QString& address, const QVariant& value)>;
    using MultiDataChangeCallback = std::function<void(const QMap<QString, QVariant>& values)>;
    using ConnectionCallback = std::function<void(bool connected, const QString& message)>;
    using ErrorCallback = std::function<void(ErrorCode code, const QString& message)>;

    } // namespace MPlc
```
-----

# Comparison with Vendor APIs
## Siemens S7 API
- What they do well: Clear separation of connection and data operations
- What we can improve: Modern C++ features (smart pointers, lambdas)
---
## Rockwell Logix API
- What they do well: Comprehensive error handling
- What we can improve: Simpler subscription model
---
## Mitsubishi MC Protocol
- What they do well: Batch operations for performance
- What we can improve: Type-safe data access
---

# Our Proposed API Features

### 1. Modern C++ Design
    - RAII principles
    - Smart pointers
    - Lambda callbacks
    - Move semantics

### 2. Thread Safety
    - All public methods are thread-safe
    - Independent connection per thread option

### 3.Performance Optimizations
    - Batch operations
    - Connection pooling
    - Async operations support

### 4.Comprehensive Error Reporting
    - Detailed error codes
    - Exception or error code options
    - Logging integration

----
## **Example Usage**
```cpp
    // Simple example
    #include "MPlcApi.h"

    int main() {
        try {
            // Create client
            auto client = PlcClientFactory::create(ProtocolType::ModbusTCP);
            
            // Configure connection
            ConnectionParams params;
            params.ipAddress = "192.168.1.100";
            params.port = 502;
            
            // Connect
            client->connect(params);
            
            // Read a value
            int value = client->read<int>("D100");
            std::cout << "D100 = " << value << std::endl;
            
            // Write a value
            client->write("D200", 12345);
            
            // Subscribe to changes
            auto handle = client->subscribe("M10", [](const QVariant& value) {
                std::cout << "M10 changed to: " << value.toBool() << std::endl;
            });
            
            // Disconnect
            client->disconnect();
            
        } catch (const PlcException& e) {
            std::cerr << "Error: " << e.message() << std::endl;
        }
        
        return 0;
    }
```

