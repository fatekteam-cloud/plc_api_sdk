#include "plc_client.h"
#include "tcp_transport.h"
#include "serial_transport.h"
#include "address_parser.h"

/* ASCII protocol headers */
#include "fatek_ascii_protocol.h"
#include "fatek_ascii_address_parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* ============================================================================
 * PlcClient structure — protocol field added
 * ========================================================================== */

struct PlcClient {
    TcpConnection conn;
    SerialConnection serial;
    ExtendedConnectionParams params;
    int lastError;
    char errorString[256];
    int isConnected;
    int isSerial;
    ProtocolType protocol;          /* BINARY (default) or ASCII */
    CRITICAL_SECTION mutex;

    ConnectionCallback connectionCallback;
    ErrorCallback errorCallback;
    void* callbackUserData;
};

/* ============================================================================
 * Existing helpers
 * ========================================================================== */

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

static int get_device_data_size(uint32_t deviceType, uint8_t isBit) {
    if (isBit) return 1;
    switch (deviceType) {
        case 0x4444: case 0x4452: case 0x4446:
        case 0x445758: case 0x445759: case 0x44574D:
        case 0x445753: case 0x445754: case 0x445743:
        case 0x445254: case 0x445243:
            return 4;
        case 0x44: case 0x52: case 0x46:
        case 0x5758: case 0x5759: case 0x574D:
        case 0x5753: case 0x5754: case 0x5743:
        case 0x5254: case 0x5243:
            return 2;
        default:
            return -1;
    }
}

/* ============================================================================
 * Transport layer
 * ========================================================================== */

static int transport_send(PlcClient* client, const uint8_t* data, size_t len) {
    if (client->isSerial) {
        return serial_send(&client->serial, data, len);
    } else {
        return tcp_send(&client->conn, data, len);
    }
}

static int transport_receive(PlcClient* client, uint8_t* buffer, size_t bufferSize,
                             size_t* received) {
    if (client->isSerial) {
        return serial_receive(&client->serial, buffer, bufferSize, received);
    } else {
        return tcp_receive(&client->conn, buffer, bufferSize, received);
    }
}

/* ============================================================================
 * ASCII PROTOCOL HELPERS
 *
 * All helpers are "_nolock" — the caller must already hold client->mutex.
 * ========================================================================== */

static uint8_t ascii_error_to_binary(char asciiErr) {
    switch (asciiErr) {
        case '0': return ERR_NO_ERROR;
        case '2': return ERR_ILLEGAL_VALUE;
        case '4': return ERR_ILLEGAL_FORMAT;
        case '5': return ERR_CHECKSUM_ERROR;
        case '6': return ERR_ID_MISMATCH;
        case '7': return ERR_SYNTAX_ERROR;
        case '9': return ERR_FUNCTION_NOT_SUPPORTED;
        case 'A': case 'a': return ERR_ILLEGAL_ADDRESS;
        default:  return ERR_ILLEGAL_FORMAT;
    }
}

static int ascii_command_to_string(uint8_t cmd, char out[3]) {
    static const char hex[] = "0123456789ABCDEF";
    out[0] = hex[(cmd >> 4) & 0x0F];
    out[1] = hex[cmd & 0x0F];
    out[2] = '\0';
    return 0;
}

static int ascii_send_and_receive_nolock(PlcClient* client,
                                         uint8_t command,
                                         const char* dataStr,
                                         char** outData,
                                         size_t* outDataLen) {
    if (outData) *outData = NULL;
    if (outDataLen) *outDataLen = 0;

    char cmdStr[3];
    ascii_command_to_string(command, cmdStr);

    uint8_t* frame = NULL;
    size_t frameLen = 0;
    if (fatek_ascii_build_query(client->params.stationId, cmdStr, dataStr,
                                &frame, &frameLen) != 0) {
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: failed to build query");
        return -1;
    }

    if (transport_send(client, frame, frameLen) != (int)frameLen) {
        free(frame);
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: send failed");
        return -1;
    }
    free(frame);

    uint8_t response[2048];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: receive failed");
        return -1;
    }

    uint8_t respStation = 0;
    char    respCmd[3] = {0};
    char    respErr = '?';
    char*   respData = NULL;
    size_t  respDataLen = 0;

    if (fatek_ascii_parse_response(response, received,
                                   &respStation, respCmd, &respErr,
                                   &respData, &respDataLen) != 0) {
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: failed to parse response");
        return -1;
    }

    uint8_t binaryErr = ascii_error_to_binary(respErr);

    if (binaryErr != ERR_NO_ERROR) {
        client->lastError = binaryErr;
        strcpy(client->errorString, fatek_error_string(binaryErr));
        if (respData) free(respData);
        return -1;
    }

    if (outData) *outData = respData;
    else if (respData) free(respData);

    if (outDataLen) *outDataLen = respDataLen;

    return 0;
}

static int ascii_format_address(uint32_t deviceType, uint16_t address,
                                int isBit, char out[16]) {
    return fatek_ascii_format_address(out, 16, deviceType, address, isBit);
}

/* -------------------- Single 16-bit register read -------------------- */
static int ascii_read_register_nolock(PlcClient* client,
                                      uint32_t deviceType,
                                      uint16_t address,
                                      uint16_t* value) {
    if (!value) return -1;

    char addrStr[16];
    if (ascii_format_address(deviceType, address, 0, addrStr) != 0) {
        client->lastError = -1;
        strcpy(client->errorString,
               "Address not representable in ASCII protocol "
               "(check device prefix and range)");
        return -1;
    }

    char dataStr[32];
    snprintf(dataStr, sizeof(dataStr), "01%s", addrStr);

    char* respData = NULL;
    size_t respDataLen = 0;

    if (ascii_send_and_receive_nolock(client, 0x46, dataStr,
                                      &respData, &respDataLen) != 0) {
        return -1;
    }

    if (!respData || respDataLen < 4) {
        if (respData) free(respData);
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: short register response");
        return -1;
    }

    unsigned int parsed = 0;
    if (sscanf(respData, "%4x", &parsed) != 1) {
        free(respData);
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: bad register response");
        return -1;
    }
    *value = (uint16_t)parsed;
    free(respData);
    return 0;
}

/* -------------------- Single 16-bit register write ------------------- */
static int ascii_write_register_nolock(PlcClient* client,
                                       uint32_t deviceType,
                                       uint16_t address,
                                       uint16_t value) {
    char addrStr[16];
    if (ascii_format_address(deviceType, address, 0, addrStr) != 0) {
        client->lastError = -1;
        strcpy(client->errorString,
               "Address not representable in ASCII protocol "
               "(check device prefix and range)");
        return -1;
    }

    char dataStr[32];
    snprintf(dataStr, sizeof(dataStr), "01%s%04X", addrStr, value);

    char* respData = NULL;
    size_t respDataLen = 0;

    if (ascii_send_and_receive_nolock(client, 0x47, dataStr,
                                      &respData, &respDataLen) != 0) {
        return -1;
    }

    if (respData) free(respData);
    return 0;
}

/* ------------------------------------------------------------------------
 * Read a single 32-bit register via ASCII protocol.
 *
 * The FATEK FBs ASCII protocol transmits 32-bit register values with the
 * HIGH word FIRST, LOW word SECOND — this was verified empirically against
 * a real FBs PLC. This is the OPPOSITE of the M-series binary protocol
 * which uses LOW-word-first. Do not "fix" this to match the binary side.
 * ---------------------------------------------------------------------- */
static int ascii_read_register_32_nolock(PlcClient* client,
                                         uint32_t deviceType,
                                         uint16_t address,
                                         uint32_t* value) {
    if (!value) return -1;

    char addrStr[16];
    if (ascii_format_address(deviceType, address, 0, addrStr) != 0) {
        client->lastError = -1;
        strcpy(client->errorString,
               "Address not representable in ASCII protocol "
               "(check device prefix and range)");
        return -1;
    }

    /* NUM=02 means "read 2 x 16-bit words" which forms one 32-bit value */
    char dataStr[32];
    snprintf(dataStr, sizeof(dataStr), "02%s", addrStr);

    char* respData = NULL;
    size_t respDataLen = 0;

    if (ascii_send_and_receive_nolock(client, 0x46, dataStr,
                                      &respData, &respDataLen) != 0) {
        return -1;
    }

    if (!respData || respDataLen < 8) {
        if (respData) free(respData);
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: short 32-bit register response");
        return -1;
    }

    unsigned int highWord = 0, lowWord = 0;
    char tmp[9];
    memcpy(tmp, respData, 8);
    tmp[8] = '\0';

    /* HIGH word first (chars 0-3), LOW word second (chars 4-7) */
    if (sscanf(tmp, "%4x", &highWord) != 1) {
        free(respData);
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: bad 32-bit high word");
        return -1;
    }
    if (sscanf(tmp + 4, "%4x", &lowWord) != 1) {
        free(respData);
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: bad 32-bit low word");
        return -1;
    }
    *value = ((uint32_t)highWord << 16) | (uint32_t)lowWord;
    free(respData);
    return 0;
}

/* ------------------------------------------------------------------------
 * Write a single 32-bit register via ASCII protocol.
 * Send HIGH word FIRST, LOW word SECOND (matches read behavior).
 * ---------------------------------------------------------------------- */
static int ascii_write_register_32_nolock(PlcClient* client,
                                          uint32_t deviceType,
                                          uint16_t address,
                                          uint32_t value) {
    char addrStr[16];
    if (ascii_format_address(deviceType, address, 0, addrStr) != 0) {
        client->lastError = -1;
        strcpy(client->errorString,
               "Address not representable in ASCII protocol "
               "(check device prefix and range)");
        return -1;
    }

    uint16_t lowWord  = (uint16_t)(value & 0xFFFF);
    uint16_t highWord = (uint16_t)((value >> 16) & 0xFFFF);

    /* NUM=02, address, HIGH word (4 hex), LOW word (4 hex) */
    char dataStr[40];
    snprintf(dataStr, sizeof(dataStr), "02%s%04X%04X",
             addrStr, highWord, lowWord);

    char* respData = NULL;
    size_t respDataLen = 0;

    if (ascii_send_and_receive_nolock(client, 0x47, dataStr,
                                      &respData, &respDataLen) != 0) {
        return -1;
    }
    if (respData) free(respData);
    return 0;
}

/* -------------------- Batch 16-bit register read --------------------- */
static int ascii_read_registers_batch_nolock(PlcClient* client,
                                             uint32_t deviceType,
                                             uint16_t startAddress,
                                             uint16_t count,
                                             uint16_t* values) {
    if (!values || count == 0) return -1;

    char addrStr[16];
    if (ascii_format_address(deviceType, startAddress, 0, addrStr) != 0) {
        client->lastError = -1;
        strcpy(client->errorString,
               "Address not representable in ASCII protocol "
               "(check device prefix and range)");
        return -1;
    }

    uint8_t nByte = (count == 256) ? 0x00 : (uint8_t)count;
    char dataStr[32];
    snprintf(dataStr, sizeof(dataStr), "%02X%s", (unsigned)nByte, addrStr);

    char* respData = NULL;
    size_t respDataLen = 0;

    if (ascii_send_and_receive_nolock(client, 0x46, dataStr,
                                      &respData, &respDataLen) != 0) {
        return -1;
    }

    if (!respData || respDataLen < (size_t)(count * 4)) {
        if (respData) free(respData);
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: short batch read response");
        return -1;
    }

    for (uint16_t i = 0; i < count; i++) {
        unsigned int parsed = 0;
        char tmp[5];
        memcpy(tmp, respData + (i * 4), 4);
        tmp[4] = '\0';
        if (sscanf(tmp, "%4x", &parsed) != 1) {
            free(respData);
            client->lastError = -1;
            strcpy(client->errorString, "ASCII: bad batch read value");
            return -1;
        }
        values[i] = (uint16_t)parsed;
    }

    free(respData);
    return 0;
}

/* -------------------- Batch 16-bit register write -------------------- */
static int ascii_write_registers_batch_nolock(PlcClient* client,
                                              uint32_t deviceType,
                                              uint16_t startAddress,
                                              uint16_t count,
                                              const uint16_t* values) {
    if (!values || count == 0) return -1;

    char addrStr[16];
    if (ascii_format_address(deviceType, startAddress, 0, addrStr) != 0) {
        client->lastError = -1;
        strcpy(client->errorString,
               "Address not representable in ASCII protocol "
               "(check device prefix and range)");
        return -1;
    }

    size_t dataLen = 2 + strlen(addrStr) + (size_t)count * 4;
    char* dataStr = (char*)malloc(dataLen + 1);
    if (!dataStr) {
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: out of memory");
        return -1;
    }

    uint8_t nByte = (count == 256) ? 0x00 : (uint8_t)count;
    int pos = snprintf(dataStr, dataLen + 1, "%02X%s", (unsigned)nByte, addrStr);
    for (uint16_t i = 0; i < count; i++) {
        pos += snprintf(dataStr + pos, dataLen + 1 - pos, "%04X", values[i]);
    }

    char* respData = NULL;
    size_t respDataLen = 0;

    int result = ascii_send_and_receive_nolock(client, 0x47, dataStr,
                                               &respData, &respDataLen);
    free(dataStr);
    if (respData) free(respData);
    return result;
}

/* -------------------- Batch discrete read --------------------------- */
static int ascii_read_discrete_batch_nolock(PlcClient* client,
                                            uint8_t deviceType,
                                            uint16_t startAddress,
                                            uint16_t count,
                                            uint8_t* values) {
    if (!values || count == 0) return -1;

    char addrStr[16];
    if (ascii_format_address(deviceType, startAddress, 1, addrStr) != 0) {
        client->lastError = -1;
        strcpy(client->errorString,
               "Address not representable in ASCII protocol "
               "(check device prefix and range)");
        return -1;
    }

    uint8_t nByte = (count == 256) ? 0x00 : (uint8_t)count;
    char dataStr[32];
    snprintf(dataStr, sizeof(dataStr), "%02X%s", (unsigned)nByte, addrStr);

    char* respData = NULL;
    size_t respDataLen = 0;

    if (ascii_send_and_receive_nolock(client, 0x44, dataStr,
                                      &respData, &respDataLen) != 0) {
        return -1;
    }

    if (!respData || respDataLen < count) {
        if (respData) free(respData);
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: short discrete read response");
        return -1;
    }

    for (uint16_t i = 0; i < count; i++) {
        values[i] = (respData[i] == '1') ? 1 : 0;
    }
    free(respData);
    return 0;
}

/* -------------------- Batch discrete write -------------------------- */
static int ascii_write_discrete_batch_nolock(PlcClient* client,
                                             uint8_t deviceType,
                                             uint16_t startAddress,
                                             uint16_t count,
                                             const uint8_t* values) {
    if (!values || count == 0) return -1;

    char addrStr[16];
    if (ascii_format_address(deviceType, startAddress, 1, addrStr) != 0) {
        client->lastError = -1;
        strcpy(client->errorString,
               "Address not representable in ASCII protocol "
               "(check device prefix and range)");
        return -1;
    }

    size_t dataLen = 2 + strlen(addrStr) + count;
    char* dataStr = (char*)malloc(dataLen + 1);
    if (!dataStr) {
        client->lastError = -1;
        strcpy(client->errorString, "ASCII: out of memory");
        return -1;
    }

    uint8_t nByte = (count == 256) ? 0x00 : (uint8_t)count;
    int pos = snprintf(dataStr, dataLen + 1, "%02X%s", (unsigned)nByte, addrStr);
    for (uint16_t i = 0; i < count; i++) {
        dataStr[pos++] = values[i] ? '1' : '0';
    }
    dataStr[pos] = '\0';

    char* respData = NULL;
    size_t respDataLen = 0;

    int result = ascii_send_and_receive_nolock(client, 0x45, dataStr,
                                               &respData, &respDataLen);
    free(dataStr);
    if (respData) free(respData);
    return result;
}

/* ============================================================================
 * Existing binary _nolock functions
 * ========================================================================== */

static int plc_client_read_register_32_nolock(PlcClient* client, uint32_t deviceType,
                                                uint16_t address, uint32_t* value) {
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        return -1;
    }

    size_t payloadLen = 1 + typeLen + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;

    payload[0] = 0x02;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_READ_REGISTER,
                                      payload, payloadLen, &frame);
    free(payload);
    if (frameLen < 0) return -1;

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        return -1;
    }
    free(frame);

    uint8_t response[1024];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) return -1;

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) return -1;

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        return -1;
    }

    if (dataLen >= 4) {
        uint16_t lowWord = (data[0] << 8) | data[1];
        uint16_t highWord = (data[2] << 8) | data[3];
        *value = ((uint32_t)highWord << 16) | lowWord;
    }

    if (data) free(data);
    return 0;
}

static int plc_client_write_register_32_nolock(PlcClient* client, uint32_t deviceType,
                                                 uint16_t address, uint32_t value) {
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        return -1;
    }

    uint16_t lowWord = value & 0xFFFF;
    uint16_t highWord = (value >> 16) & 0xFFFF;

    size_t payloadLen = 1 + typeLen + 2 + 4;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;

    payload[0] = 0x02;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;
    payload[1 + typeLen + 2] = (lowWord >> 8) & 0xFF;
    payload[1 + typeLen + 3] = lowWord & 0xFF;
    payload[1 + typeLen + 4] = (highWord >> 8) & 0xFF;
    payload[1 + typeLen + 5] = highWord & 0xFF;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_WRITE_REGISTER,
                                      payload, payloadLen, &frame);
    free(payload);
    if (frameLen < 0) return -1;

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        return -1;
    }
    free(frame);

    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) return -1;

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) return -1;

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        return -1;
    }

    if (data) free(data);
    return 0;
}

static int plc_client_read_register_ex_nolock(PlcClient* client, uint32_t deviceType,
                                               uint16_t address, uint16_t* value) {
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        return -1;
    }

    size_t payloadLen = 1 + typeLen + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;

    payload[0] = 0x01;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_READ_REGISTER,
                                      payload, payloadLen, &frame);
    free(payload);
    if (frameLen < 0) return -1;

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        return -1;
    }
    free(frame);

    uint8_t response[1024];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) return -1;

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) return -1;

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        return -1;
    }

    if (dataLen >= 2) {
        *value = (data[0] << 8) | data[1];
    }

    if (data) free(data);
    return 0;
}

static int plc_client_write_register_ex_nolock(PlcClient* client, uint32_t deviceType,
                                                uint16_t address, uint16_t value) {
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        return -1;
    }

    size_t payloadLen = 1 + typeLen + 2 + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;

    payload[0] = 0x01;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;
    payload[1 + typeLen + 2] = (value >> 8) & 0xFF;
    payload[1 + typeLen + 3] = value & 0xFF;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_WRITE_REGISTER,
                                      payload, payloadLen, &frame);
    free(payload);
    if (frameLen < 0) return -1;

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        return -1;
    }
    free(frame);

    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) return -1;

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) return -1;

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        return -1;
    }

    if (data) free(data);
    return 0;
}

/* ============================================================================
 * Client Lifecycle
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
        client->protocol = PROTOCOL_BINARY;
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
 * Protocol Selection
 * ========================================================================== */

int plc_client_set_protocol(PlcClient* client, ProtocolType protocol) {
    if (!client) return -1;
    if (protocol != PROTOCOL_BINARY && protocol != PROTOCOL_ASCII) return -1;

    EnterCriticalSection(&client->mutex);
    client->protocol = protocol;
    LeaveCriticalSection(&client->mutex);
    return 0;
}

ProtocolType plc_client_get_protocol(PlcClient* client) {
    if (!client) return PROTOCOL_BINARY;
    EnterCriticalSection(&client->mutex);
    ProtocolType p = client->protocol;
    LeaveCriticalSection(&client->mutex);
    return p;
}

const char* plc_client_protocol_name(ProtocolType protocol) {
    switch (protocol) {
        case PROTOCOL_BINARY: return "Binary (M Series)";
        case PROTOCOL_ASCII:  return "ASCII (FBs Series)";
        default:              return "Unknown";
    }
}

/* ============================================================================
 * Connect (legacy) — uses current client->protocol
 * ========================================================================== */

int plc_client_connect(PlcClient* client, const ConnectionParams* params) {
    if (!client || !params) return -1;

    EnterCriticalSection(&client->mutex);

    client->params.type = CONNECTION_ETHERNET;
    client->params.timeoutMs = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId = params->stationId;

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

    client->lastError = -1;
    strcpy(client->errorString, "Connection failed");

    if (client->connectionCallback) {
        client->connectionCallback(0, "Connection failed",
                                    client->callbackUserData);
    }
    LeaveCriticalSection(&client->mutex);
    return -1;
}

/* ============================================================================
 * ConnectEx — uses params->protocol IF valid, else current
 * ========================================================================== */

int plc_client_connect_ex(PlcClient* client, const ExtendedConnectionParams* params) {
    if (!client || !params) return -1;

    EnterCriticalSection(&client->mutex);

    if (params->protocol == PROTOCOL_BINARY || params->protocol == PROTOCOL_ASCII) {
        client->protocol = params->protocol;
    }

    client->params.type = params->type;
    client->params.timeoutMs = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId = params->stationId;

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

    client->lastError = -1;
    strcpy(client->errorString, "Connection failed");

    if (client->connectionCallback) {
        client->connectionCallback(0, "Connection failed",
                                    client->callbackUserData);
    }
    LeaveCriticalSection(&client->mutex);
    return -1;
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
 * Extended Register Operations (16-bit)
 * ========================================================================== */

int plc_client_read_register_ex(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint16_t* value) {
    if (!client || !value) return -1;

    if (get_device_data_size(deviceType, 0) == 4) {
        client->lastError = -1;
        strcpy(client->errorString, "32-bit device type requires read_register_32");
        return -1;
    }

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result;
    if (client->protocol == PROTOCOL_ASCII) {
        result = ascii_read_register_nolock(client, deviceType, address, value);
    } else {
        result = plc_client_read_register_ex_nolock(client, deviceType, address, value);
    }

    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_register_ex(PlcClient* client, uint32_t deviceType,
                                  uint16_t address, uint16_t value) {
    if (!client) return -1;

    if (get_device_data_size(deviceType, 0) == 4) {
        client->lastError = -1;
        strcpy(client->errorString, "32-bit device type requires write_register_32");
        return -1;
    }

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result;
    if (client->protocol == PROTOCOL_ASCII) {
        result = ascii_write_register_nolock(client, deviceType, address, value);
    } else {
        result = plc_client_write_register_ex_nolock(client, deviceType, address, value);
    }

    LeaveCriticalSection(&client->mutex);
    return result;
}

/* ============================================================================
 * Extended Register Operations (32-bit)
 * ========================================================================== */

int plc_client_read_register_32(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint32_t* value) {
    if (!client || !value) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result;
    if (client->protocol == PROTOCOL_ASCII) {
        result = ascii_read_register_32_nolock(client, deviceType, address, value);
    } else {
        result = plc_client_read_register_32_nolock(client, deviceType, address, value);
    }

    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_register_32(PlcClient* client, uint32_t deviceType,
                                  uint16_t address, uint32_t value) {
    if (!client) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result;
    if (client->protocol == PROTOCOL_ASCII) {
        result = ascii_write_register_32_nolock(client, deviceType, address, value);
    } else {
        result = plc_client_write_register_32_nolock(client, deviceType, address, value);
    }

    LeaveCriticalSection(&client->mutex);
    return result;
}

/* ============================================================================
 * Batch Register Operations (16-bit)
 * ========================================================================== */

int plc_client_read_registers_ex(PlcClient* client, uint32_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint16_t* values) {
    if (!client || !values || count == 0 || count > 64) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result;

    if (client->protocol == PROTOCOL_ASCII) {
        result = ascii_read_registers_batch_nolock(client, deviceType,
                                                   startAddress, count, values);
        LeaveCriticalSection(&client->mutex);
        return result;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    size_t payloadLen = 1 + typeLen + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    payload[0] = (uint8_t)count;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_READ_REGISTER,
                                      payload, payloadLen, &frame);
    free(payload);

    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[4096];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    for (int i = 0; i < count && (i * 2 + 1) < (int)dataLen; i++) {
        values[i] = (data[i * 2] << 8) | data[i * 2 + 1];
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_write_registers_ex(PlcClient* client, uint32_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    const uint16_t* values) {
    if (!client || !values || count == 0 || count > 64) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result;

    if (client->protocol == PROTOCOL_ASCII) {
        result = ascii_write_registers_batch_nolock(client, deviceType,
                                                    startAddress, count, values);
        LeaveCriticalSection(&client->mutex);
        return result;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    size_t payloadLen = 1 + typeLen + 2 + (count * 2);
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    payload[0] = (uint8_t)count;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;

    for (int i = 0; i < count; i++) {
        payload[1 + typeLen + 2 + i * 2] = (values[i] >> 8) & 0xFF;
        payload[1 + typeLen + 2 + i * 2 + 1] = values[i] & 0xFF;
    }

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_WRITE_REGISTER,
                                      payload, payloadLen, &frame);
    free(payload);

    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

/* ============================================================================
 * Batch Register Operations (32-bit)
 * ========================================================================== */

int plc_client_read_registers_32(PlcClient* client, uint32_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint32_t* values) {
    if (!client || !values || count == 0 || count > 32) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (client->protocol == PROTOCOL_ASCII) {
        for (uint16_t i = 0; i < count; i++) {
            if (ascii_read_register_32_nolock(client, deviceType,
                                              startAddress + i,
                                              &values[i]) != 0) {
                LeaveCriticalSection(&client->mutex);
                return -1;
            }
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    size_t payloadLen = 1 + typeLen + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    payload[0] = (uint8_t)(count * 2);
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_READ_REGISTER,
                                      payload, payloadLen, &frame);
    free(payload);

    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[8192];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    for (int i = 0; i < count && (i * 4 + 3) < (int)dataLen; i++) {
        uint16_t lowReg = (data[i * 4]     << 8) | data[i * 4 + 1];
        uint16_t highReg = (data[i * 4 + 2] << 8) | data[i * 4 + 3];
        values[i] = ((uint32_t)highReg << 16) | lowReg;
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_write_registers_32(PlcClient* client, uint32_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    const uint32_t* values) {
    if (!client || !values || count == 0 || count > 32) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (client->protocol == PROTOCOL_ASCII) {
        for (uint16_t i = 0; i < count; i++) {
            if (ascii_write_register_32_nolock(client, deviceType,
                                               startAddress + i,
                                               values[i]) != 0) {
                LeaveCriticalSection(&client->mutex);
                return -1;
            }
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    size_t payloadLen = 1 + typeLen + 2 + (count * 4);
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    payload[0] = (uint8_t)(count * 2);
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;

    for (int i = 0; i < count; i++) {
        uint16_t lowReg = values[i] & 0xFFFF;
        uint16_t highReg = (values[i] >> 16) & 0xFFFF;

        payload[1 + typeLen + 2 + i * 4]     = (lowReg >> 8) & 0xFF;
        payload[1 + typeLen + 2 + i * 4 + 1] = lowReg & 0xFF;
        payload[1 + typeLen + 2 + i * 4 + 2] = (highReg >> 8) & 0xFF;
        payload[1 + typeLen + 2 + i * 4 + 3] = highReg & 0xFF;
    }

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_WRITE_REGISTER,
                                      payload, payloadLen, &frame);
    free(payload);

    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

/* ============================================================================
 * Legacy Register Operations (D only)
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
 * Discrete Operations
 * ========================================================================== */

int plc_client_read_discrete_single(PlcClient* client, uint8_t deviceType,
                                     uint16_t address, uint8_t* value) {
    return plc_client_read_discrete_batch(client, deviceType, address, 1, value);
}

int plc_client_write_discrete_single(PlcClient* client, uint8_t deviceType,
                                      uint16_t address, uint8_t value) {
    return plc_client_write_discrete_batch(client, deviceType, address, 1, &value);
}

int plc_client_read_discrete_batch(PlcClient* client, uint8_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    uint8_t* values) {
    if (!client || !values || count == 0 || count > 256) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result;

    if (client->protocol == PROTOCOL_ASCII) {
        result = ascii_read_discrete_batch_nolock(client, deviceType,
                                                  startAddress, count, values);
        LeaveCriticalSection(&client->mutex);
        return result;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t payload[4];
    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_READ_DISCRETE,
                                      payload, 4, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[1024];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    for (int i = 0; i < count && i < (int)dataLen; i++) {
        values[i] = data[i];
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_write_discrete_batch(PlcClient* client, uint8_t deviceType,
                                      uint16_t startAddress, uint16_t count,
                                      const uint8_t* values) {
    if (!client || !values || count == 0 || count > 256) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result;

    if (client->protocol == PROTOCOL_ASCII) {
        result = ascii_write_discrete_batch_nolock(client, deviceType,
                                                   startAddress, count, values);
        LeaveCriticalSection(&client->mutex);
        return result;
    }

    /* --- Binary path (UNCHANGED) --- */
    size_t payloadLen = 4 + count;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;
    memcpy(payload + 4, values, count);

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_WRITE_DISCRETE,
                                      payload, payloadLen, &frame);
    free(payload);

    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

/* ============================================================================
 * Random Mixed Access
 * ========================================================================== */

int plc_client_random_read(PlcClient* client, const RandomReadItem* items,
                           uint16_t count, RandomReadResult* results) {
    if (!client || !items || !results || count == 0 || count > 64) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (client->protocol == PROTOCOL_ASCII) {
        for (uint16_t i = 0; i < count; i++) {
            if (items[i].isBit) {
                uint8_t v = 0;
                if (ascii_read_discrete_batch_nolock(client,
                        (uint8_t)items[i].deviceType,
                        items[i].address, 1, &v) != 0) {
                    results[i].success = 0;
                    results[i].errorCode = (uint8_t)client->lastError;
                    results[i].value = 0;
                } else {
                    results[i].success = 1;
                    results[i].errorCode = 0;
                    results[i].value = v;
                }
            } else {
                int dataSize = get_device_data_size(items[i].deviceType, 0);
                if (dataSize == 4) {
                    uint32_t v = 0;
                    if (ascii_read_register_32_nolock(client,
                            items[i].deviceType, items[i].address, &v) != 0) {
                        results[i].success = 0;
                        results[i].errorCode = (uint8_t)client->lastError;
                        results[i].value = 0;
                    } else {
                        results[i].success = 1;
                        results[i].errorCode = 0;
                        results[i].value = v;
                    }
                } else {
                    uint16_t v = 0;
                    if (ascii_read_register_nolock(client,
                            items[i].deviceType, items[i].address, &v) != 0) {
                        results[i].success = 0;
                        results[i].errorCode = (uint8_t)client->lastError;
                        results[i].value = 0;
                    } else {
                        results[i].success = 1;
                        results[i].errorCode = 0;
                        results[i].value = v;
                    }
                }
            }
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }

    /* --- Binary path (UNCHANGED) --- */
    size_t payloadLen = 1;
    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        if (typeLen < 0) {
            client->lastError = -1;
            strcpy(client->errorString, "Unknown device type in random read");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        payloadLen += typeLen + 2;
    }

    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    size_t pos = 0;
    payload[pos++] = (uint8_t)count;

    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);

        memcpy(payload + pos, typeBytes, typeLen);
        pos += typeLen;

        payload[pos++] = (items[i].address >> 8) & 0xFF;
        payload[pos++] = items[i].address & 0xFF;
    }

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_RANDOM_READ,
                                      payload, payloadLen, &frame);
    free(payload);

    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[4096];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    size_t dataPos = 0;
    for (int i = 0; i < count && dataPos < dataLen; i++) {
        int dataSize = get_device_data_size(items[i].deviceType, items[i].isBit);

        if (dataPos + dataSize <= dataLen) {
            results[i].success = 1;
            results[i].errorCode = 0;

            if (items[i].isBit) {
                results[i].value = data[dataPos];
            } else if (dataSize == 2) {
                results[i].value = (data[dataPos] << 8) | data[dataPos + 1];
            } else if (dataSize == 4) {
                uint16_t lowWord = (data[dataPos] << 8) | data[dataPos + 1];
                uint16_t highWord = (data[dataPos + 2] << 8) | data[dataPos + 3];
                results[i].value = ((uint32_t)highWord << 16) | lowWord;
            }
            dataPos += dataSize;
        } else {
            results[i].success = 0;
            results[i].errorCode = 0xFF;
            results[i].value = 0;
        }
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_random_write(PlcClient* client, const RandomWriteItem* items,
                            uint16_t count) {
    if (!client || !items || count == 0 || count > 32) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (client->protocol == PROTOCOL_ASCII) {
        for (uint16_t i = 0; i < count; i++) {
            if (items[i].isBit) {
                uint8_t v = items[i].value ? 1 : 0;
                if (ascii_write_discrete_batch_nolock(client,
                        (uint8_t)items[i].deviceType,
                        items[i].address, 1, &v) != 0) {
                    LeaveCriticalSection(&client->mutex);
                    return -1;
                }
            } else {
                int dataSize = get_device_data_size(items[i].deviceType, 0);
                if (dataSize == 4) {
                    if (ascii_write_register_32_nolock(client,
                            items[i].deviceType, items[i].address,
                            items[i].value) != 0) {
                        LeaveCriticalSection(&client->mutex);
                        return -1;
                    }
                } else {
                    if (ascii_write_register_nolock(client,
                            items[i].deviceType, items[i].address,
                            (uint16_t)items[i].value) != 0) {
                        LeaveCriticalSection(&client->mutex);
                        return -1;
                    }
                }
            }
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }

    /* --- Binary path (UNCHANGED) --- */
    size_t payloadLen = 1;
    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        if (typeLen < 0) {
            client->lastError = -1;
            strcpy(client->errorString, "Unknown device type in random write");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        int dataSize = get_device_data_size(items[i].deviceType, items[i].isBit);
        payloadLen += typeLen + 2 + dataSize;
    }

    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    size_t pos = 0;
    payload[pos++] = (uint8_t)count;

    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        int dataSize = get_device_data_size(items[i].deviceType, items[i].isBit);

        memcpy(payload + pos, typeBytes, typeLen);
        pos += typeLen;

        payload[pos++] = (items[i].address >> 8) & 0xFF;
        payload[pos++] = items[i].address & 0xFF;

        if (items[i].isBit) {
            payload[pos++] = items[i].value ? 0x01 : 0x00;
        } else if (dataSize == 2) {
            uint16_t val = (uint16_t)items[i].value;
            payload[pos++] = (val >> 8) & 0xFF;
            payload[pos++] = val & 0xFF;
        } else if (dataSize == 4) {
            uint16_t lowWord = items[i].value & 0xFFFF;
            uint16_t highWord = (items[i].value >> 16) & 0xFFFF;

            payload[pos++] = (lowWord >> 8) & 0xFF;
            payload[pos++] = lowWord & 0xFF;
            payload[pos++] = (highWord >> 8) & 0xFF;
            payload[pos++] = highWord & 0xFF;
        }
    }

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_RANDOM_WRITE,
                                      payload, payloadLen, &frame);
    free(payload);

    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

/* ============================================================================
 * PLC Control
 * ========================================================================== */

int plc_client_get_system_status(PlcClient* client, PlcSystemStatus* status) {
    if (!client || !status) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (client->protocol == PROTOCOL_ASCII) {
        char* respData = NULL;
        size_t respDataLen = 0;
        if (ascii_send_and_receive_nolock(client, 0x40, NULL,
                                          &respData, &respDataLen) != 0) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }

        if (!respData || respDataLen < 6) {
            if (respData) free(respData);
            client->lastError = -1;
            strcpy(client->errorString, "ASCII: short status response");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }

        unsigned int s1 = 0, s2 = 0, s3 = 0;
        char tmp[7];
        memcpy(tmp, respData, 6);
        tmp[6] = '\0';
        sscanf(tmp,     "%2x", &s1);
        sscanf(tmp + 2, "%2x", &s2);
        sscanf(tmp + 4, "%2x", &s3);

        status->isRunning         = (s1 >> 0) & 0x01;
        status->batteryLow        = (s1 >> 1) & 0x01;
        status->checksumError     = (s1 >> 2) & 0x01;
        status->memoryCardPresent = (s1 >> 3) & 0x01;
        status->watchdogTimeout   = (s1 >> 4) & 0x01;
        status->idSet             = (s1 >> 5) & 0x01;
        status->emergencyStop     = (s1 >> 6) & 0x01;
        status->reserved          = (s1 >> 7) & 0x01;

        free(respData);
        LeaveCriticalSection(&client->mutex);
        return 0;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_SYSTEM_STATUS,
                                      NULL, 0, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (dataLen >= 3) {
        uint8_t status1 = data[0];
        status->isRunning         = (status1 >> 0) & 0x01;
        status->batteryLow        = (status1 >> 1) & 0x01;
        status->checksumError     = (status1 >> 2) & 0x01;
        status->memoryCardPresent = (status1 >> 3) & 0x01;
        status->watchdogTimeout   = (status1 >> 4) & 0x01;
        status->idSet             = (status1 >> 5) & 0x01;
        status->emergencyStop     = (status1 >> 6) & 0x01;
        status->reserved          = (status1 >> 7) & 0x01;
    } else {
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_set_run_stop(PlcClient* client, uint8_t run) {
    if (!client) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (client->protocol == PROTOCOL_ASCII) {
        const char* data = run ? "1" : "0";
        char* respData = NULL;
        size_t respDataLen = 0;
        int result = ascii_send_and_receive_nolock(client, 0x41, data,
                                                   &respData, &respDataLen);
        if (respData) free(respData);
        LeaveCriticalSection(&client->mutex);
        return result;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t payload[1];
    payload[0] = run ? 0x01 : 0x00;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_RUN_STOP,
                                      payload, 1, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_control_discrete(PlcClient* client, uint8_t deviceType,
                                 uint16_t address, uint8_t action) {
    if (!client) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (client->protocol == PROTOCOL_ASCII) {
        const char* prefix = NULL;
        switch (deviceType) {
            case 0x58: prefix = "X"; break;
            case 0x59: prefix = "Y"; break;
            case 0x4D: prefix = "M"; break;
            case 0x53: prefix = "S"; break;
            case 0x54: prefix = "T"; break;
            case 0x43: prefix = "C"; break;
            default:
                client->lastError = -1;
                strcpy(client->errorString, "ASCII: unsupported bit device");
                LeaveCriticalSection(&client->mutex);
                return -1;
        }

        char dataStr[24];
        snprintf(dataStr, sizeof(dataStr), "%02X%s%04d", action, prefix, address);

        char* respData = NULL;
        size_t respDataLen = 0;
        int result = ascii_send_and_receive_nolock(client, 0x42, dataStr,
                                                   &respData, &respDataLen);
        if (respData) free(respData);
        LeaveCriticalSection(&client->mutex);
        return result;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t payload[4];
    payload[0] = action;
    payload[1] = deviceType;
    payload[2] = (address >> 8) & 0xFF;
    payload[3] = address & 0xFF;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_SINGLE_DISCRETE,
                                      payload, 4, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

/* ============================================================================
 * Enable Status and Loopback
 * ========================================================================== */

int plc_client_read_enable_status(PlcClient* client, uint8_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint8_t* enabled) {
    if (!client || !enabled || count == 0 || count > 256) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (client->protocol == PROTOCOL_ASCII) {
        char addrStr[16];
        if (ascii_format_address((uint32_t)deviceType, startAddress, 1, addrStr) != 0) {
            client->lastError = -1;
            strcpy(client->errorString,
                   "Address not representable in ASCII protocol "
                   "(check device prefix and range)");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }

        uint8_t nByte = (count == 256) ? 0x00 : (uint8_t)count;
        char dataStr[32];
        snprintf(dataStr, sizeof(dataStr), "%02X%s", (unsigned)nByte, addrStr);

        char* respData = NULL;
        size_t respDataLen = 0;
        if (ascii_send_and_receive_nolock(client, 0x43, dataStr,
                                          &respData, &respDataLen) != 0) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }

        if (!respData || respDataLen < count) {
            if (respData) free(respData);
            client->lastError = -1;
            strcpy(client->errorString, "ASCII: short enable status response");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }

        /* Per FATEK Appendix 1, cmd 43 returns '1' for DISABLED and
         * '0' for ENABLED — inverted relative to cmd 44 where '1' = ON.
         * VERIFY ON REAL HARDWARE. */
        for (uint16_t i = 0; i < count; i++) {
            enabled[i] = (respData[i] == '0') ? 1 : 0;
        }
        free(respData);
        LeaveCriticalSection(&client->mutex);
        return 0;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t payload[4];
    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_READ_ENABLE,
                                      payload, 4, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t response[1024];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;

    if (fatek_parse_response(response, received, &stationId, &command,
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    for (int i = 0; i < count && i < (int)dataLen; i++) {
        enabled[i] = (data[i] == 0x00) ? 1 : 0;
    }

    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_loopback_test(PlcClient* client, const uint8_t* testData,
                              size_t dataLen, uint8_t* response, size_t* responseLen) {
    if (!client || !testData || !response || !responseLen ||
        dataLen == 0 || dataLen > 256) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (client->protocol == PROTOCOL_ASCII) {
        /* CMD 4E loopback: response echoes the request payload without a
         * leading error code. Do NOT use ascii_send_and_receive_nolock. */

        char* dataStr = (char*)malloc(dataLen + 1);
        if (!dataStr) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        memcpy(dataStr, testData, dataLen);
        dataStr[dataLen] = '\0';

        uint8_t* frame = NULL;
        size_t   frameLen = 0;
        if (fatek_ascii_build_query(client->params.stationId, "4E", dataStr,
                                    &frame, &frameLen) != 0) {
            free(dataStr);
            client->lastError = -1;
            strcpy(client->errorString, "ASCII: failed to build loopback query");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        free(dataStr);

        if (transport_send(client, frame, frameLen) != (int)frameLen) {
            free(frame);
            client->lastError = -1;
            strcpy(client->errorString, "ASCII: loopback send failed");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        free(frame);

        uint8_t recvBuffer[1024];
        size_t  received = 0;
        if (transport_receive(client, recvBuffer, sizeof(recvBuffer), &received) != 0) {
            client->lastError = -1;
            strcpy(client->errorString, "ASCII: loopback receive failed");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }

        if (fatek_ascii_verify_frame(recvBuffer, received) != 1) {
            client->lastError = -1;
            strcpy(client->errorString, "ASCII: loopback frame verification failed");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }

        if (received < 7) {
            client->lastError = -1;
            strcpy(client->errorString, "ASCII: loopback response too short");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }

        size_t echoStart = 5;
        size_t echoEnd   = received - 3;
        size_t echoLen   = (echoEnd > echoStart) ? (echoEnd - echoStart) : 0;

        size_t copyLen = (echoLen < dataLen) ? echoLen : dataLen;
        if (copyLen > 0) {
            memcpy(response, recvBuffer + echoStart, copyLen);
        }
        *responseLen = copyLen;

        int ok = (copyLen == dataLen) &&
                 (memcmp(testData, response, dataLen) == 0);

        LeaveCriticalSection(&client->mutex);
        return ok ? 0 : -1;
    }

    /* --- Binary path (UNCHANGED) --- */
    uint8_t* payload = (uint8_t*)malloc(dataLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    memcpy(payload, testData, dataLen);

    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId,
                                      CMD_LOOPBACK,
                                      payload, dataLen, &frame);
    free(payload);

    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);

    uint8_t recvBuffer[512];
    size_t received = 0;
    if (transport_receive(client, recvBuffer, sizeof(recvBuffer), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    if (received >= 6) {
        if (recvBuffer[0] != FATEK_RESPONSE_HEADER ||
            recvBuffer[1] != FATEK_PROTOCOL_ID) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }

        uint16_t respPayloadLen = (recvBuffer[2] << 8) | recvBuffer[3];
        size_t dataOffset = 6;

        if (received > dataOffset && respPayloadLen >= 2) {
            size_t expectedDataLen = respPayloadLen - 2;
            size_t copyLen = (expectedDataLen < dataLen) ? expectedDataLen : dataLen;

            if (dataOffset + copyLen <= received) {
                memcpy(response, recvBuffer + dataOffset, copyLen);
                *responseLen = copyLen;

                if (copyLen == dataLen &&
                    memcmp(testData, response, copyLen) == 0) {
                    LeaveCriticalSection(&client->mutex);
                    return 0;
                }
            }
        }
    }

    LeaveCriticalSection(&client->mutex);
    return -1;
}

/* ============================================================================
 * String Address Operations
 * ========================================================================== */

static int parse_plc_address_string(const char* address, uint32_t* deviceType,
                                     uint16_t* addr, int* isBit) {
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

/* ============================================================================
 * Typed Read/Write
 * ========================================================================== */

int plc_client_read_typed(PlcClient* client, const char* address,
                          DataType type, void* outValue) {
    if (!client || !address || !outValue) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint32_t deviceType;
    uint16_t addr;
    int isBit;

    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result = -1;

    if (isBit) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)deviceType, addr, &bitValue);
        if (result == 0) {
            if (type == DATA_TYPE_BIT || type == DATA_TYPE_AUTO) {
                *(uint8_t*)outValue = bitValue;
            } else {
                *(uint16_t*)outValue = bitValue;
            }
        }
    } else {
        int dataSize = get_device_data_size(deviceType, 0);

        if (dataSize == 4) {
            uint32_t value32;
            if (client->protocol == PROTOCOL_ASCII) {
                result = ascii_read_register_32_nolock(client, deviceType, addr, &value32);
            } else {
                result = plc_client_read_register_32_nolock(client, deviceType, addr, &value32);
            }
            if (result == 0) {
                if (type == DATA_TYPE_FLOAT) {
                    memcpy(outValue, &value32, sizeof(float));
                } else {
                    *(uint32_t*)outValue = value32;
                }
            }
        } else {
            uint16_t value16;
            if (client->protocol == PROTOCOL_ASCII) {
                result = ascii_read_register_nolock(client, deviceType, addr, &value16);
            } else {
                result = plc_client_read_register_ex_nolock(client, deviceType, addr, &value16);
            }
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
    if (!client || !address || !value) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint32_t deviceType;
    uint16_t addr;
    int isBit;

    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result = -1;

    if (isBit) {
        uint8_t bitValue = (type == DATA_TYPE_BIT || type == DATA_TYPE_AUTO) ?
                           *(uint8_t*)value : (*(uint16_t*)value != 0);
        result = plc_client_write_discrete_single(client, (uint8_t)deviceType, addr, bitValue);
    } else {
        int dataSize = get_device_data_size(deviceType, 0);

        if (dataSize == 4) {
            uint32_t value32;
            if (type == DATA_TYPE_FLOAT) {
                memcpy(&value32, value, sizeof(float));
            } else {
                value32 = *(uint32_t*)value;
            }
            if (client->protocol == PROTOCOL_ASCII) {
                result = ascii_write_register_32_nolock(client, deviceType, addr, value32);
            } else {
                result = plc_client_write_register_32_nolock(client, deviceType, addr, value32);
            }
        } else {
            uint16_t value16;
            if (type == DATA_TYPE_FLOAT) {
                float f = *(float*)value;
                value16 = (uint16_t)f;
            } else if (type == DATA_TYPE_DWORD || type == DATA_TYPE_DINT) {
                value16 = (uint16_t)(*(uint32_t*)value);
            } else {
                value16 = *(uint16_t*)value;
            }
            if (client->protocol == PROTOCOL_ASCII) {
                result = ascii_write_register_nolock(client, deviceType, addr, value16);
            } else {
                result = plc_client_write_register_ex_nolock(client, deviceType, addr, value16);
            }
        }
    }

    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_string(PlcClient* client, const char* address, uint32_t* value) {
    if (!client || !address || !value) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint32_t deviceType;
    uint16_t addr;
    int isBit;

    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result = -1;

    if (isBit) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)deviceType, addr, &bitValue);
        if (result == 0) {
            *value = bitValue;
        }
    } else {
        int dataSize = get_device_data_size(deviceType, 0);
        if (dataSize == 4) {
            if (client->protocol == PROTOCOL_ASCII) {
                result = ascii_read_register_32_nolock(client, deviceType, addr, value);
            } else {
                result = plc_client_read_register_32_nolock(client, deviceType, addr, value);
            }
        } else {
            uint16_t regValue;
            if (client->protocol == PROTOCOL_ASCII) {
                result = ascii_read_register_nolock(client, deviceType, addr, &regValue);
            } else {
                result = plc_client_read_register_ex_nolock(client, deviceType, addr, &regValue);
            }
            if (result == 0) {
                *value = regValue;
            }
        }
    }

    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_string(PlcClient* client, const char* address, uint32_t value) {
    if (!client || !address) return -1;

    EnterCriticalSection(&client->mutex);

    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    uint32_t deviceType;
    uint16_t addr;
    int isBit;

    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Invalid address format");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

    int result = -1;

    if (isBit) {
        if (value > 1) {
            client->lastError = -1;
            strcpy(client->errorString, "Bit device value must be 0 or 1");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        result = plc_client_write_discrete_single(client, (uint8_t)deviceType, addr, (uint8_t)value);
    } else {
        int dataSize = get_device_data_size(deviceType, 0);
        if (dataSize == 4) {
            if (client->protocol == PROTOCOL_ASCII) {
                result = ascii_write_register_32_nolock(client, deviceType, addr, value);
            } else {
                result = plc_client_write_register_32_nolock(client, deviceType, addr, value);
            }
        } else {
            if (value > 0xFFFF) {
                client->lastError = -1;
                strcpy(client->errorString, "Register value exceeds 65535");
                LeaveCriticalSection(&client->mutex);
                return -1;
            }
            if (client->protocol == PROTOCOL_ASCII) {
                result = ascii_write_register_nolock(client, deviceType, addr, (uint16_t)value);
            } else {
                result = plc_client_write_register_ex_nolock(client, deviceType, addr, (uint16_t)value);
            }
        }
    }

    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_multiple_string(PlcClient* client, const char** addresses,
                                     int count, uint32_t* values) {
    if (!client || !addresses || !values || count <= 0 || count > 64) return -1;

    EnterCriticalSection(&client->mutex);

    for (int i = 0; i < count; i++) {
        if (plc_client_read_string(client, addresses[i], &values[i]) != 0) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
    }

    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_write_multiple_string(PlcClient* client, const char** addresses,
                                      const uint32_t* values, int count) {
    if (!client || !addresses || !values || count <= 0 || count > 64) return -1;

    EnterCriticalSection(&client->mutex);

    for (int i = 0; i < count; i++) {
        if (plc_client_write_string(client, addresses[i], values[i]) != 0) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
    }

    LeaveCriticalSection(&client->mutex);
    return 0;
}

/* ============================================================================
 * Callbacks and Configuration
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
    if (!client) return -1;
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