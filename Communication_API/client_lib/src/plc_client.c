/* ============================================================================
 * PLC client — protocol-independent layer
 *
 * This file owns everything that does not depend on which protocol is spoken:
 * the client lifecycle, the TCP/serial connection, the mutex, argument
 * validation and the public C API surface.
 *
 * The wire protocol itself lives behind the plc_proto_* primitives declared in
 * plc_client_internal.h. Exactly one of plc_client_binary.c or
 * plc_client_ascii.c is compiled into a given build, chosen by
 * FATEK_PROTOCOL in CMake, so there is no runtime dispatch and no
 * "if (protocol == ...)" in this file.
 *
 * Locking contract: this layer takes client->mutex around a single call into
 * the back end. The back end never locks, and never calls back into a public
 * plc_client_* function.
 * ========================================================================== */

#include "plc_client_internal.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

/* ============================================================================
 * Shared helpers
 * ========================================================================== */

int plc_device_data_size(uint32_t deviceType, uint8_t isBit) {
    if (isBit) return 1;
    switch (deviceType) {
        /* 32-bit devices */
        case 0x4444: case 0x4452: case 0x4446:
        case 0x445758: case 0x445759: case 0x44574D:
        case 0x445753: case 0x445754: case 0x445743:
        case 0x445254: case 0x445243:
            return 4;
        /* 16-bit devices */
        case 0x44: case 0x52: case 0x46:
        case 0x5758: case 0x5759: case 0x574D:
        case 0x5753: case 0x5754: case 0x5743:
        case 0x5254: case 0x5243:
            return 2;
        default:
            return -1;
    }
}

void plc_set_error(PlcClient* client, int code, const char* message) {
    if (!client) return;          /* a NULL client has nowhere to store it */
    client->lastError = code;
    /* strncpy, not snprintf: the destination is a fixed 256-byte field, so
     * truncation is the only failure mode and must still leave a terminated
     * string. */
    strncpy(client->errorString, message, sizeof(client->errorString) - 1);
    client->errorString[sizeof(client->errorString) - 1] = '\0';
}

void plc_clear_error(PlcClient* client) {
    if (!client) return;
    client->lastError = 0;
    client->errorString[0] = '\0';
}

int plc_require_connected(PlcClient* client) {
    /* Called with client->mutex held. Deliberately inlines the connection test
     * instead of calling plc_client_is_connected(), which locks again. */
    int up;
    if (client->isSerial) {
        up = client->isConnected && serial_is_open(&client->serial);
    } else {
        up = client->isConnected && tcp_is_connected(&client->conn);
    }
    if (up) return 0;

    plc_set_error(client, -1, "Not connected to PLC");
    return -1;
}

int plc_transport_send(PlcClient* client, const uint8_t* data, size_t len) {
    if (client->isSerial) {
        return serial_send(&client->serial, data, len);
    }
    return tcp_send(&client->conn, data, len);
}

void plc_transport_flush(PlcClient* client) {
    if (client->isSerial) {
        serial_flush(&client->serial);
    } else {
        tcp_flush(&client->conn);
    }
}

uint64_t plc_now_ms(void) {
#ifdef _WIN32
    return (uint64_t)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)(ts.tv_nsec / 1000000);
#endif
}

int plc_read_exact(PlcClient* client, uint8_t* buf, size_t need, size_t* got) {
    if (got) *got = 0;
    if (need == 0) return 0;

    int timeoutMs = client->params.timeoutMs;
    if (timeoutMs <= 0) timeoutMs = 3000;      /* same default the connect APIs use */

    uint64_t deadline = plc_now_ms() + (uint64_t)timeoutMs;
    size_t have = 0;

    while (have < need) {
        size_t n = 0;
        int rc = plc_transport_receive(client, buf + have, need - have, &n);

        if (rc == 0) {
            if (n > 0) {
                have += n;
                continue;
            }
            /* A zero-byte success means the driver's own read timeout expired
             * before anything arrived (Windows ReadFile reports timeouts this
             * way). Keep waiting until our deadline; the underlying read blocks
             * for at most its configured timeout, so this cannot busy-spin. */
            if (plc_now_ms() >= deadline) break;
            continue;
        }

        /* TCP_RECV_TIMEOUT means "not yet" - keep waiting until the deadline,
         * because a slow PLC may deliver the rest of the frame shortly. Any
         * other code is fatal (peer closed, socket error). */
        if (rc != TCP_RECV_TIMEOUT) {
            if (got) *got = have;
            return -1;
        }
        if (plc_now_ms() >= deadline) break;
    }

    if (got) *got = have;
    return (have == need) ? 0 : -1;
}

int plc_transport_receive(PlcClient* client, uint8_t* buffer, size_t bufferSize,
                          size_t* received) {
    if (client->isSerial) {
        return serial_receive(&client->serial, buffer, bufferSize, received);
    }
    return tcp_receive(&client->conn, buffer, bufferSize, received);
}

/* Reject addresses that violate the protocol's word/double-word overlay rules.
 * The rule itself is per-protocol (M-series pads to 16/32, FBs-series to
 * 8/16), so the back end supplies the alignment. */
static int validate_alignment(PlcClient* client, uint32_t deviceType,
                              uint16_t address) {
    uint8_t align = plc_proto_word_alignment(deviceType);
    if (align != 0 && (address % align) != 0) {
        char message[192];
        snprintf(message, sizeof(message),
                 "Address not aligned for device 0x%X at address %u "
                 "(WX/WY/WM and DWX/DWY/DWM require aligned addresses)",
                 deviceType, address);
        plc_set_error(client, -1, message);
        return -1;
    }
    return 0;
}

/* ============================================================================
 * Client lifecycle
 * ========================================================================== */

PlcClient* plc_client_create(void) {
    PlcClient* client = (PlcClient*)calloc(1, sizeof(PlcClient));
    if (client) {
        InitializeCriticalSection(&client->mutex);
        client->conn.sock = INVALID_SOCKET_VAL;
#ifdef _WIN32
        client->serial.handle = INVALID_HANDLE_VALUE;
#else
        client->serial.fd = -1;
#endif
        client->params.type = CONNECTION_ETHERNET;
        client->isSerial = 0;
    }
    return client;
}

void plc_client_destroy(PlcClient* client) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        plc_client_disconnect(client);
        LeaveCriticalSection(&client->mutex);
        DeleteCriticalSection(&client->mutex);
        free(client);
    }
}

/* ============================================================================
 * Connect
 * ========================================================================== */

int plc_client_connect(PlcClient* client, const ConnectionParams* params) {
    plc_clear_error(client);
    if (!client || !params) {
        plc_set_error(client, -1, "Invalid argument: params is NULL");
        return -1;
    }

    EnterCriticalSection(&client->mutex);

    client->params.type = CONNECTION_ETHERNET;
    client->params.timeoutMs  = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId  = params->stationId;

    if (params->ipAddress) {
        client->params.connection.ethernet.ipAddress = strdup(params->ipAddress);
    }
    client->params.connection.ethernet.port = params->port;

    int result = tcp_connect(&client->conn, params->ipAddress,
                             params->port, params->timeoutMs);
    if (result == 0) {
        client->isConnected = 1;
        client->isSerial = 0;
        client->lastError = 0;
        if (client->connectionCallback) {
            client->connectionCallback(1, "Connected successfully",
                                       client->callbackUserData);
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }
    plc_set_error(client, -1, "Connection failed");
    if (client->connectionCallback) {
        client->connectionCallback(0, "Connection failed",
                                   client->callbackUserData);
    }
    LeaveCriticalSection(&client->mutex);
    return -1;
}

int plc_client_connect_ex(PlcClient* client, const ExtendedConnectionParams* params) {
    plc_clear_error(client);
    if (!client || !params) {
        plc_set_error(client, -1, "Invalid argument: params is NULL");
        return -1;
    }

    EnterCriticalSection(&client->mutex);

    client->params.type       = params->type;
    client->params.timeoutMs  = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId  = params->stationId;

    int result = -1;

    if (params->type == CONNECTION_ETHERNET) {
        client->isSerial = 0;
        if (params->connection.ethernet.ipAddress) {
            client->params.connection.ethernet.ipAddress =
                strdup(params->connection.ethernet.ipAddress);
        }
        client->params.connection.ethernet.port = params->connection.ethernet.port;
        result = tcp_connect(&client->conn,
                             params->connection.ethernet.ipAddress,
                             params->connection.ethernet.port,
                             params->timeoutMs);
    }
    else if (params->type == CONNECTION_SERIAL || params->type == CONNECTION_USB) {
        client->isSerial = 1;
        memcpy(&client->params.connection.serial, &params->connection.serial,
               sizeof(SerialParams));
        result = serial_open(&client->serial,
                             params->connection.serial.portName,
                             params->connection.serial.baudRate,
                             params->connection.serial.dataBits,
                             params->connection.serial.stopBits,
                             params->connection.serial.parity);
    }

    if (result == 0) {
        client->isConnected = 1;
        client->lastError = 0;
        if (client->connectionCallback) {
            client->connectionCallback(1, "Connected successfully",
                                       client->callbackUserData);
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }
    plc_set_error(client, -1, "Connection failed");
    if (client->connectionCallback) {
        client->connectionCallback(0, "Connection failed",
                                   client->callbackUserData);
    }
    LeaveCriticalSection(&client->mutex);
    return -1;
}

int plc_client_connect_serial(PlcClient* client,
                              const char* portName,
                              int baudRate, int dataBits, int stopBits,
                              char parity, uint8_t stationId, int timeoutMs) {
    plc_clear_error(client);
    if (!client || !portName) {
        plc_set_error(client, -1, "Invalid argument: client or portName is NULL");
        return -1;
    }

    ExtendedConnectionParams params;
    memset(&params, 0, sizeof(params));
    params.type       = CONNECTION_SERIAL;
    params.timeoutMs  = timeoutMs;
    params.retryCount = 3;
    params.stationId  = stationId;
    strncpy(params.connection.serial.portName, portName, 15);
    params.connection.serial.portName[15] = '\0';
    params.connection.serial.baudRate = baudRate;
    params.connection.serial.dataBits = dataBits;
    params.connection.serial.stopBits = stopBits;
    params.connection.serial.parity   = parity;
    return plc_client_connect_ex(client, &params);
}

int plc_client_connect_ethernet(PlcClient* client,
                                const char* ipAddress, int port,
                                uint8_t stationId, int timeoutMs) {
    plc_clear_error(client);
    if (!client || !ipAddress) {
        plc_set_error(client, -1, "Invalid argument: client or ipAddress is NULL");
        return -1;
    }

    ExtendedConnectionParams params;
    memset(&params, 0, sizeof(params));
    params.type       = CONNECTION_ETHERNET;
    params.timeoutMs  = timeoutMs;
    params.retryCount = 3;
    params.stationId  = stationId;
    params.connection.ethernet.ipAddress = (char*)ipAddress;
    params.connection.ethernet.port      = port;
    return plc_client_connect_ex(client, &params);
}

void plc_client_disconnect(PlcClient* client) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        if (client->isSerial) {
            serial_close(&client->serial);
        } else {
            tcp_disconnect(&client->conn);
        }
        client->isConnected = 0;
        if (client->connectionCallback) {
            client->connectionCallback(0, "Disconnected",
                                       client->callbackUserData);
        }
        if (!client->isSerial && client->params.type == CONNECTION_ETHERNET &&
            client->params.connection.ethernet.ipAddress) {
            free(client->params.connection.ethernet.ipAddress);
            client->params.connection.ethernet.ipAddress = NULL;
        }
        LeaveCriticalSection(&client->mutex);
    }
}

int plc_client_is_connected(PlcClient* client) {
    if (!client) return 0;
    EnterCriticalSection(&client->mutex);
    int result;
    if (client->isSerial) {
        result = client->isConnected && serial_is_open(&client->serial);
    } else {
        result = client->isConnected && tcp_is_connected(&client->conn);
    }
    LeaveCriticalSection(&client->mutex);
    return result;
}

/* ============================================================================
 * Register access
 *
 * Each entry point follows the same shape: validate arguments and alignment
 * without the lock, take the lock, re-check the connection (it can drop while
 * we were validating), call one back-end primitive, release.
 * ========================================================================== */

int plc_client_read_register_ex(PlcClient* client, uint32_t deviceType,
                                uint16_t address, uint16_t* value) {
    plc_clear_error(client);
    if (!client || !value) {
        plc_set_error(client, -1, "Invalid argument: client or value is NULL");
        return -1;
    }
    if (plc_device_data_size(deviceType, 0) == 4) {
        plc_set_error(client, -1,
                      "32-bit device type requires read_register_32");
        return -1;
    }
    if (validate_alignment(client, deviceType, address) != 0) {
        plc_set_error(client, -1, "Invalid argument: address is NULL");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_read_register(client, deviceType, address, value);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_register_ex(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint16_t value) {
    plc_clear_error(client);
    if (!client) {
        plc_set_error(NULL, -1, "Invalid argument: client is NULL");
        return -1;
    }
    if (plc_device_data_size(deviceType, 0) == 4) {
        plc_set_error(client, -1,
                      "32-bit device type requires write_register_32");
        return -1;
    }
    if (validate_alignment(client, deviceType, address) != 0) {
        plc_set_error(client, -1, "Invalid argument: address is NULL");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_write_register(client, deviceType, address, value);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_register_32(PlcClient* client, uint32_t deviceType,
                                uint16_t address, uint32_t* value) {
    plc_clear_error(client);
    if (!client || !value) {
        plc_set_error(client, -1, "Invalid argument: client or value is NULL");
        return -1;
    }
    if (validate_alignment(client, deviceType, address) != 0) {
        plc_set_error(client, -1, "Invalid argument: address is NULL");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_read_register_32(client, deviceType, address, value);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_register_32(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint32_t value) {
    plc_clear_error(client);
    if (!client) {
        plc_set_error(NULL, -1, "Invalid argument: client is NULL");
        return -1;
    }
    if (validate_alignment(client, deviceType, address) != 0) {
        plc_set_error(client, -1, "Invalid argument: address is NULL");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_write_register_32(client, deviceType, address, value);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_registers_ex(PlcClient* client, uint32_t deviceType,
                                 uint16_t startAddress, uint16_t count,
                                 uint16_t* values) {
    plc_clear_error(client);
    if (!client || !values || count == 0 || count > 64) {
        plc_set_error(client, -1, "Invalid count (1..64)");
        return -1;
    }
    if (validate_alignment(client, deviceType, startAddress) != 0) {
        plc_set_error(client, -1, "Invalid argument");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_read_registers(client, deviceType,
                                          startAddress, count, values);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_registers_ex(PlcClient* client, uint32_t deviceType,
                                  uint16_t startAddress, uint16_t count,
                                  const uint16_t* values) {
    plc_clear_error(client);
    if (!client || !values || count == 0 || count > 64) {
        plc_set_error(client, -1, "Invalid count (1..64)");
        return -1;
    }
    if (validate_alignment(client, deviceType, startAddress) != 0) {
        plc_set_error(client, -1, "Invalid argument");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_write_registers(client, deviceType,
                                           startAddress, count, values);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_registers_32(PlcClient* client, uint32_t deviceType,
                                 uint16_t startAddress, uint16_t count,
                                 uint32_t* values) {
    plc_clear_error(client);
    if (!client || !values || count == 0 || count > 32) {
        plc_set_error(client, -1, "Invalid count (1..32)");
        return -1;
    }
    if (validate_alignment(client, deviceType, startAddress) != 0) {
        plc_set_error(client, -1, "Invalid argument");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_read_registers_32(client, deviceType,
                                             startAddress, count, values);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_registers_32(PlcClient* client, uint32_t deviceType,
                                  uint16_t startAddress, uint16_t count,
                                  const uint32_t* values) {
    plc_clear_error(client);
    if (!client || !values || count == 0 || count > 32) {
        plc_set_error(client, -1, "Invalid count (1..32)");
        return -1;
    }
    if (validate_alignment(client, deviceType, startAddress) != 0) {
        plc_set_error(client, -1, "Invalid argument");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_write_registers_32(client, deviceType,
                                              startAddress, count, values);
    LeaveCriticalSection(&client->mutex);
    return result;
}

/* ============================================================================
 * Legacy register ops (D only)
 * ========================================================================== */

int plc_client_read_register(PlcClient* client, uint16_t address, uint16_t* value) {
    return plc_client_read_register_ex(client, 0x44, address, value);
}

int plc_client_write_register(PlcClient* client, uint16_t address, uint16_t value) {
    return plc_client_write_register_ex(client, 0x44, address, value);
}

int plc_client_read_registers(PlcClient* client, uint16_t startAddress,
                              uint16_t count, uint16_t* values) {
    return plc_client_read_registers_ex(client, 0x44, startAddress, count, values);
}

int plc_client_write_registers(PlcClient* client, uint16_t startAddress,
                               uint16_t count, const uint16_t* values) {
    return plc_client_write_registers_ex(client, 0x44, startAddress, count, values);
}

/* ============================================================================
 * Discrete operations
 * ========================================================================== */

int plc_client_read_discrete_batch(PlcClient* client, uint8_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint8_t* values) {
    plc_clear_error(client);
    if (!client || !values || count == 0 || count > 256) {
        plc_set_error(client, -1, "Invalid count (1..256)");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_read_discrete(client, deviceType,
                                         startAddress, count, values);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_discrete_batch(PlcClient* client, uint8_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    const uint8_t* values) {
    plc_clear_error(client);
    if (!client || !values || count == 0 || count > 256) {
        plc_set_error(client, -1, "Invalid count (1..256)");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_write_discrete(client, deviceType,
                                          startAddress, count, values);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_discrete_single(PlcClient* client, uint8_t deviceType,
                                    uint16_t address, uint8_t* value) {
    plc_clear_error(client);
    return plc_client_read_discrete_batch(client, deviceType, address, 1, value);
}

int plc_client_write_discrete_single(PlcClient* client, uint8_t deviceType,
                                     uint16_t address, uint8_t value) {
    plc_clear_error(client);
    return plc_client_write_discrete_batch(client, deviceType, address, 1, &value);
}

/* ============================================================================
 * Random mixed access
 * ========================================================================== */

int plc_client_random_read(PlcClient* client, const RandomReadItem* items,
                           uint16_t count, RandomReadResult* results) {
    plc_clear_error(client);
    if (!client || !items || !results || count == 0 || count > 64) {
        plc_set_error(client, -1, "Invalid count (1..64)");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_random_read(client, items, count, results);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_random_write(PlcClient* client, const RandomWriteItem* items,
                            uint16_t count) {
    plc_clear_error(client);
    if (!client || !items || count == 0 || count > 32) {
        plc_set_error(client, -1, "Invalid count (1..32)");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_random_write(client, items, count);
    LeaveCriticalSection(&client->mutex);
    return result;
}

/* ============================================================================
 * PLC control
 * ========================================================================== */

int plc_client_get_system_status(PlcClient* client, PlcSystemStatus* status) {
    plc_clear_error(client);
    if (!client || !status) {
        plc_set_error(client, -1, "Invalid argument: status is NULL");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_get_system_status(client, status);
    LeaveCriticalSection(&client->mutex);
    return result;
}

#if defined(FATEK_BUILD_ASCII)
int plc_client_get_detail_system_status(PlcClient* client,
                                        PlcDetailSystemStatus* status) {
    plc_clear_error(client);
    if (!client || !status) {
        plc_set_error(client, -1, "Invalid argument: status is NULL");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_get_detail_system_status(client, status);
    LeaveCriticalSection(&client->mutex);
    return result;
}
#endif /* FATEK_BUILD_ASCII */

int plc_client_set_run_stop(PlcClient* client, uint8_t run) {
    plc_clear_error(client);

    if (!client) {
        plc_set_error(client, -1, "Invalid argument");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_set_run_stop(client, run);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_control_discrete(PlcClient* client, uint8_t deviceType,
                                uint16_t address, uint8_t action) {
    plc_clear_error(client);
    if (!client) {
        plc_set_error(client, -1, "Invalid argument");
        return -1;
    }

    /* The control code is 1..4 in both protocols. Reject anything else here so
     * neither back end can emit an out-of-range code (ASCII would also widen
     * to two characters for values >= 10 and corrupt the frame). */
    if (action < (uint8_t)DISCRETE_DISABLE || action > (uint8_t)DISCRETE_RESET) {
        plc_set_error(client, -1,
                      "Invalid discrete control action (expected 1..4)");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_control_discrete(client, deviceType, address, action);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_enable_status(PlcClient* client, uint8_t deviceType,
                                  uint16_t startAddress, uint16_t count,
                                  uint8_t* enabled) {
    plc_clear_error(client);
    if (!client || !enabled || count == 0 || count > 256) {
        plc_set_error(client, -1, "Invalid count (1..256)");
        return -1;
    }

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_read_enable_status(client, deviceType,
                                              startAddress, count, enabled);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_loopback_test(PlcClient* client, const uint8_t* testData,
                             size_t dataLen, uint8_t* response,
                             size_t* responseLen) {
    plc_clear_error(client);
    if (!client || !testData || !response || !responseLen ||
        dataLen == 0 || dataLen > 256) return -1;

    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    int result = plc_proto_loopback(client, testData, dataLen,
                                    response, responseLen);
    LeaveCriticalSection(&client->mutex);
    return result;
}

/* ============================================================================
 * String-address helpers
 *
 * The address syntax ("D100", "WX10", "DD200") is shared by both protocols;
 * only the numeric device type it maps to differs in interpretation, which is
 * the back end's concern.
 * ========================================================================== */

static int parse_plc_address_string(const char* address, uint32_t* deviceType,
                                    uint16_t* addr, int* isBit) {
    /* Pure parser: no client, so it reports failure only through its return
     * value. The caller owns the error message. */
    if (!address) return -1;
    size_t len = strlen(address);
    if (len < 2) return -1;

    char first  = address[0];
    char second = (len > 1) ? address[1] : 0;
    char third  = (len > 2) ? address[2] : 0;

    if (first == 'D' && second == 'W') {
        *isBit = 0;
        if (third == 'X') { *deviceType = 0x445758; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'Y') { *deviceType = 0x445759; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'M') { *deviceType = 0x44574D; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'S') { *deviceType = 0x445753; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'T') { *deviceType = 0x445754; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'C') { *deviceType = 0x445743; *addr = (uint16_t)atoi(address + 3); return 0; }
        return -1;
    }
    if (first == 'D' && second == 'R' && len >= 3) {
        if (third == 'T') { *isBit = 0; *deviceType = 0x445254; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'C') { *isBit = 0; *deviceType = 0x445243; *addr = (uint16_t)atoi(address + 3); return 0; }
    }
    if (first == 'D' && (second == 'D' || second == 'R' || second == 'F')) {
        *isBit = 0;
        if (second == 'D') *deviceType = 0x4444;
        else if (second == 'R') *deviceType = 0x4452;
        else *deviceType = 0x4446;
        *addr = (uint16_t)atoi(address + 2);
        return 0;
    }
    if (first == 'W') {
        *isBit = 0;
        if (second == 'S') { *deviceType = 0x5753; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'T') { *deviceType = 0x5754; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'C') { *deviceType = 0x5743; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'X') { *deviceType = 0x5758; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'Y') { *deviceType = 0x5759; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'M') { *deviceType = 0x574D; *addr = (uint16_t)atoi(address + 2); return 0; }
        return -1;
    }
    if (first == 'R') {
        if (second == 'T') { *isBit = 0; *deviceType = 0x5254; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'C') { *isBit = 0; *deviceType = 0x5243; *addr = (uint16_t)atoi(address + 2); return 0; }
        *isBit = 0; *deviceType = 0x52; *addr = (uint16_t)atoi(address + 1); return 0;
    }
    switch (first) {
        case 'X': *deviceType = 0x58; *isBit = 1; break;
        case 'Y': *deviceType = 0x59; *isBit = 1; break;
        case 'M': *deviceType = 0x4D; *isBit = 1; break;
        case 'S': *deviceType = 0x53; *isBit = 1; break;
        case 'T': *deviceType = 0x54; *isBit = 1; break;
        case 'C': *deviceType = 0x43; *isBit = 1; break;
        case 'D': *deviceType = 0x44; *isBit = 0; break;
        case 'F': *deviceType = 0x46; *isBit = 0; break;
        default: return -1;
    }
    *addr = (uint16_t)atoi(address + 1);
    return 0;
}

int plc_client_read_typed(PlcClient* client, const char* address,
                          DataType type, void* outValue) {
    plc_clear_error(client);
    if (!client || !address || !outValue) {
        plc_set_error(client, -1, "Invalid argument: address or outValue is NULL");
        return -1;
    }
    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        plc_set_error(client, -1, "Invalid address format");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    if (!isBit && validate_alignment(client, deviceType, addr) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result = -1;
    if (isBit) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)deviceType,
                                                  addr, &bitValue);
        if (result == 0) {
            if (type == DATA_TYPE_BIT || type == DATA_TYPE_AUTO) {
                *(uint8_t*)outValue = bitValue;
            } else {
                *(uint16_t*)outValue = bitValue;
            }
        }
    } else {
        int dataSize = plc_device_data_size(deviceType, 0);
        if (dataSize == 4) {
            uint32_t value32;
            result = plc_proto_read_register_32(client, deviceType, addr,
                                                &value32);
            if (result == 0) {
                if (type == DATA_TYPE_FLOAT) memcpy(outValue, &value32, sizeof(float));
                else                          *(uint32_t*)outValue = value32;
            }
        } else {
            uint16_t value16;
            result = plc_proto_read_register(client, deviceType, addr, &value16);
            if (result == 0) {
                if (type == DATA_TYPE_DWORD || type == DATA_TYPE_DINT ||
                    type == DATA_TYPE_FLOAT) {
                    *(uint32_t*)outValue = value16;
                } else {
                    *(uint16_t*)outValue = value16;
                }
            }
        }
    }
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_typed(PlcClient* client, const char* address,
                           DataType type, const void* value) {
    plc_clear_error(client);
    if (!client || !address || !value) {
        plc_set_error(client, -1, "Invalid argument: address or value is NULL");
        return -1;
    }
    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        plc_set_error(client, -1, "Invalid address format");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    if (!isBit && validate_alignment(client, deviceType, addr) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result = -1;
    if (isBit) {
        uint8_t bitValue = (type == DATA_TYPE_BIT || type == DATA_TYPE_AUTO) ?
                           *(const uint8_t*)value : (*(const uint16_t*)value != 0);
        result = plc_client_write_discrete_single(client, (uint8_t)deviceType,
                                                   addr, bitValue);
    } else {
        int dataSize = plc_device_data_size(deviceType, 0);
        if (dataSize == 4) {
            uint32_t value32;
            if (type == DATA_TYPE_FLOAT) memcpy(&value32, value, sizeof(float));
            else                          value32 = *(const uint32_t*)value;
            result = plc_proto_write_register_32(client, deviceType, addr, value32);
        } else {
            uint16_t value16;
            if (type == DATA_TYPE_FLOAT) {
                float f = *(const float*)value;
                value16 = (uint16_t)f;
            } else if (type == DATA_TYPE_DWORD || type == DATA_TYPE_DINT) {
                value16 = (uint16_t)(*(const uint32_t*)value);
            } else {
                value16 = *(const uint16_t*)value;
            }
            result = plc_proto_write_register(client, deviceType, addr, value16);
        }
    }
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_string(PlcClient* client, const char* address, uint32_t* value) {
    plc_clear_error(client);
    if (!client || !address || !value) {
        plc_set_error(client, -1, "Invalid argument: address or value is NULL");
        return -1;
    }
    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        plc_set_error(client, -1, "Invalid address format");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    if (!isBit && validate_alignment(client, deviceType, addr) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result = -1;
    if (isBit) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)deviceType,
                                                  addr, &bitValue);
        if (result == 0) *value = bitValue;
    } else {
        int dataSize = plc_device_data_size(deviceType, 0);
        if (dataSize == 4) {
            result = plc_proto_read_register_32(client, deviceType, addr, value);
        } else {
            uint16_t regValue;
            result = plc_proto_read_register(client, deviceType, addr, &regValue);
            if (result == 0) *value = regValue;
        }
    }
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_string(PlcClient* client, const char* address, uint32_t value) {
    plc_clear_error(client);
    if (!client || !address) {
        plc_set_error(client, -1, "Invalid argument: address is NULL");
        return -1;
    }
    EnterCriticalSection(&client->mutex);
    if (plc_require_connected(client) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        plc_set_error(client, -1, "Invalid address format");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    if (!isBit && validate_alignment(client, deviceType, addr) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result = -1;
    if (isBit) {
        if (value > 1) {
            plc_set_error(client, -1, "Bit device value must be 0 or 1");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        result = plc_client_write_discrete_single(client, (uint8_t)deviceType,
                                                   addr, (uint8_t)value);
    } else {
        int dataSize = plc_device_data_size(deviceType, 0);
        if (dataSize == 4) {
            result = plc_proto_write_register_32(client, deviceType, addr, value);
        } else {
            if (value > 0xFFFF) {
                plc_set_error(client, -1, "Register value exceeds 65535");
                LeaveCriticalSection(&client->mutex);
                return -1;
            }
            result = plc_proto_write_register(client, deviceType, addr,
                                              (uint16_t)value);
        }
    }
    LeaveCriticalSection(&client->mutex);
    return result;
}

/* The multi-address helpers deliberately call the public single-address
 * functions, which take and release the lock per element. */
int plc_client_read_multiple_string(PlcClient* client, const char** addresses,
                                    int count, uint32_t* values) {
    plc_clear_error(client);
    if (!client || !addresses || !values || count <= 0 || count > 64) {
        plc_set_error(client, -1, "Invalid count (1..64)");
        return -1;
    }
    for (int i = 0; i < count; i++) {
        if (plc_client_read_string(client, addresses[i], &values[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

int plc_client_write_multiple_string(PlcClient* client, const char** addresses,
                                     const uint32_t* values, int count) {
    plc_clear_error(client);
    if (!client || !addresses || !values || count <= 0 || count > 64) {
        plc_set_error(client, -1, "Invalid count (1..64)");
        return -1;
    }
    for (int i = 0; i < count; i++) {
        if (plc_client_write_string(client, addresses[i], values[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

/* ============================================================================
 * Callbacks and configuration
 * ========================================================================== */

void plc_client_set_connection_callback(PlcClient* client,
                                        ConnectionCallback callback,
                                        void* userData) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->connectionCallback = callback;
        client->callbackUserData = userData;
        LeaveCriticalSection(&client->mutex);
    }
}

void plc_client_set_error_callback(PlcClient* client,
                                   ErrorCallback callback,
                                   void* userData) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->errorCallback = callback;
        client->callbackUserData = userData;
        LeaveCriticalSection(&client->mutex);
    }
}

int plc_client_get_last_error(PlcClient* client) {
    if (!client) {
        plc_set_error(client, -1, "Invalid argument");
        return -1;
    }
    EnterCriticalSection(&client->mutex);
    int error = client->lastError;
    LeaveCriticalSection(&client->mutex);
    return error;
}

const char* plc_client_get_last_error_string(PlcClient* client) {
    if (!client) return "Invalid client";
    EnterCriticalSection(&client->mutex);
    const char* str = client->errorString;
    LeaveCriticalSection(&client->mutex);
    return str;
}

void plc_client_set_timeout(PlcClient* client, int timeoutMs) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->params.timeoutMs = timeoutMs;
        if (!client->isSerial) {
            client->conn.timeoutMs = timeoutMs;
        }
        LeaveCriticalSection(&client->mutex);
    }
}

void plc_client_set_retry_count(PlcClient* client, int retryCount) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->params.retryCount = retryCount;
        LeaveCriticalSection(&client->mutex);
    }
}
