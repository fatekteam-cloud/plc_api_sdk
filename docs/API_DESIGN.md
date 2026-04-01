# M-PLC Communication API - Design Specification

## 1. Project Objective
Build a professional-grade communication SDK for Fatek M-Series PLCs that can be packaged and sold to customers as a complete solution (DLLs + Headers + Documentation + Examples).

## 2. Core Design Principles
- **Simple API** - Easy to learn and use
- **Thread-safe** - Safe for multi-threaded applications  
- **Cross-platform** - Windows, Linux support
- **Well-documented** - Clear function descriptions with examples
- **Modern C++17** - RAII, smart pointers, lambdas

## 3. API Interface Definition

### 3.1 Main Interface - IPlcClient
```cpp
namespace MPlc {
    class IPlcClient {
    public:
        virtual ~IPlcClient() = default;
        
        // === Connection Management ===
        virtual bool connect(const ConnectionParams& params) = 0;
        virtual void disconnect() = 0;
        virtual bool isConnected() const = 0;
        
        // === Data Operations ===
        virtual QVariant read(const QString& address, DataType type = DataType::Word) = 0;
        virtual bool write(const QString& address, const QVariant& value, DataType type = DataType::Word) = 0;
        
        // === Bulk Operations ===
        virtual QList<QVariant> readMultiple(const QStringList& addresses, 
                                             const QList<DataType>& types = {}) = 0;
        virtual bool writeMultiple(const QMap<QString, QVariant>& values,
                                   const QMap<QString, DataType>& types = {}) = 0;
        
        // === Monitoring ===
        virtual SubscriptionHandle subscribe(const QString& address, 
                                            DataChangeCallback callback,
                                            int intervalMs = 1000) = 0;
        virtual void unsubscribe(SubscriptionHandle handle) = 0;
        virtual void unsubscribeAll() = 0;
        
        // === Configuration ===
        virtual void setTimeout(int ms) = 0;
        virtual int getTimeout() const = 0;
        virtual void setRetryCount(int count) = 0;
        virtual int getRetryCount() const = 0;
        
        // === Diagnostics ===
        virtual ErrorCode getLastError() const = 0;
        virtual QString getLastErrorString() const = 0;
        virtual QString getClientInfo() const = 0;
        
        // === Callbacks ===
        virtual void setConnectionCallback(ConnectionStatusCallback callback) = 0;
        virtual void setErrorCallback(ErrorCallback callback) = 0;
    };
}
```
---
#### 2. **Connection Parameters Structure** 
```cpp
    struct ConnectionParams {
    ProtocolType protocol = ProtocolType::ModbusTCP;
    QString ipAddress = "192.168.1.100";
    int port = 502;
    int timeoutMs = 3000;
    int retryCount = 3;
    int unitId = 1;                    // Modbus unit ID
    QString serialPort;                // For RTU
    int baudRate = 19200;              // For RTU
    QVariantMap customParams;          // Protocol-specific settings
    };

    // Supported Protocols
    enum class ProtocolType {
    ModbusTCP,      // Modbus TCP/IP
    ModbusRTU,      // Modbus RTU (serial)
    FatekNative,    // Native Fatek protocol
    OPCUA          // OPC UA (future)
    };
```
---
#### 3. **Error Handling**
```cpp
    enum class ErrorCode {
        Success = 0,
        ConnectionFailed = 100,
        ConnectionLost = 101,
        Timeout = 102,
        InvalidAddress = 200,
        InvalidDataType = 201,
        InvalidValue = 202,
        DeviceNotResponding = 300,
        ProtocolError = 301,
        NotConnected = 400,
        AlreadyConnected = 401,
        SubscriptionFailed = 500,
        InternalError = 900
    };

    class PlcException : public std::exception {
    public:
        PlcException(ErrorCode code, const QString& message);
        ErrorCode code() const noexcept;
        const char* what() const noexcept override;
        QString message() const;
    };
```
---
#### 4. **Data Types Supported**
```cpp
   enum class DataType {
    Bit,        // Single bit (coil)
    Byte,       // 8-bit
    Word,       // 16-bit unsigned
    Int,        // 16-bit signed
    DWord,      // 32-bit unsigned
    DInt,       // 32-bit signed
    Float,      // 32-bit float
    String,     // ASCII string
    BCD         // Binary Coded Decimal
    }; 
```
---
#### 5. **Callback Mechanisms**
```cpp
    using SubscriptionHandle = uint64_t;
    using DataChangeCallback = std::function<void(const QString& address, const QVariant& value)>;
    using ConnectionStatusCallback = std::function<void(bool connected, const QString& message)>;
    using ErrorCallback = std::function<void(ErrorCode code, const QString& message)>;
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

