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

/* Clear lastError/errorString so a stale message from an earlier failed call
 * cannot be observed after a later successful one. Called at the top of every
 * public API entry point, before any early return. */
void plc_clear_error(PlcClient* client);

/* True when the link is usable. Implemented in plc_client.c because it has to
 * consult both transports. Must be called with client->mutex held. */
int plc_client_is_connected(PlcClient* client);

/* Standard preamble for a public API that talks to the PLC: assumes the lock is
 * held, verifies the connection and records a clear error if it is down.
 * Returns 0 when the caller may proceed, -1 when it must leave the lock and
 * fail. Exists so the 22 not-connected early exits share one error message
 * instead of silently returning -1 with a stale lastError. */
int plc_require_connected(PlcClient* client);

/* Raw transport write/read on whichever link is currently open. */
int plc_transport_send(PlcClient* client, const uint8_t* data, size_t len);
int plc_transport_receive(PlcClient* client, uint8_t* buffer, size_t bufferSize,
                          size_t* received);

/* Discard anything already waiting in the receive buffer. Called immediately
 * before sending a new query so a late reply to a previous (timed-out) command
 * is not mistaken for the answer to this one. */
void plc_transport_flush(PlcClient* client);

/* Monotonic millisecond counter for receive deadlines. Never goes backwards,
 * which wall-clock time can do (DST, NTP step) and would otherwise stall a
 * receive loop forever. */
uint64_t plc_now_ms(void);

/* Accumulate exactly `need` bytes, looping over however many partial reads the
 * transport hands back. Returns 0 when the buffer is full, -1 on timeout or a
 * hard error. *got (optional) receives the byte count actually collected so the
 * caller can include a partial frame in its error message.
 *
 * A transport read is NOT guaranteed to deliver a whole frame: TCP is a byte
 * stream, and a USB CDC serial driver hands data over in whatever chunks the
 * device sends. Treating one read as one frame is what made long replies fail
 * intermittently. */
int plc_read_exact(PlcClient* client, uint8_t* buf, size_t need, size_t* got);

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

/* Parse a textual address ("D100", "WX16", "DR200") into its numeric parts.
 *
 * Implemented once per protocol, because the two protocols have different
 * device tables and different alignment rules: Binary uses the M-series
 * allocation (packet_maker's address_parser.c), ASCII uses the FBs-series one
 * (fatek_ascii_address_parser.c). The shared layer must not carry a third,
 * divergent copy of the same syntax.
 *
 * Returns 0 on success, -1 on failure. On failure `error` (when non-NULL and
 * errorSize > 0) receives a human-readable reason. */
int plc_proto_parse_address(const char* address, uint32_t* deviceType,
                            uint16_t* addr, int* isBit,
                            char* error, size_t errorSize);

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
