/* ============================================================================
 * Binary protocol back end (M Series)
 *
 * Implements the plc_proto_* primitives declared in plc_client_internal.h
 * using the packet_maker frame builder/parser. Every function here runs with
 * client->mutex already held by plc_client.c and must not lock.
 * ========================================================================== */

#include "plc_client_internal.h"

#if defined(FATEK_BUILD_BINARY)

#include "plc_client_binary.h"
#include "address_parser.h"

#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Device type encoding
 * ========================================================================== */

/* Encode a device type as the 1-3 raw bytes the protocol expects. Returns the
 * number of bytes written, or -1 for an unknown device type. */
static int get_device_type_bytes(uint32_t deviceType, uint8_t* typeBytes) {
    switch (deviceType) {
        case 0x58: case 0x59: case 0x4D: case 0x53: case 0x54: case 0x43:
        case 0x44: case 0x52: case 0x46:
            typeBytes[0] = deviceType & 0xFF;
            return 1;
        case 0x5758: case 0x5759: case 0x574D:
        case 0x5753: case 0x5754: case 0x5743:
        case 0x5254: case 0x5243:
        case 0x4444: case 0x4452: case 0x4446:
            typeBytes[0] = (deviceType >> 8) & 0xFF;
            typeBytes[1] = deviceType & 0xFF;
            return 2;
        case 0x445758: case 0x445759: case 0x44574D:
        case 0x445753: case 0x445754: case 0x445743:
        case 0x445254: case 0x445243:
            typeBytes[0] = (deviceType >> 16) & 0xFF;
            typeBytes[1] = (deviceType >> 8) & 0xFF;
            typeBytes[2] = deviceType & 0xFF;
            return 3;
        default:
            return -1;
    }
}

/* Encode the device type or record an error. Returns byte count or -1. */
static int require_device_type_bytes(PlcClient* client, uint32_t deviceType,
                                     uint8_t* typeBytes) {
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        plc_set_error(client, -1, "Unknown device type");
    }
    return typeLen;
}

/* ============================================================================
 * Query / response plumbing
 * ========================================================================== */

/* Read exactly one response frame.
 *
 * The frame layout is
 *     52 10 <lenHi> <lenLo> <payload: len bytes> <crcLo> <crcHi> 55 AA
 * so the total size is known after four bytes. Reading those four bytes first
 * and then exactly the remainder is the only way to be correct on a byte-stream
 * transport: a single read() may return half a frame (TCP segmentation) or
 * several frames' worth of bytes.
 *
 * Any garbage before the 52 10 header - typically a late reply to a previous
 * command that timed out - is skipped one byte at a time so the stream
 * resynchronises instead of failing. */
static int receive_frame(PlcClient* client, size_t capacity,
                         uint8_t** outFrame, size_t* outLen) {
    uint8_t header[4];
    if (plc_read_exact(client, header, sizeof(header), NULL) != 0) {
        plc_set_error(client, -1,
                      "Binary: no response from PLC (timeout or link down)");
        return -1;
    }

    /* Resync onto 52 10. Bounded by the frame size so a permanently corrupt
     * stream cannot spin forever. */
    size_t skipped = 0;
    while (!(header[0] == FATEK_RESPONSE_HEADER &&
             header[1] == FATEK_PROTOCOL_ID)) {
        if (++skipped > capacity) {
            plc_set_error(client, -1,
                          "Binary: response header not found (garbage on link)");
            return -1;
        }
        memmove(header, header + 1, 3);
        if (plc_read_exact(client, header + 3, 1, NULL) != 0) {
            plc_set_error(client, -1, "Binary: truncated response header");
            return -1;
        }
    }

    uint16_t payloadLen = (uint16_t)((header[2] << 8) | header[3]);
    /* 4 header bytes + payload + 2 CRC + 2 terminator */
    size_t total = 4u + (size_t)payloadLen + 4u;

    if (total > capacity) {
        plc_set_error(client, -1, "Binary: response exceeds expected size");
        return -1;
    }

    uint8_t* frame = (uint8_t*)malloc(total);
    if (!frame) {
        plc_set_error(client, -1, "Binary: out of memory");
        return -1;
    }
    memcpy(frame, header, sizeof(header));

    size_t got = 0;
    if (plc_read_exact(client, frame + 4, total - 4, &got) != 0) {
        free(frame);
        plc_set_error(client, -1,
                      "Binary: incomplete response (timed out mid-frame)");
        return -1;
    }

    *outFrame = frame;
    *outLen   = total;
    return 0;
}

/* Build a query frame, send it and read the reply. On success *outData owns a
 * heap buffer the caller must free; *outDataLen is its length. A non-zero PLC
 * error code is turned into a client error and reported as failure. */
static int exchange(PlcClient* client, uint8_t command,
                    const uint8_t* payload, size_t payloadLen,
                    size_t responseCapacity, uint8_t** outData,
                    size_t* outDataLen) {
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, command,
                                     payload, payloadLen, &frame);
    if (frameLen < 0) {
        plc_set_error(client, -1, "Binary: failed to build query");
        return -1;
    }

    /* Drop anything left over from an earlier command before asking for more,
     * so its late reply cannot be parsed as this command's answer. */
    plc_transport_flush(client);

    if (plc_transport_send(client, frame, (size_t)frameLen) != frameLen) {
        free(frame);
        plc_set_error(client, -1, "Binary: send failed");
        return -1;
    }
    free(frame);

    uint8_t* response = NULL;
    size_t   received = 0;
    if (receive_frame(client, responseCapacity, &response, &received) != 0) {
        return -1;
    }

    uint8_t stationId, commandOut, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    int rc = fatek_parse_response(response, received, &stationId, &commandOut,
                                  &error, &data, &dataLen);
    free(response);
    if (rc != 0) {
        plc_set_error(client, -1,
                      "Binary: malformed response (CRC or framing error)");
        return -1;
    }
    if (error != ERR_NO_ERROR) {
        plc_set_error(client, error, fatek_error_string(error));
        if (data) free(data);
        return -1;
    }

    *outData = data;
    *outDataLen = dataLen;
    return 0;
}

/* Like exchange() but discards the payload; for writes and controls. */
static int exchange_discard(PlcClient* client, uint8_t command,
                            const uint8_t* payload, size_t payloadLen) {
    uint8_t* data = NULL;
    size_t dataLen = 0;
    int rc = exchange(client, command, payload, payloadLen, 1024,
                      &data, &dataLen);
    if (data) free(data);
    return rc;
}

/* ============================================================================
 * Alignment
 * ========================================================================== */

/* Parse a textual address with the shared M-series parser (packet_maker's
 * address_parser.c), so the string form used by the C API and the C++ wrapper
 * is validated by exactly the same table as the one the protocol documents.
 * The parser already enforces range and alignment, which is why the callers
 * below still run validate_alignment(): that one covers the ASCII rules and
 * the numeric-address entry points. */
int plc_proto_parse_address(const char* address, uint32_t* deviceType,
                            uint16_t* addr, int* isBit,
                            char* error, size_t errorSize) {
    ParsedAddress parsed;
    if (parse_plc_address(address, &parsed) != 0) {
        if (error && errorSize > 0) {
            snprintf(error, errorSize, "%s",
                     parsed.errorMsg[0] ? parsed.errorMsg : "Invalid address format");
        }
        return -1;
    }
    *deviceType = parsed.deviceType;
    *addr       = parsed.address;
    *isBit      = parsed.isBitDevice ? 1 : 0;
    return 0;
}

uint8_t plc_proto_word_alignment(uint32_t deviceType) {
    switch (deviceType) {
        case 0x5758: /* WX */
        case 0x5759: /* WY */
        case 0x574D: /* WM */
            return 16;
        case 0x445758: /* DWX */
        case 0x445759: /* DWY */
        case 0x44574D: /* DWM */
            return 32;
        default:
            return 0;
    }
}

/* ============================================================================
 * 16-bit register access
 * ========================================================================== */

int plc_proto_read_register(PlcClient* client, uint32_t deviceType,
                            uint16_t address, uint16_t* value) {
    uint8_t typeBytes[4];
    int typeLen = require_device_type_bytes(client, deviceType, typeBytes);
    if (typeLen < 0) return -1;

    uint8_t payload[8];
    payload[0] = 0x01;                       /* one element */
    memcpy(payload + 1, typeBytes, (size_t)typeLen);
    payload[1 + typeLen]     = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;

    uint8_t* data = NULL;
    size_t dataLen = 0;
    if (exchange(client, CMD_READ_REGISTER, payload,
                 (size_t)(1 + typeLen + 2), 1024, &data, &dataLen) != 0) {
        return -1;
    }
    if (dataLen >= 2) {
        *value = (uint16_t)((data[0] << 8) | data[1]);
    }
    if (data) free(data);
    return 0;
}

int plc_proto_write_register(PlcClient* client, uint32_t deviceType,
                             uint16_t address, uint16_t value) {
    uint8_t typeBytes[4];
    int typeLen = require_device_type_bytes(client, deviceType, typeBytes);
    if (typeLen < 0) return -1;

    uint8_t payload[10];
    payload[0] = 0x01;
    memcpy(payload + 1, typeBytes, (size_t)typeLen);
    payload[1 + typeLen]     = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;
    payload[1 + typeLen + 2] = (value >> 8) & 0xFF;
    payload[1 + typeLen + 3] = value & 0xFF;

    return exchange_discard(client, CMD_WRITE_REGISTER, payload,
                            (size_t)(1 + typeLen + 2 + 2));
}

/* ============================================================================
 * 32-bit register access
 *
 * A 32-bit element (DR/DD/DF, DWM/DWX/DWY ...) occupies two consecutive 16-bit
 * words. Verified on a real M PLC against Binary_Protocol.pdf cmd 46/47:
 *
 *   - NUM counts ELEMENTS of the named type, not 16-bit words. One DR element
 *     is already 32 bits, so a single-element access must send NUM = 0x01.
 *     Sending NUM = 0x02 makes the PLC consume 8 data bytes and swallow the
 *     trailing CRC / 0x55 0xAA into the following registers.
 *   - The PLC always puts the HIGHER-ADDRESS word on the wire first, in both
 *     directions: the first data word of a write lands in R(n+1), and the
 *     first data word of a read reply comes from R(n+1).
 *     Hence DR<name> = { R(n) = low word, R(n+1) = high word } and the wire
 *     order is [high, low] - the same big-endian order the ASCII protocol
 *     uses for its 8 hex digits.
 * ========================================================================== */

int plc_proto_read_register_32(PlcClient* client, uint32_t deviceType,
                               uint16_t address, uint32_t* value) {
    uint8_t typeBytes[4];
    int typeLen = require_device_type_bytes(client, deviceType, typeBytes);
    if (typeLen < 0) return -1;

    uint8_t payload[8];
    payload[0] = 0x01;                       /* one 32-bit element */
    memcpy(payload + 1, typeBytes, (size_t)typeLen);
    payload[1 + typeLen]     = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;

    uint8_t* data = NULL;
    size_t dataLen = 0;
    if (exchange(client, CMD_READ_REGISTER, payload,
                 (size_t)(1 + typeLen + 2), 1024, &data, &dataLen) != 0) {
        return -1;
    }
    if (dataLen >= 4) {
        /* Reply is high word first: data[0..1] = high, data[2..3] = low. */
        uint16_t highWord = (uint16_t)((data[0] << 8) | data[1]);
        uint16_t lowWord  = (uint16_t)((data[2] << 8) | data[3]);
        *value = ((uint32_t)highWord << 16) | lowWord;
    }
    if (data) free(data);
    return 0;
}

int plc_proto_write_register_32(PlcClient* client, uint32_t deviceType,
                                uint16_t address, uint32_t value) {
    uint8_t typeBytes[4];
    int typeLen = require_device_type_bytes(client, deviceType, typeBytes);
    if (typeLen < 0) return -1;

    uint16_t lowWord  = (uint16_t)(value & 0xFFFF);
    uint16_t highWord = (uint16_t)((value >> 16) & 0xFFFF);

    uint8_t payload[14];
    payload[0] = 0x01;                       /* one 32-bit element */
    memcpy(payload + 1, typeBytes, (size_t)typeLen);
    payload[1 + typeLen]     = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;
    /* HIGH word goes on the wire first. */
    payload[1 + typeLen + 2] = (highWord >> 8) & 0xFF;
    payload[1 + typeLen + 3] = highWord & 0xFF;
    payload[1 + typeLen + 4] = (lowWord >> 8) & 0xFF;
    payload[1 + typeLen + 5] = lowWord & 0xFF;

    return exchange_discard(client, CMD_WRITE_REGISTER, payload,
                            (size_t)(1 + typeLen + 2 + 4));
}

/* ============================================================================
 * Batch register access
 * ========================================================================== */

int plc_proto_read_registers(PlcClient* client, uint32_t deviceType,
                             uint16_t startAddress, uint16_t count,
                             uint16_t* values) {
    uint8_t typeBytes[4];
    int typeLen = require_device_type_bytes(client, deviceType, typeBytes);
    if (typeLen < 0) return -1;

    uint8_t payload[8];
    payload[0] = (uint8_t)count;
    memcpy(payload + 1, typeBytes, (size_t)typeLen);
    payload[1 + typeLen]     = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;

    uint8_t* data = NULL;
    size_t dataLen = 0;
    if (exchange(client, CMD_READ_REGISTER, payload,
                 (size_t)(1 + typeLen + 2), 4096, &data, &dataLen) != 0) {
        return -1;
    }
    for (uint16_t i = 0; i < count && (i * 2 + 1) < (int)dataLen; i++) {
        values[i] = (uint16_t)((data[i * 2] << 8) | data[i * 2 + 1]);
    }
    if (data) free(data);
    return 0;
}

int plc_proto_write_registers(PlcClient* client, uint32_t deviceType,
                              uint16_t startAddress, uint16_t count,
                              const uint16_t* values) {
    uint8_t typeBytes[4];
    int typeLen = require_device_type_bytes(client, deviceType, typeBytes);
    if (typeLen < 0) return -1;

    size_t payloadLen = (size_t)(1 + typeLen + 2) + (size_t)count * 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;

    payload[0] = (uint8_t)count;
    memcpy(payload + 1, typeBytes, (size_t)typeLen);
    payload[1 + typeLen]     = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;
    for (uint16_t i = 0; i < count; i++) {
        payload[1 + typeLen + 2 + i * 2]     = (values[i] >> 8) & 0xFF;
        payload[1 + typeLen + 2 + i * 2 + 1] = values[i] & 0xFF;
    }

    int rc = exchange_discard(client, CMD_WRITE_REGISTER, payload, payloadLen);
    free(payload);
    return rc;
}

/* A batch of 32-bit values is requested as `count` ELEMENTS in one frame; the
 * PLC replies with 4 bytes per element, high word first within each element. */
int plc_proto_read_registers_32(PlcClient* client, uint32_t deviceType,
                                uint16_t startAddress, uint16_t count,
                                uint32_t* values) {
    uint8_t typeBytes[4];
    int typeLen = require_device_type_bytes(client, deviceType, typeBytes);
    if (typeLen < 0) return -1;

    uint8_t payload[8];
    payload[0] = (uint8_t)count;              /* element count, not words */
    memcpy(payload + 1, typeBytes, (size_t)typeLen);
    payload[1 + typeLen]     = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;

    uint8_t* data = NULL;
    size_t dataLen = 0;
    if (exchange(client, CMD_READ_REGISTER, payload,
                 (size_t)(1 + typeLen + 2), 8192, &data, &dataLen) != 0) {
        return -1;
    }
    for (uint16_t i = 0; i < count && (i * 4 + 3) < (int)dataLen; i++) {
        uint16_t highReg = (uint16_t)((data[i * 4]     << 8) | data[i * 4 + 1]);
        uint16_t lowReg  = (uint16_t)((data[i * 4 + 2] << 8) | data[i * 4 + 3]);
        values[i] = ((uint32_t)highReg << 16) | lowReg;
    }
    if (data) free(data);
    return 0;
}

int plc_proto_write_registers_32(PlcClient* client, uint32_t deviceType,
                                 uint16_t startAddress, uint16_t count,
                                 const uint32_t* values) {
    uint8_t typeBytes[4];
    int typeLen = require_device_type_bytes(client, deviceType, typeBytes);
    if (typeLen < 0) return -1;

    size_t payloadLen = (size_t)(1 + typeLen + 2) + (size_t)count * 4;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;

    payload[0] = (uint8_t)count;              /* element count, not words */
    memcpy(payload + 1, typeBytes, (size_t)typeLen);
    payload[1 + typeLen]     = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;
    for (uint16_t i = 0; i < count; i++) {
        uint16_t lowReg  = (uint16_t)(values[i] & 0xFFFF);
        uint16_t highReg = (uint16_t)((values[i] >> 16) & 0xFFFF);
        /* HIGH word first, matching the single-element write. */
        payload[1 + typeLen + 2 + i * 4]     = (highReg >> 8) & 0xFF;
        payload[1 + typeLen + 2 + i * 4 + 1] = highReg & 0xFF;
        payload[1 + typeLen + 2 + i * 4 + 2] = (lowReg >> 8) & 0xFF;
        payload[1 + typeLen + 2 + i * 4 + 3] = lowReg & 0xFF;
    }

    int rc = exchange_discard(client, CMD_WRITE_REGISTER, payload, payloadLen);
    free(payload);
    return rc;
}

/* ============================================================================
 * Discrete (bit) access
 * ========================================================================== */

int plc_proto_read_discrete(PlcClient* client, uint8_t deviceType,
                            uint16_t startAddress, uint16_t count,
                            uint8_t* values) {
    uint8_t payload[4];
    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;

    uint8_t* data = NULL;
    size_t dataLen = 0;
    if (exchange(client, CMD_READ_DISCRETE, payload, 4, 1024,
                 &data, &dataLen) != 0) {
        return -1;
    }
    for (uint16_t i = 0; i < count && i < (int)dataLen; i++) {
        values[i] = data[i];
    }
    if (data) free(data);
    return 0;
}

int plc_proto_write_discrete(PlcClient* client, uint8_t deviceType,
                             uint16_t startAddress, uint16_t count,
                             const uint8_t* values) {
    size_t payloadLen = 4 + count;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;

    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;
    memcpy(payload + 4, values, count);

    int rc = exchange_discard(client, CMD_WRITE_DISCRETE, payload, payloadLen);
    free(payload);
    return rc;
}

/* ============================================================================
 * PLC control
 * ========================================================================== */

int plc_proto_get_system_status(PlcClient* client, PlcSystemStatus* status) {
    uint8_t* data = NULL;
    size_t dataLen = 0;
    if (exchange(client, CMD_SYSTEM_STATUS, NULL, 0, 256,
                 &data, &dataLen) != 0) {
        return -1;
    }
    if (dataLen < 3) {
        if (data) free(data);
        return -1;
    }
    uint8_t status1 = data[0];
    status->isRunning         = (status1 >> 0) & 0x01;
    status->batteryLow        = (status1 >> 1) & 0x01;
    status->checksumError     = (status1 >> 2) & 0x01;
    status->memoryCardPresent = (status1 >> 3) & 0x01;
    status->watchdogTimeout   = (status1 >> 4) & 0x01;
    status->idSet             = (status1 >> 5) & 0x01;
    status->emergencyStop     = (status1 >> 6) & 0x01;
    status->reserved          = (status1 >> 7) & 0x01;
    if (data) free(data);
    return 0;
}

int plc_proto_set_run_stop(PlcClient* client, uint8_t run) {
    uint8_t payload[1];
    payload[0] = run ? 0x01 : 0x00;
    return exchange_discard(client, CMD_RUN_STOP, payload, 1);
}

int plc_proto_control_discrete(PlcClient* client, uint8_t deviceType,
                               uint16_t address, uint8_t action) {
    uint8_t payload[4];
    payload[0] = action;
    payload[1] = deviceType;
    payload[2] = (address >> 8) & 0xFF;
    payload[3] = address & 0xFF;
    return exchange_discard(client, CMD_SINGLE_DISCRETE, payload, 4);
}

int plc_proto_read_enable_status(PlcClient* client, uint8_t deviceType,
                                 uint16_t startAddress, uint16_t count,
                                 uint8_t* enabled) {
    uint8_t payload[4];
    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;

    uint8_t* data = NULL;
    size_t dataLen = 0;
    if (exchange(client, CMD_READ_ENABLE, payload, 4, 1024,
                 &data, &dataLen) != 0) {
        return -1;
    }
    /* A zero byte means "enabled". */
    for (uint16_t i = 0; i < count && i < (int)dataLen; i++) {
        enabled[i] = (data[i] == 0x00) ? 1 : 0;
    }
    if (data) free(data);
    return 0;
}

int plc_proto_loopback(PlcClient* client, const uint8_t* testData,
                       size_t dataLen, uint8_t* response,
                       size_t* responseLen) {
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, CMD_LOOPBACK,
                                     testData, dataLen, &frame);
    if (frameLen < 0) {
        plc_set_error(client, -1, "Binary: failed to build loopback query");
        return -1;
    }
    plc_transport_flush(client);
    if (plc_transport_send(client, frame, (size_t)frameLen) != frameLen) {
        free(frame);
        plc_set_error(client, -1, "Binary: send failed");
        return -1;
    }
    free(frame);

    uint8_t* recvBuffer = NULL;
    size_t received = 0;
    if (receive_frame(client, 1024, &recvBuffer, &received) != 0) {
        return -1;
    }

    /* 4E is the only command whose payload has no error byte:
     *   payload = station(1) + command(1) + echoed data
     * so the echoed data starts at offset 4 + 2 and its length is len - 2. */
    uint16_t respPayloadLen = (uint16_t)((recvBuffer[2] << 8) | recvBuffer[3]);
    if (respPayloadLen < 2) {
        free(recvBuffer);
        plc_set_error(client, -1, "Binary: malformed loopback response");
        return -1;
    }

    size_t echoedLen = (size_t)(respPayloadLen - 2);
    size_t copyLen = (echoedLen < dataLen) ? echoedLen : dataLen;
    memcpy(response, recvBuffer + 6, copyLen);
    *responseLen = copyLen;

    int match = (copyLen == dataLen &&
                 memcmp(testData, response, copyLen) == 0);
    free(recvBuffer);

    if (!match) {
        plc_set_error(client, -1, "Binary: loopback data mismatch");
        return -1;
    }
    return 0;
}

/* ============================================================================
 * Random mixed access
 * ========================================================================== */

int plc_proto_random_read(PlcClient* client, const RandomReadItem* items,
                          uint16_t count, RandomReadResult* results) {
    size_t payloadLen = 1;
    for (uint16_t i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        if (typeLen < 0) {
            plc_set_error(client, -1, "Unknown device type in random read");
            return -1;
        }
        payloadLen += (size_t)typeLen + 2;
    }

    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;

    size_t pos = 0;
    payload[pos++] = (uint8_t)count;
    for (uint16_t i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        memcpy(payload + pos, typeBytes, (size_t)typeLen);
        pos += (size_t)typeLen;
        payload[pos++] = (items[i].address >> 8) & 0xFF;
        payload[pos++] = items[i].address & 0xFF;
    }

    uint8_t* data = NULL;
    size_t dataLen = 0;
    int rc = exchange(client, CMD_RANDOM_READ, payload, payloadLen, 4096,
                      &data, &dataLen);
    free(payload);
    if (rc != 0) {
        return -1;
    }

    size_t dataPos = 0;
    for (uint16_t i = 0; i < count && dataPos < dataLen; i++) {
        int dataSize = plc_device_data_size(items[i].deviceType,
                                            items[i].isBit);
        if (dataPos + (size_t)dataSize <= dataLen) {
            results[i].success = 1;
            results[i].errorCode = 0;
            if (items[i].isBit) {
                results[i].value = data[dataPos];
            } else if (dataSize == 2) {
                results[i].value = (uint32_t)((data[dataPos] << 8) |
                                              data[dataPos + 1]);
            } else if (dataSize == 4) {
                /* 32-bit element: high word first on the wire. */
                uint16_t highWord = (uint16_t)((data[dataPos]     << 8) |
                                               data[dataPos + 1]);
                uint16_t lowWord  = (uint16_t)((data[dataPos + 2] << 8) |
                                               data[dataPos + 3]);
                results[i].value = ((uint32_t)highWord << 16) | lowWord;
            }
            dataPos += (size_t)dataSize;
        } else {
            results[i].success = 0;
            results[i].errorCode = 0xFF;
            results[i].value = 0;
        }
    }
    if (data) free(data);
    return 0;
}

int plc_proto_random_write(PlcClient* client, const RandomWriteItem* items,
                           uint16_t count) {
    size_t payloadLen = 1;
    for (uint16_t i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        if (typeLen < 0) {
            plc_set_error(client, -1, "Unknown device type in random write");
            return -1;
        }
        int dataSize = plc_device_data_size(items[i].deviceType,
                                            items[i].isBit);
        payloadLen += (size_t)typeLen + 2 + (size_t)dataSize;
    }

    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;

    size_t pos = 0;
    payload[pos++] = (uint8_t)count;
    for (uint16_t i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        int dataSize = plc_device_data_size(items[i].deviceType,
                                            items[i].isBit);
        memcpy(payload + pos, typeBytes, (size_t)typeLen);
        pos += (size_t)typeLen;
        payload[pos++] = (items[i].address >> 8) & 0xFF;
        payload[pos++] = items[i].address & 0xFF;
        if (items[i].isBit) {
            payload[pos++] = items[i].value ? 0x01 : 0x00;
        } else if (dataSize == 2) {
            uint16_t val = (uint16_t)items[i].value;
            payload[pos++] = (val >> 8) & 0xFF;
            payload[pos++] = val & 0xFF;
        } else if (dataSize == 4) {
            uint16_t lowWord  = (uint16_t)(items[i].value & 0xFFFF);
            uint16_t highWord = (uint16_t)((items[i].value >> 16) & 0xFFFF);
            /* HIGH word first, matching cmd 46/47. */
            payload[pos++] = (highWord >> 8) & 0xFF;
            payload[pos++] = highWord & 0xFF;
            payload[pos++] = (lowWord >> 8) & 0xFF;
            payload[pos++] = lowWord & 0xFF;
        }
    }

    int rc = exchange_discard(client, CMD_RANDOM_WRITE, payload, payloadLen);
    free(payload);
    return rc;
}

#endif /* FATEK_BUILD_BINARY */
