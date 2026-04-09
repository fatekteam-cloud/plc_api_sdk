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

// ==================== Connection Parameters ====================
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
void plc_client_disconnect(PlcClient* client);
int plc_client_is_connected(PlcClient* client);

// ==================== Single Point Operations ====================
int plc_client_read_register(PlcClient* client, uint16_t address, uint16_t* value);
int plc_client_write_register(PlcClient* client, uint16_t address, uint16_t value);

// Single point discrete (1 point only)
int plc_client_read_discrete_single(PlcClient* client, uint8_t deviceType,
                                     uint16_t address, uint8_t* value);
int plc_client_write_discrete_single(PlcClient* client, uint8_t deviceType,
                                      uint16_t address, uint8_t value);

// ==================== Batch Register Operations ====================
int plc_client_read_registers(PlcClient* client, uint16_t startAddress,
                               uint16_t count, uint16_t* values);
int plc_client_write_registers(PlcClient* client, uint16_t startAddress,
                                uint16_t count, const uint16_t* values);

// ==================== Batch Discrete Operations (multiple points) ====================
int plc_client_read_discrete_batch(PlcClient* client, uint8_t deviceType,
                                     uint16_t startAddress, uint16_t count,
                                     uint8_t* values);
int plc_client_write_discrete_batch(PlcClient* client, uint8_t deviceType,
                                      uint16_t startAddress, uint16_t count,
                                      const uint8_t* values);

// ==================== Random Mixed Access (CMD 48H, 49H) ====================
typedef struct {
    uint8_t deviceType;
    uint16_t address;
    uint8_t isBit;
} RandomReadItem;

typedef struct {
    uint8_t deviceType;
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

// ==================== PLC Control (CMD 40H, 41H, 42H) ====================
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
                                 uint16_t address, uint8_t action);  // Use uint8_t for action

// ==================== Data Types ====================

typedef enum {
    DATA_TYPE_BIT = 0,      // Single bit (0/1)
    DATA_TYPE_BYTE = 1,     // 8-bit unsigned
    DATA_TYPE_WORD = 2,     // 16-bit unsigned
    DATA_TYPE_INT = 3,      // 16-bit signed
    DATA_TYPE_DWORD = 4,    // 32-bit unsigned
    DATA_TYPE_DINT = 5,     // 32-bit signed
    DATA_TYPE_FLOAT = 6,    // 32-bit IEEE 754 float
    DATA_TYPE_BCD = 7,      // Binary coded decimal
    DATA_TYPE_AUTO = 255    // Auto-detect
} DataType;

/**
 * @brief Read with type conversion
 * 
 * @param client    PLC client handle
 * @param address   String address
 * @param type      Expected data type
 * @param outValue  Pointer to output buffer (size depends on type)
 * @return 0 on success, -1 on error
 */
int plc_client_read_typed(PlcClient* client, const char* address, 
                          DataType type, void* outValue);

/**
 * @brief Write with type conversion
 * 
 * @param client    PLC client handle
 * @param address   String address
 * @param type      Data type of value
 * @param value     Pointer to value buffer
 * @return 0 on success, -1 on error
 */
int plc_client_write_typed(PlcClient* client, const char* address,
                           DataType type, const void* value);

// ==================== Read Enable Status (CMD 43H) ====================
int plc_client_read_enable_status(PlcClient* client, uint8_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint8_t* enabled);

// ==================== Loopback Test (CMD 4EH) ====================
int plc_client_loopback_test(PlcClient* client, const uint8_t* testData,
                              size_t dataLen, uint8_t* response, size_t* responseLen);


// ==================== High-Level String Address Operations ====================

/**
 * @brief Read value using string address (e.g., "D100", "M0")
 * 
 * This automatically detects device type and handles bit vs register reads.
 * 
 * @param client    PLC client handle
 * @param address   String address (e.g., "D100", "M0", "X10")
 * @param value     Output value (for bits: 0/1, for registers: 0-65535)
 * @return 0 on success, -1 on error
 * 
 * Example:
 *   uint32_t value;
 *   plc_client_read_string(client, "D100", &value);  // Reads D100 register
 *   plc_client_read_string(client, "M0", &value);    // Reads M0 bit
 */
int plc_client_read_string(PlcClient* client, const char* address, uint32_t* value);

/**
 * @brief Write value using string address
 * 
 * @param client    PLC client handle
 * @param address   String address (e.g., "D100", "M0")
 * @param value     Value to write (for bits: 0 or 1, for registers: 0-65535)
 * @return 0 on success, -1 on error
 */
int plc_client_write_string(PlcClient* client, const char* address, uint32_t value);

/**
 * @brief Read multiple values using string addresses
 * 
 * @param client     PLC client handle
 * @param addresses  Array of string addresses
 * @param count      Number of addresses
 * @param values     Output array of values (caller allocates)
 * @return 0 on success, -1 on error
 */
int plc_client_read_multiple_string(PlcClient* client, const char** addresses,
                                     int count, uint32_t* values);

/**
 * @brief Write multiple values using string addresses
 * 
 * @param client     PLC client handle
 * @param addresses  Array of string addresses
 * @param values     Array of values to write
 * @param count      Number of items
 * @return 0 on success, -1 on error
 */
int plc_client_write_multiple_string(PlcClient* client, const char** addresses,
                                      const uint32_t* values, int count);


// ==================== Callback Types ====================

/**
 * @brief Connection status change callback
 * @param connected  1 if connected, 0 if disconnected
 * @param message    Status message
 * @param userData   User-provided pointer
 */
typedef void (*ConnectionCallback)(int connected, const char* message, void* userData);

/**
 * @brief Error callback
 * @param errorCode  Error code
 * @param message    Error description
 * @param userData   User-provided pointer
 */
typedef void (*ErrorCallback)(int errorCode, const char* message, void* userData);

/**
 * @brief Set connection status callback
 * @param client    PLC client handle
 * @param callback  Callback function (NULL to disable)
 * @param userData  User data passed to callback
 */
void plc_client_set_connection_callback(PlcClient* client, 
                                         ConnectionCallback callback,
                                         void* userData);

/**
 * @brief Set error callback
 * @param client    PLC client handle
 * @param callback  Callback function (NULL to disable)
 * @param userData  User data passed to callback
 */
void plc_client_set_error_callback(PlcClient* client,
                                   ErrorCallback callback,
                                   void* userData);                                      
// ==================== Configuration ====================
void plc_client_set_timeout(PlcClient* client, int timeoutMs);
void plc_client_set_retry_count(PlcClient* client, int retryCount);

// ==================== Diagnostics ====================
int plc_client_get_last_error(PlcClient* client);
const char* plc_client_get_last_error_string(PlcClient* client);

#ifdef __cplusplus
}
#endif

#endif // PLC_CLIENT_H