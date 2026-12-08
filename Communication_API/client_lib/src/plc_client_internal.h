#ifndef PLC_CLIENT_INTERNAL_H
#define PLC_CLIENT_INTERNAL_H

/* ============================================================================
 * Internal interface shared by the client_lib translation units.
 *
 * This header is NOT installed. It exists so the protocol-independent layer
 * (plc_client.c: lifecycle, connection, locking, argument validation) and the
 * two protocol back ends (plc_client_binary.c, plc_client_ascii.c) can share
 * the client structure and a small set of primitives.
 *
 * Layering rules:
 *   - plc_client.c owns the CRITICAL_SECTION. It locks, validates and then
 *     calls exactly one plc_proto_* primitive.
 *   - The plc_proto_* implementations therefore run with the lock already
 *     held ("nolock" semantics) and must never lock or unlock themselves.
 *   - Only one protocol back end is compiled per build (FATEK_BUILD_BINARY or
 *     FATEK_BUILD_ASCII), so each primitive has exactly one definition.
 * ========================================================================== */

#include "plc_client.h"
#include "tcp_transport.h"
#include "serial_transport.h"

/* The protocol header supplies the build identity (FATEK_BUILD_NAME/ID), the
 * protocol's command/error codes and, for ASCII, PlcDetailSystemStatus.
 * Exactly one of these is compiled into any given build. */
#if defined(FATEK_BUILD_BINARY)
    #include "plc_client_binary.h"
#elif defined(FATEK_BUILD_ASCII)
    #include "plc_client_ascii.h"
#else
    #error "FATEK protocol build mode not set. Define FATEK_BUILD_BINARY or FATEK_BUILD_ASCII."
#endif

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Client structure
 * ========================================================================== */

struct PlcClient {
    TcpConnection conn;
    SerialConnection serial;
    ExtendedConnectionParams params;
    int lastError;
    char errorString[256];
    int isConnected;
    int isSerial;
    CRITICAL_SECTION mutex;

    ConnectionCallback connectionCallback;
    ErrorCallback errorCallback;
    void* callbackUserData;
};

/* ============================================================================
 * Shared helpers (implemented in plc_client.c)
 * ========================================================================== */

/* Width in bytes of one element of a device type: 1 (bit), 2, 4, or -1 when
 * the device type is not recognised. */
int plc_device_data_size(uint32_t deviceType, uint8_t isBit);

/* Record an error on the client. `message` must be a string literal or other
 * storage that outlives the call; it is copied into client->errorString. */
void plc_set_error(PlcClient* client, int code, const char* message);

/* Raw transport write/read on whichever link is currently open. */
int plc_transport_send(PlcClient* client, const uint8_t* data, size_t len);
int plc_transport_receive(PlcClient* client, uint8_t* buffer, size_t bufferSize,
                          size_t* received);

/* ============================================================================
 * Protocol primitives
 *
 * One definition per build. All of them are called with client->mutex held and
 * return 0 on success, -1 on failure (having set lastError/errorString where a
 * meaningful message exists).
 * ========================================================================== */

/* Alignment that WX/WY/WM and DWX/DWY/DWM require, in elements: 0 means the
 * device has no alignment constraint. Binary and ASCII use different rules
 * (M-series pads to 16/32, FBs-series to 8/16), which is why this is a
 * per-protocol function rather than a table in the shared layer. */
uint8_t plc_proto_word_alignment(uint32_t deviceType);

int plc_proto_read_register(PlcClient* client, uint32_t deviceType,
                            uint16_t address, uint16_t* value);
int plc_proto_write_register(PlcClient* client, uint32_t deviceType,
                             uint16_t address, uint16_t value);
int plc_proto_read_register_32(PlcClient* client, uint32_t deviceType,
                               uint16_t address, uint32_t* value);
int plc_proto_write_register_32(PlcClient* client, uint32_t deviceType,
                                uint16_t address, uint32_t value);

int plc_proto_read_registers(PlcClient* client, uint32_t deviceType,
                             uint16_t startAddress, uint16_t count,
                             uint16_t* values);
int plc_proto_write_registers(PlcClient* client, uint32_t deviceType,
                              uint16_t startAddress, uint16_t count,
                              const uint16_t* values);
int plc_proto_read_registers_32(PlcClient* client, uint32_t deviceType,
                                uint16_t startAddress, uint16_t count,
                                uint32_t* values);
int plc_proto_write_registers_32(PlcClient* client, uint32_t deviceType,
                                 uint16_t startAddress, uint16_t count,
                                 const uint32_t* values);

int plc_proto_read_discrete(PlcClient* client, uint8_t deviceType,
                            uint16_t startAddress, uint16_t count,
                            uint8_t* values);
int plc_proto_write_discrete(PlcClient* client, uint8_t deviceType,
                             uint16_t startAddress, uint16_t count,
                             const uint8_t* values);

int plc_proto_get_system_status(PlcClient* client, PlcSystemStatus* status);
int plc_proto_set_run_stop(PlcClient* client, uint8_t run);
int plc_proto_control_discrete(PlcClient* client, uint8_t deviceType,
                               uint16_t address, uint8_t action);
int plc_proto_read_enable_status(PlcClient* client, uint8_t deviceType,
                                 uint16_t startAddress, uint16_t count,
                                 uint8_t* enabled);
int plc_proto_loopback(PlcClient* client, const uint8_t* testData,
                       size_t dataLen, uint8_t* response, size_t* responseLen);

int plc_proto_random_read(PlcClient* client, const RandomReadItem* items,
                          uint16_t count, RandomReadResult* results);
int plc_proto_random_write(PlcClient* client, const RandomWriteItem* items,
                           uint16_t count);

/* ASCII-only: command "53" detail system status. Compiled only in ASCII
 * builds, so the shared layer guards its call site with FATEK_BUILD_ASCII. */
#if defined(FATEK_BUILD_ASCII)
int plc_proto_get_detail_system_status(PlcClient* client,
                                       PlcDetailSystemStatus* status);
#endif

#ifdef __cplusplus
}
#endif

#endif /* PLC_CLIENT_INTERNAL_H */
