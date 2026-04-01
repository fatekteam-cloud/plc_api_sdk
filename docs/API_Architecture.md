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
## 1. Core Component
### 1.1 Transport Layer
```cpp
    class TransportLayer {
    public:
        virtual bool connect(const QString& host, int port) = 0;
        virtual void disconnect() = 0;
        virtual bool isConnected() const = 0;
        virtual bool send(const QByteArray& data, QByteArray& response, int timeoutMs) = 0;
        
    protected:
        QTcpSocket* m_socket;
        QMutex m_mutex;
        int m_timeoutMs;
    };
```
---
### 1.2 Frame Builder (Fatek Protocol)
```cpp
    class FatekFrameBuilder {
    public:
        struct Frame {
            uint8_t header;     // 0x51 (query) or 0x52 (response)
            uint8_t id;         // 0x10 fixed
            uint16_t length;    // Payload length
            QByteArray payload; // STN + CMD + DATA
            uint16_t crc;       // CRC16-Modbus
            uint16_t terminator;// 0x55AA
        };
        
        static QByteArray buildQuery(uint8_t stationId, uint8_t cmd, const QByteArray& data);
        static bool parseResponse(const QByteArray& raw, Frame& frame);
        static uint16_t calculateCRC(const QByteArray& data);
        
    private:
        static constexpr uint8_t QUERY_HEADER = 0x51;
        static constexpr uint8_t RESPONSE_HEADER = 0x52;
        static constexpr uint8_t PROTOCOL_ID = 0x10;
        static constexpr uint16_t TERMINATOR = 0x55AA;
    };
```
---
### 1.3 Address Parser
```cpp
    class AddressParser {
    public:
        struct ParsedAddress {
            QByteArray typeCode;    // Device code (0x44 for D, 0x4D for M, etc.)
            uint16_t address;       // Address number (0-based)
            bool is32Bit;           // True for DD, DR, DF, etc.
            DataType inferredType;  // Auto-detected data type
            int byteCount;          // 1 for bits, 2 for 16-bit, 4 for 32-bit
        };
        
        static ParsedAddress parse(const QString& address);
        static QString formatAddress(const ParsedAddress& parsed);
        
    private:
        static QByteArray getTypeCode(const QString& type);
        static uint16_t getAddressNumber(const QString& address);
        static DataType inferType(const QString& address);
    };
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
        virtual QList<QVariant> readContiguous(const QString& startAddress, int count,DataType type = DataType::Auto) = 0;
        
        /**
        * @brief Write multiple contiguous values efficiently
        * @param startAddress Starting PLC address
        * @param values List of values to write
        * @param type Data type for all values
        * @return true if all writes successful
        */
        virtual bool writeContiguous(const QString& startAddress,const QList<QVariant>& values,DataType type = DataType::Auto) = 0;
        /**
        * @brief Read multiple non-contiguous addresses (Random Read)
        * @param items List of address/type pairs
        * @return List of values in same order
        */
        virtual QList<QVariant> readRandom(const QList<ReadItem>& items) = 0;
        
        /**
        * @brief Write multiple non-contiguous addresses (Random Write)
        * @param items List of address/value/type tuples
        * @return true if all writes successful
        */
        virtual bool writeRandom(const QList<WriteItem>& items) = 0;
        
        // ==================== Fatek-Specific Commands ====================
        
        /**
        * @brief Get PLC system status
        * @return SystemStatus structure with detailed PLC state
        */
        virtual SystemStatus getSystemStatus() = 0;
        
        /**
        * @brief Control PLC RUN/STOP
        * @param run true for RUN, false for STOP
        * @return true if successful
        */
        virtual bool setRunStop(bool run) = 0;
        
        /**
        * @brief Single discrete control (SET/RESET/ENABLE/DISABLE)
        * @param address PLC address (X, Y, M, etc.)
        * @param action Control action
        * @return true if successful
        */
        virtual bool controlDiscrete(const QString& address, DiscreteAction action) = 0;
        
        /**
        * @brief Read enable/disable status of continuous discrete
        * @param startAddress Starting address
        * @param count Number of points to read (max 256)
        * @return List of enable/disable statuses
        */
        virtual QList<bool> readEnableStatus(const QString& startAddress, int count) = 0;
        
        /**
        * @brief Write set/reset status to continuous discrete
        * @param startAddress Starting address
        * @param statuses List of statuses to write
        * @return true if successful
        */
        virtual bool writeSetStatus(const QString& startAddress, const QList<bool>& statuses) = 0;
        
        /**
        * @brief Loopback test for communication verification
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
        virtual SubscriptionHandle subscribe(const QString& address,DataChangeCallback callback,int intervalMs = 1000) = 0;
        /**
        * @brief Subscribe to multiple addresses
        * @param addresses List of PLC addresses
        * @param callback Function called when any changes
        * @param intervalMs Polling interval
        * @return Handle for unsubscribe
        */
        virtual SubscriptionHandle subscribeMultiple(const QStringList& addresses,MultiDataChangeCallback callback,int intervalMs = 1000) = 0;
        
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
