#ifndef PLC_CLIENT_H
#define PLC_CLIENT_H

#include <stdint.h>
#include <stddef.h>
#include "fatek_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

// ==================== Opaque Handle ====================
typedef struct PlcClient PlcClient;

// ==================== Protocol Type (NEW) ====================
// Selects which FATEK protocol to use for communication.
typedef enum {
    PROTOCOL_BINARY = 0,   // M Series (default) - Binary protocol with CRC16
    PROTOCOL_ASCII  = 1    // FBs Series - ASCII protocol with LRC
} ProtocolType;

// ==================== Connection Type ====================
typedef enum {
    CONNECTION_ETHERNET = 0,
    CONNECTION_SERIAL = 1,
    CONNECTION_USB = 2
} ConnectionType;

// ==================== Serial Parameters ====================
typedef struct {
    char portName[16];
    int baudRate;
    int dataBits;
    int stopBits;
    char parity;
} SerialParams;

// ==================== Extended Connection Parameters ====================
//
// IMPORTANT — Protocol Field Initialization:
//
// The 'protocol' field at the end of this struct is NEW.
//
// To use it correctly, you MUST do one of the following:
//
//   Option 1 (RECOMMENDED):
//       ExtendedConnectionParams params = {0};   // Zero-initialize everything
//       params.protocol = PROTOCOL_ASCII;         // Then set explicitly
//       // ... set other fields ...
//
//   Option 2 (RECOMMENDED):
//       plc_client_set_protocol(client, PROTOCOL_ASCII);   // Call BEFORE connect
//       // ... the 'protocol' field in params will be IGNORED ...
//       plc_client_connect_ex(client, &params);
//
//   Option 3 (DO NOT USE):
//       ExtendedConnectionParams params;          // Uninitialized stack
//       params.type = ...;                        // Sets some fields
//       // params.protocol is GARBAGE here - undefined behavior
//
// If neither set_protocol() nor a properly-initialized params.protocol is
// used, the client's current protocol (default BINARY) is kept.
//
typedef struct {
    ConnectionType type;
    union {
        struct {
            char* ipAddress;
            int port;
        } ethernet;
        SerialParams serial;
    } connection;
    int timeoutMs;
    int retryCount;
    uint8_t stationId;
    ProtocolType protocol;      // NEW: See initialization notes above
} ExtendedConnectionParams;

// ==================== Legacy Connection Parameters ====================
//
// NOTE: This struct is UNCHANGED from previous versions.
typedef struct {
    char* ipAddress;
    int port;
    int timeoutMs;
    int retryCount;
    uint8_t stationId;
} ConnectionParams;

// ==================== Client Lifecycle ====================
PlcClient* plc_client_create(void);
void plc_client_destroy(PlcClient* client);
int plc_client_connect(PlcClient* client, const ConnectionParams* params);
int plc_client_connect_ex(PlcClient* client, const ExtendedConnectionParams* params);
void plc_client_disconnect(PlcClient* client);
int plc_client_is_connected(PlcClient* client);

// ==================== Protocol Selection (NEW) ====================
//
// plc_client_set_protocol:
//   Sets the protocol used by all subsequent operations.
//   Thread-safe (acquires the client mutex).
//   Can be called before or after connect, but changing protocol while
//   connected is discouraged. Recommended: set BEFORE connect.
//
//   Passing an invalid enum value (not PROTOCOL_BINARY or PROTOCOL_ASCII)
//   returns -1 and leaves the current protocol unchanged.
//
// plc_client_get_protocol:
//   Returns the current protocol. Thread-safe.
//
// plc_client_protocol_name:
//   Returns a human-readable name for a ProtocolType value.
//
int plc_client_set_protocol(PlcClient* client, ProtocolType protocol);
ProtocolType plc_client_get_protocol(PlcClient* client);
const char* plc_client_protocol_name(ProtocolType protocol);

// ==================== Legacy Register Operations (D register only - backward compatible) ====================
int plc_client_read_register(PlcClient* client, uint16_t address, uint16_t* value);
int plc_client_write_register(PlcClient* client, uint16_t address, uint16_t value);
int plc_client_read_registers(PlcClient* client, uint16_t startAddress,
                               uint16_t count, uint16_t* values);
int plc_client_write_registers(PlcClient* client, uint16_t startAddress,
                                uint16_t count, const uint16_t* values);

// ==================== Extended Register Operations (supports all device types) ====================
int plc_client_read_register_ex(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint16_t* value);
int plc_client_write_register_ex(PlcClient* client, uint32_t deviceType,
                                  uint16_t address, uint16_t value);

int plc_client_read_register_32(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint32_t* value);
int plc_client_write_register_32(PlcClient* client, uint32_t deviceType,
                                  uint16_t address, uint32_t value);

int plc_client_read_registers_ex(PlcClient* client, uint32_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint16_t* values);
int plc_client_write_registers_ex(PlcClient* client, uint32_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    const uint16_t* values);

int plc_client_read_registers_32(PlcClient* client, uint32_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint32_t* values);
int plc_client_write_registers_32(PlcClient* client, uint32_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    const uint32_t* values);

// ==================== Discrete Operations ====================
int plc_client_read_discrete_single(PlcClient* client, uint8_t deviceType,
                                     uint16_t address, uint8_t* value);
int plc_client_write_discrete_single(PlcClient* client, uint8_t deviceType,
                                      uint16_t address, uint8_t value);
int plc_client_read_discrete_batch(PlcClient* client, uint8_t deviceType,
                                     uint16_t startAddress, uint16_t count,
                                     uint8_t* values);
int plc_client_write_discrete_batch(PlcClient* client, uint8_t deviceType,
                                      uint16_t startAddress, uint16_t count,
                                      const uint8_t* values);

// ==================== Random Mixed Access ====================
typedef struct {
    uint32_t deviceType;   
    uint16_t address;
    uint8_t isBit;
} RandomReadItem;

typedef struct {
    uint32_t deviceType;   
    uint16_t address;
    uint8_t isBit;
    uint32_t value;
} RandomWriteItem;

typedef struct {
    uint8_t success;
    uint8_t errorCode;
    uint32_t value;
} RandomReadResult;

int plc_client_random_read(PlcClient* client, const RandomReadItem* items,
                           uint16_t count, RandomReadResult* results);
int plc_client_random_write(PlcClient* client, const RandomWriteItem* items,
                            uint16_t count);

// ==================== PLC Control ====================
typedef struct {
    uint8_t isRunning;
    uint8_t batteryLow;
    uint8_t checksumError;
    uint8_t memoryCardPresent;
    uint8_t watchdogTimeout;
    uint8_t idSet;
    uint8_t emergencyStop;
    uint8_t reserved;
} PlcSystemStatus;

typedef enum {
    DISCRETE_DISABLE = 0x01,
    DISCRETE_ENABLE  = 0x02,
    DISCRETE_SET     = 0x03,
    DISCRETE_RESET   = 0x04
} DiscreteControlAction;

int plc_client_get_system_status(PlcClient* client, PlcSystemStatus* status);
int plc_client_set_run_stop(PlcClient* client, uint8_t run);
int plc_client_control_discrete(PlcClient* client, uint8_t deviceType,
                                 uint16_t address, uint8_t action);

// ==================== Data Types ====================
typedef enum {
    DATA_TYPE_BIT = 0,
    DATA_TYPE_BYTE = 1,
    DATA_TYPE_WORD = 2,
    DATA_TYPE_INT = 3,
    DATA_TYPE_DWORD = 4,
    DATA_TYPE_DINT = 5,
    DATA_TYPE_FLOAT = 6,
    DATA_TYPE_BCD = 7,
    DATA_TYPE_AUTO = 255
} DataType;

int plc_client_read_typed(PlcClient* client, const char* address, 
                          DataType type, void* outValue);
int plc_client_write_typed(PlcClient* client, const char* address,
                           DataType type, const void* value);

int plc_client_read_enable_status(PlcClient* client, uint8_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint8_t* enabled);

int plc_client_loopback_test(PlcClient* client, const uint8_t* testData,
                              size_t dataLen, uint8_t* response, size_t* responseLen);

int plc_client_read_string(PlcClient* client, const char* address, uint32_t* value);
int plc_client_write_string(PlcClient* client, const char* address, uint32_t value);
int plc_client_read_multiple_string(PlcClient* client, const char** addresses,
                                     int count, uint32_t* values);
int plc_client_write_multiple_string(PlcClient* client, const char** addresses,
                                      const uint32_t* values, int count);

typedef void (*ConnectionCallback)(int connected, const char* message, void* userData);
typedef void (*ErrorCallback)(int errorCode, const char* message, void* userData);

void plc_client_set_connection_callback(PlcClient* client, 
                                         ConnectionCallback callback,
                                         void* userData);
void plc_client_set_error_callback(PlcClient* client,
                                   ErrorCallback callback,
                                   void* userData);

void plc_client_set_timeout(PlcClient* client, int timeoutMs);
void plc_client_set_retry_count(PlcClient* client, int retryCount);

int plc_client_get_last_error(PlcClient* client);
const char* plc_client_get_last_error_string(PlcClient* client);

#ifdef __cplusplus
}
#endif

#endif // PLC_CLIENT_H