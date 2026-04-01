# API Architecture
```
    ┌──────────────────────────────────────────┐
    │             User Application             │
    └──────────────────┬───────────────────────┘
                       │
    ┌──────────────────▼───────────────────────┐
    │         IPlcClient (Abstract)            │
    │       - connect() / disconnect()         │
    │       - read() / write()                 │
    │       - subscribe() / unsubscribe()      │
    └─────────────────┬────────────────────────┘
                      │
        ┌─────────────┼─────────────┐
        ▼             ▼             ▼
    ┌─────────┐  ┌─────────┐   ┌─────────┐
    │ Modbus  │  │  M-PLC  │   │ Future  │
    │ Client  │  │  Binary │   │Protocols│
    └─────────┘  └─────────┘   └─────────┘ 
```
---
## API Interface Definition
### Main Interface

```cpp
    namespace MPlc {

    /**
    * @brief Main PLC communication interface
    * Implements RAII pattern - resources automatically freed on destruction
    * Thread-safe for all public methods
    */
    class IPlcClient {
    public:
        virtual ~IPlcClient() = default;
        
        // ==================== Connection Management ====================
        
        /**
        * @brief Connect to PLC
        * @param params Connection parameters (IP, port, protocol, etc.)
        * @return true if connection successful
        * @throws PlcException on failure
        */
        virtual bool connect(const ConnectionParams& params) = 0;
        
        /**
        * @brief Disconnect from PLC
        * Automatically unsubscribes all active subscriptions
        */
        virtual void disconnect() = 0;
        
        /**
        * @brief Check connection status
        * @return true if connected and communication active
        */
        virtual bool isConnected() const = 0;
        
        // ==================== Data Operations ====================
        
        /**
        * @brief Read single value from PLC
        * @param address PLC address (e.g., "D100", "M0", "X10")
        * @param type Expected data type (auto-detected if not specified)
        * @return Value as QVariant (auto-converts to appropriate type)
        * 
        * Example:
        *   int value = client->read("D100", DataType::Int).toInt();
        *   float temp = client->read("D200", DataType::Float).toFloat();
        */
        virtual QVariant read(const QString& address, 
                            DataType type = DataType::Auto) = 0;
        
        /**
        * @brief Write single value to PLC
        * @param address PLC address
        * @param value Value to write (supports int, float, bool, QString)
        * @param type Data type (auto-detected if not specified)
        * @return true if write successful
        */
        virtual bool write(const QString& address, 
                        const QVariant& value,
                        DataType type = DataType::Auto) = 0;
        
        // ==================== Batch Operations ====================
        
        /**
        * @brief Read multiple values efficiently
        * @param addresses List of PLC addresses
        * @param types Optional list of data types
        * @return List of values in same order as addresses
        * 
        * Performance: Single network request for contiguous addresses
        */
        virtual QList<QVariant> readMultiple(
            const QStringList& addresses,
            const QList<DataType>& types = {}) = 0;
        
        /**
        * @brief Write multiple values efficiently
        * @param values Map of address -> value
        * @param types Optional map of address -> data type
        * @return true if all writes successful
        */
        virtual bool writeMultiple(
            const QMap<QString, QVariant>& values,
            const QMap<QString, DataType>& types = {}) = 0;
        
        // ==================== Subscription (Real-time Monitoring) ====================
        
        /**
        * @brief Subscribe to address changes
        * @param address PLC address to monitor
        * @param callback Function called on value change
        * @param intervalMs Polling interval (default 1000ms)
        * @return Handle for unsubscribe operation
        * 
        * Example:
        *   auto handle = client->subscribe("M10", [](QString addr, QVariant val) {
        *       qDebug() << addr << "changed to:" << val;
        *   }, 500);
        */
        virtual SubscriptionHandle subscribe(
            const QString& address,
            DataChangeCallback callback,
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
        * @brief Set retry count for failed operations
        * @param count Number of retries (default 3)
        */
        virtual void setRetryCount(int count) = 0;
        
        // ==================== Diagnostics ====================
        
        /**
        * @brief Get last error information
        * @return Error code and description
        */
        virtual ErrorInfo getLastError() const = 0;
        
        /**
        * @brief Get client information string
        * @return Protocol, connection status, statistics
        */
        virtual QString getInfo() const = 0;
        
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

------
### Data Structures

```cpp
    namespace MPlc {
    /**
    * @brief Supported communication protocols
    */
    enum class ProtocolType {
        Auto,           // Auto-detect (default)
        ModbusTCP,      // Modbus TCP/IP (port 502)
        ModbusRTU,      // Modbus RTU (serial)
        FatekBinary,    // Native Fatek binary protocol
        FatekModbus     // Fatek Modbus mode
    };

    /**
    * @brief Supported data types
    */
    enum class DataType {
        Auto,           // Auto-detect from value
        Bit,            // Single bit (0/1)
        Byte,           // 8-bit unsigned
        Word,           // 16-bit unsigned
        Int,            // 16-bit signed
        DWord,          // 32-bit unsigned
        DInt,           // 32-bit signed
        Float,          // 32-bit floating point
        String,         // ASCII string
        BCD             // Binary coded decimal
    };

    /**
    * @brief Connection parameters
    */
    struct ConnectionParams {
        ProtocolType protocol = ProtocolType::FatekBinary;
        QString ipAddress = "192.168.1.100";
        int port = 500;                     // 500 for Fatek, 502 for Modbus
        int timeoutMs = 3000;
        int retryCount = 3;
        int stationId = 1;                  // STN byte for Fatek protocol
        QString serialPort;                 // For RTU mode
        int baudRate = 19200;               // For RTU mode
        
        // Protocol-specific custom parameters
        QVariantMap customParams;
    };

    /**
    * @brief Error information
    */
    struct ErrorInfo {
        ErrorCode code = ErrorCode::Success;
        QString message;
        QDateTime timestamp;
    };

    /**
    * @brief Error codes
    */
    enum class ErrorCode {
        Success = 0,
        
        // Connection errors (100-199)
        ConnectionFailed = 100,
        ConnectionLost = 101,
        ConnectionTimeout = 102,
        
        // Protocol errors (200-299)
        InvalidAddress = 200,
        InvalidDataType = 201,
        InvalidValue = 202,
        ProtocolError = 203,
        CRCError = 204,
        
        // Device errors (300-399)
        DeviceNotResponding = 300,
        DeviceBusy = 301,
        
        // Operation errors (400-499)
        NotConnected = 400,
        AlreadyConnected = 401,
        OperationTimeout = 402,
        
        // Subscription errors (500-599)
        SubscriptionFailed = 500,
        InvalidHandle = 501,
        
        // Internal errors (900-999)
        InternalError = 900,
        NotInitialized = 901
    };

    /**
    * @brief Callback types
    */
    using SubscriptionHandle = uint64_t;
    using DataChangeCallback = std::function<void(const QString& address, 
                                                const QVariant& value)>;
    using ConnectionCallback = std::function<void(bool connected, 
                                                const QString& message)>;
    using ErrorCallback = std::function<void(ErrorCode code, 
                                            const QString& message)>;

    } // namespace MPlc
```
----
### Factory and Exception Classes
```cpp
    namespace MPlc {
    /**
    * @brief Factory for creating PLC clients
    * 
    * Usage:
    *   auto client = PlcClientFactory::create(ProtocolType::FatekBinary);
    *   client->connect(params);
    */
    class PlcClientFactory {
    public:
        /**
        * @brief Create a new PLC client instance
        * @param protocol Protocol type to use
        * @return Unique pointer to client
        */
        static std::unique_ptr<IPlcClient> create(
            ProtocolType protocol = ProtocolType::FatekBinary);
        
        /**
        * @brief Get SDK version
        * @return Version string (e.g., "1.0.0")
        */
        static QString getVersion();
        
        /**
        * @brief Initialize SDK (call once at application start)
        * @return true if initialization successful
        */
        static bool initialize();
        
        /**
        * @brief Cleanup SDK resources (call at application exit)
        */
        static void cleanup();
    };

    /**
    * @brief Exception class for API errors
    */
    class PlcException : public std::exception {
    public:
        PlcException(ErrorCode code, const QString& message);
        
        ErrorCode code() const noexcept { return m_code; }
        const char* what() const noexcept override { return m_message.toStdString().c_str(); }
        QString message() const { return m_message; }
        
    private:
        ErrorCode m_code;
        QString m_message;
    };

    } // namespace MPlc
```
