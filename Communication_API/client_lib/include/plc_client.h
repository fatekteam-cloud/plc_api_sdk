#ifndef PLC_CLIENT_H
#define PLC_CLIENT_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================================
 * DLL Export / Import Macros
 * ========================================================================== */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(PLC_STATIC_BUILD)
        #define PLC_CLIENT_API
    #elif defined(PLC_CLIENT_BUILDING)
        #define PLC_CLIENT_API __declspec(dllexport)
    #else
        #define PLC_CLIENT_API __declspec(dllimport)
    #endif
#else
    #define PLC_CLIENT_API
#endif

/* ============================================================================
 * Build mode validation
 * ========================================================================== */

#if !defined(FATEK_BUILD_BINARY) && !defined(FATEK_BUILD_ASCII)
    #error "FATEK protocol build mode not set. Define FATEK_BUILD_BINARY, FATEK_BUILD_ASCII, or FATEK_BUILD_COMBINED."
#endif

#if defined(FATEK_BUILD_COMBINED)
    #define FATEK_HAS_BOTH_PROTOCOLS 1
#else
    #define FATEK_HAS_BOTH_PROTOCOLS 0
#endif

/* ============================================================================
 * Protocol-specific includes
 * ========================================================================== */

#if defined(FATEK_BUILD_BINARY)
    #include "fatek_protocol.h"
#endif

#if defined(FATEK_BUILD_ASCII) && !defined(FATEK_BUILD_BINARY)
    #define ERR_NO_ERROR                0x00
    #define ERR_ILLEGAL_VALUE           0x02
    #define ERR_ILLEGAL_FORMAT          0x04
    #define ERR_CHECKSUM_ERROR          0x05
    #define ERR_ID_MISMATCH             0x06
    #define ERR_SYNTAX_ERROR            0x07
    #define ERR_FUNCTION_NOT_SUPPORTED  0x09
    #define ERR_ILLEGAL_ADDRESS         0x0A
    const char* fatek_error_string(uint8_t errorCode);
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ==================== Opaque Handle ==================== */
typedef struct PlcClient PlcClient;

/* ==================== Protocol Type ==================== */
#if FATEK_HAS_BOTH_PROTOCOLS
typedef enum {
    PROTOCOL_BINARY = 0,
    PROTOCOL_ASCII  = 1
} ProtocolType;
#endif

/* ==================== Protocol Identification ==================== */
#if defined(FATEK_BUILD_COMBINED)
    #define FATEK_BUILD_NAME "Binary + ASCII (Combined)"
    #define FATEK_BUILD_ID   3
#elif defined(FATEK_BUILD_ASCII)
    #define FATEK_BUILD_NAME "ASCII (FBs Series)"
    #define FATEK_BUILD_ID   1
#else
    #define FATEK_BUILD_NAME "Binary (M Series)"
    #define FATEK_BUILD_ID   0
#endif

/* ==================== Connection Type ==================== */
typedef enum {
    CONNECTION_ETHERNET = 0,
    CONNECTION_SERIAL   = 1,
    CONNECTION_USB      = 2
} ConnectionType;

/* ==================== Serial Parameters ==================== */
typedef struct {
    char portName[16];
    int  baudRate;
    int  dataBits;
    int  stopBits;
    char parity;
} SerialParams;

/* ==================== Extended Connection Parameters ==================== */
typedef struct {
    ConnectionType type;
    union {
        struct {
            char* ipAddress;
            int   port;
        } ethernet;
        SerialParams serial;
    } connection;
    int     timeoutMs;
    int     retryCount;
    uint8_t stationId;
#if FATEK_HAS_BOTH_PROTOCOLS
    ProtocolType protocol;
#endif
} ExtendedConnectionParams;

/* ==================== Legacy Connection Parameters ==================== */
typedef struct {
    char*   ipAddress;
    int     port;
    int     timeoutMs;
    int     retryCount;
    uint8_t stationId;
} ConnectionParams;

/* ==================== Client Lifecycle ==================== */
PLC_CLIENT_API PlcClient* plc_client_create(void);
PLC_CLIENT_API void       plc_client_destroy(PlcClient* client);

PLC_CLIENT_API int plc_client_connect(PlcClient* client, const ConnectionParams* params);
PLC_CLIENT_API int plc_client_connect_ex(PlcClient* client, const ExtendedConnectionParams* params);

PLC_CLIENT_API void plc_client_disconnect(PlcClient* client);
PLC_CLIENT_API int  plc_client_is_connected(PlcClient* client);

/* ==================== Primitive-Only Connect ==================== */
#if FATEK_HAS_BOTH_PROTOCOLS
PLC_CLIENT_API int plc_client_connect_serial(PlcClient* client,
                              const char* portName,
                              int baudRate,
                              int dataBits,
                              int stopBits,
                              char parity,
                              uint8_t stationId,
                              int timeoutMs,
                              ProtocolType protocol);

PLC_CLIENT_API int plc_client_connect_ethernet(PlcClient* client,
                                const char* ipAddress,
                                int port,
                                uint8_t stationId,
                                int timeoutMs,
                                ProtocolType protocol);
#else
PLC_CLIENT_API int plc_client_connect_serial(PlcClient* client,
                              const char* portName,
                              int baudRate,
                              int dataBits,
                              int stopBits,
                              char parity,
                              uint8_t stationId,
                              int timeoutMs);

PLC_CLIENT_API int plc_client_connect_ethernet(PlcClient* client,
                                const char* ipAddress,
                                int port,
                                uint8_t stationId,
                                int timeoutMs);
#endif

/* ==================== Protocol Selection ==================== */
#if FATEK_HAS_BOTH_PROTOCOLS
PLC_CLIENT_API int          plc_client_set_protocol(PlcClient* client, ProtocolType protocol);
PLC_CLIENT_API ProtocolType plc_client_get_protocol(PlcClient* client);
PLC_CLIENT_API const char*  plc_client_protocol_name(ProtocolType protocol);
#endif

/* ==================== Legacy Register Operations (D only) ==================== */
PLC_CLIENT_API int plc_client_read_register(PlcClient* client, uint16_t address, uint16_t* value);
PLC_CLIENT_API int plc_client_write_register(PlcClient* client, uint16_t address, uint16_t value);
PLC_CLIENT_API int plc_client_read_registers(PlcClient* client, uint16_t startAddress,
                               uint16_t count, uint16_t* values);
PLC_CLIENT_API int plc_client_write_registers(PlcClient* client, uint16_t startAddress,
                                uint16_t count, const uint16_t* values);

/* ==================== Extended Register Operations ==================== */
PLC_CLIENT_API int plc_client_read_register_ex(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint16_t* value);
PLC_CLIENT_API int plc_client_write_register_ex(PlcClient* client, uint32_t deviceType,
                                  uint16_t address, uint16_t value);

PLC_CLIENT_API int plc_client_read_register_32(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint32_t* value);
PLC_CLIENT_API int plc_client_write_register_32(PlcClient* client, uint32_t deviceType,
                                  uint16_t address, uint32_t value);

PLC_CLIENT_API int plc_client_read_registers_ex(PlcClient* client, uint32_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint16_t* values);
PLC_CLIENT_API int plc_client_write_registers_ex(PlcClient* client, uint32_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    const uint16_t* values);

PLC_CLIENT_API int plc_client_read_registers_32(PlcClient* client, uint32_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint32_t* values);
PLC_CLIENT_API int plc_client_write_registers_32(PlcClient* client, uint32_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    const uint32_t* values);

/* ==================== Discrete Operations ==================== */
PLC_CLIENT_API int plc_client_read_discrete_single(PlcClient* client, uint8_t deviceType,
                                     uint16_t address, uint8_t* value);
PLC_CLIENT_API int plc_client_write_discrete_single(PlcClient* client, uint8_t deviceType,
                                      uint16_t address, uint8_t value);
PLC_CLIENT_API int plc_client_read_discrete_batch(PlcClient* client, uint8_t deviceType,
                                     uint16_t startAddress, uint16_t count,
                                     uint8_t* values);
PLC_CLIENT_API int plc_client_write_discrete_batch(PlcClient* client, uint8_t deviceType,
                                      uint16_t startAddress, uint16_t count,
                                      const uint8_t* values);

/* ==================== Random Mixed Access ==================== */
typedef struct {
    uint32_t deviceType;
    uint16_t address;
    uint8_t  isBit;
} RandomReadItem;

typedef struct {
    uint32_t deviceType;
    uint16_t address;
    uint8_t  isBit;
    uint32_t value;
} RandomWriteItem;

typedef struct {
    uint8_t  success;
    uint8_t  errorCode;
    uint32_t value;
} RandomReadResult;

PLC_CLIENT_API int plc_client_random_read(PlcClient* client, const RandomReadItem* items,
                           uint16_t count, RandomReadResult* results);
PLC_CLIENT_API int plc_client_random_write(PlcClient* client, const RandomWriteItem* items,
                            uint16_t count);

/* ==================== PLC Control ==================== */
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

PLC_CLIENT_API int plc_client_get_system_status(PlcClient* client, PlcSystemStatus* status);
PLC_CLIENT_API int plc_client_set_run_stop(PlcClient* client, uint8_t run);
PLC_CLIENT_API int plc_client_control_discrete(PlcClient* client, uint8_t deviceType,
                                 uint16_t address, uint8_t action);

/* ==================== Detail System Status (ASCII only) ====================
 * Command "53" reads a 64-byte detailed status block. It is an ASCII (FBs
 * series) protocol command only; the Binary (M series) command set ends at
 * 0x4E, so this API is not declared in Binary builds at all.
 * ========================================================================== */
#if defined(FATEK_BUILD_ASCII)
typedef struct {
    /* Raw STATUS 1 .. STATUS 64 exactly as received (see FATEK Appendix 1,
     * section 1.4.2, command 53). Kept so callers can reach reserved bytes
     * and any future field without a library change. */
    uint8_t raw[64];

    /* STATUS 1 - status bits */
    uint8_t isRunning;          /* B0: 1 = RUN, 0 = STOP */
    uint8_t batteryLow;         /* B1: 1 = battery low */
    uint8_t checksumError;      /* B2: 1 = ladder checksum error */
    uint8_t memoryCardPresent;  /* B3: 1 = memory pack present */
    uint8_t watchdogTimeout;    /* B4: 1 = WDT timeout */
    uint8_t idSet;              /* B5: 1 = ID set */
    uint8_t emergencyStop;      /* B6: 1 = emergency stop */

    /* STATUS 2 - CPU type code: 0x00 = MA, 0x01 = MC, other = reserved */
    uint8_t plcType;
    /* STATUS 3 - I/O point code: 0x00 = 10, 0x01 = 14, 0x02 = 20, ... */
    uint8_t ioPointCode;
    /* STATUS 4 - OS version: 0x40 = V4.0x, 0x41 = V4.1x, ... */
    uint8_t osVersion;

    /* STATUS 5..28 - 16-bit big-endian values (Hi byte first) */
    uint16_t ladderSize;        /* STATUS 5-6   ladder size in words */
    uint16_t discreteInput;     /* STATUS 7-8   DI count */
    uint16_t discreteOutput;    /* STATUS 9-10  DO count */
    uint16_t registerInput;     /* STATUS 11-12 AI count */
    uint16_t registerOutput;    /* STATUS 13-14 AO count */
    uint16_t mRelay;            /* STATUS 15-16 M relay size */
    uint16_t sRelay;            /* STATUS 17-18 S relay size */
    uint16_t lRelay;            /* STATUS 19-20 L relay size */
    uint16_t rRegister;         /* STATUS 21-22 R register size */
    uint16_t dRegister;         /* STATUS 23-24 D register size */
    uint16_t timer;             /* STATUS 25-26 timer count */
    uint16_t counter;           /* STATUS 27-28 counter count */
} PlcDetailSystemStatus;

PLC_CLIENT_API int plc_client_get_detail_system_status(PlcClient* client,
                                        PlcDetailSystemStatus* status);
#endif /* FATEK_BUILD_ASCII */

/* ==================== Data Types ==================== */
typedef enum {
    DATA_TYPE_BIT   = 0,
    DATA_TYPE_BYTE  = 1,
    DATA_TYPE_WORD  = 2,
    DATA_TYPE_INT   = 3,
    DATA_TYPE_DWORD = 4,
    DATA_TYPE_DINT  = 5,
    DATA_TYPE_FLOAT = 6,
    DATA_TYPE_BCD   = 7,
    DATA_TYPE_AUTO  = 255
} DataType;

PLC_CLIENT_API int plc_client_read_typed(PlcClient* client, const char* address,
                          DataType type, void* outValue);
PLC_CLIENT_API int plc_client_write_typed(PlcClient* client, const char* address,
                           DataType type, const void* value);

PLC_CLIENT_API int plc_client_read_enable_status(PlcClient* client, uint8_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint8_t* enabled);

PLC_CLIENT_API int plc_client_loopback_test(PlcClient* client, const uint8_t* testData,
                              size_t dataLen, uint8_t* response,
                              size_t* responseLen);

PLC_CLIENT_API int plc_client_read_string(PlcClient* client, const char* address, uint32_t* value);
PLC_CLIENT_API int plc_client_write_string(PlcClient* client, const char* address, uint32_t value);
PLC_CLIENT_API int plc_client_read_multiple_string(PlcClient* client, const char** addresses,
                                     int count, uint32_t* values);
PLC_CLIENT_API int plc_client_write_multiple_string(PlcClient* client, const char** addresses,
                                      const uint32_t* values, int count);

/* ==================== Callbacks ==================== */
typedef void (*ConnectionCallback)(int connected, const char* message, void* userData);
typedef void (*ErrorCallback)(int errorCode, const char* message, void* userData);

PLC_CLIENT_API void plc_client_set_connection_callback(PlcClient* client,
                                         ConnectionCallback callback,
                                         void* userData);
PLC_CLIENT_API void plc_client_set_error_callback(PlcClient* client,
                                   ErrorCallback callback,
                                   void* userData);

PLC_CLIENT_API void plc_client_set_timeout(PlcClient* client, int timeoutMs);
PLC_CLIENT_API void plc_client_set_retry_count(PlcClient* client, int retryCount);

PLC_CLIENT_API int         plc_client_get_last_error(PlcClient* client);
PLC_CLIENT_API const char* plc_client_get_last_error_string(PlcClient* client);

#ifdef __cplusplus
}
#endif

#endif /* PLC_CLIENT_H */