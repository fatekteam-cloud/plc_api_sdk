/* ============================================================================
 * ASCII protocol back end (FBs Series)
 *
 * Implements the plc_proto_* primitives declared in plc_client_internal.h on
 * top of the ASCII frame builder/parser. Every function here runs with
 * client->mutex already held by plc_client.c and must not lock.
 *
 * The ASCII protocol has no random-access or bulk-frame equivalent for most
 * operations, so batch calls degrade to a sequence of single-element frames.
 * ========================================================================== */

#include "plc_client_internal.h"

#if defined(FATEK_BUILD_ASCII)

#include "plc_client_ascii.h"
#include "fatek_ascii_address_parser.h"
#include "fatek_lrc.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* ============================================================================
 * Error reporting
 *
 * The ASCII wire protocol reports errors as single characters; the public API
 * exposes the same numeric codes the Binary build uses, so map across once
 * here and everything above stays protocol-neutral.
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

/* The ASCII build has no packet_maker, so this symbol is provided here. */
const char* fatek_error_string(uint8_t errorCode) {
    switch (errorCode) {
        case ERR_NO_ERROR:                return "No error";
        case ERR_ILLEGAL_VALUE:           return "Illegal value";
        case ERR_ILLEGAL_FORMAT:          return "Illegal format";
        case ERR_CHECKSUM_ERROR:          return "Checksum error";
        case ERR_ID_MISMATCH:             return "ID mismatch";
        case ERR_SYNTAX_ERROR:            return "Syntax error";
        case ERR_FUNCTION_NOT_SUPPORTED:  return "Function not supported";
        case ERR_ILLEGAL_ADDRESS:         return "Illegal address";
        default:                          return "Unknown error";
    }
}

/* ============================================================================
 * Frame plumbing
 * ========================================================================== */

static int ascii_command_to_string(uint8_t cmd, char out[3]) {
    static const char hex[] = "0123456789ABCDEF";
    out[0] = hex[(cmd >> 4) & 0x0F];
    out[1] = hex[cmd & 0x0F];
    out[2] = '\0';
    return 0;
}

#ifdef FATEK_ASCII_TRACE
/* Build with -DFATEK_ASCII_TRACE to print every ASCII frame on stderr. */
static void ascii_trace(const char* tag, const uint8_t* buf, size_t len) {
    fprintf(stderr, "[ASCII %s] %zu bytes: ", tag, len);
    for (size_t i = 0; i < len; i++) {
        uint8_t c = buf[i];
        if (c == 0x02)      fputs("<STX>", stderr);
        else if (c == 0x03) fputs("<ETX>", stderr);
        else if (c >= 0x20 && c < 0x7F) fputc((int)c, stderr);
        else fprintf(stderr, "<%02X>", c);
    }
    fputc('\n', stderr);
}
#else
#define ascii_trace(tag, buf, len) ((void)0)
#endif

/* Read exactly one response frame, delimited by STX ... ETX.
 *
 * ASCII frames carry no length field, so the boundary has to be discovered from
 * the delimiters. That is an advantage: the stream can be resynchronised after
 * garbage. A single transport read is not enough - TCP may segment the frame and
 * a USB CDC driver may deliver it in chunks - so keep reading until ETX arrives
 * or the deadline passes.
 *
 * Returns 0 and sets *outLen to the frame length (STX included, ETX included). */
static int ascii_receive_frame(PlcClient* client, uint8_t* buf, size_t cap,
                               size_t* outLen) {
    int timeoutMs = client->params.timeoutMs;
    if (timeoutMs <= 0) timeoutMs = 3000;
    uint64_t deadline = plc_now_ms() + (uint64_t)timeoutMs;

    size_t have = 0;

    for (;;) {
        size_t n = 0;
        int rc = plc_transport_receive(client, buf + have, cap - have, &n);

        if (rc == 0 && n > 0) {
            have += n;

            /* Discard anything before the first STX (late reply to an earlier
             * command, line noise after a reconnect, ...). */
            size_t stx = 0;
            while (stx < have && buf[stx] != FATEK_ASCII_STX) stx++;
            if (stx > 0) {
                memmove(buf, buf + stx, have - stx);
                have -= stx;
            }

            /* A complete frame is STX ... ETX. ETX cannot appear inside the
             * body: the data field is printable ASCII and LRC is two hex
             * digits, so the first ETX after the STX is the terminator. */
            for (size_t i = 1; i < have; i++) {
                if (buf[i] == FATEK_ASCII_ETX) {
                    *outLen = i + 1;
                    return 0;
                }
            }

            if (have == cap) {
                plc_set_error(client, -1,
                              "ASCII: response too long (no ETX within buffer)");
                return -1;
            }
            continue;
        }

        if (rc != 0 && rc != TCP_RECV_TIMEOUT) {
            plc_set_error(client, -1, "ASCII: receive failed");
            return -1;
        }

        if (plc_now_ms() >= deadline) {
            plc_set_error(client, -1,
                          "ASCII: no response from PLC "
                          "(check RUN mode, station ID, baud rate, cable)");
            return -1;
        }
        /* Either a driver-level read timeout (rc == 0, n == 0) or a socket
         * timeout: both mean "nothing yet", so keep waiting. */
    }
}

/* Build a query, send it, read the reply and validate the error character.
 * On success *outData is a heap buffer the caller must free. */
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
        plc_set_error(client, -1, "ASCII: failed to build query");
        return -1;
    }
    ascii_trace("TX", frame, frameLen);

    /* Drop leftovers from an earlier command before sending this one. */
    plc_transport_flush(client);

    if (plc_transport_send(client, frame, frameLen) != (int)frameLen) {
        free(frame);
        plc_set_error(client, -1, "ASCII: send failed");
        return -1;
    }
    free(frame);

    uint8_t response[2048];
    size_t received = 0;
    if (ascii_receive_frame(client, response, sizeof(response),
                            &received) != 0) {
        return -1;
    }
    ascii_trace("RX", response, received);

    uint8_t respStation = 0;
    char    respCmd[3] = {0};
    char    respErr = '?';
    char*   respData = NULL;
    size_t  respDataLen = 0;

    if (fatek_ascii_parse_response(response, received,
                                   &respStation, respCmd, &respErr,
                                   &respData, &respDataLen) != 0) {
        plc_set_error(client, -1, "ASCII: failed to parse response");
        return -1;
    }

    uint8_t binaryErr = ascii_error_to_binary(respErr);
    if (binaryErr != ERR_NO_ERROR) {
        plc_set_error(client, binaryErr, fatek_error_string(binaryErr));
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

/* Format the address or record an error. Returns 0 on success. */
static int require_address(PlcClient* client, uint32_t deviceType,
                           uint16_t address, int isBit, char out[16]) {
    if (ascii_format_address(deviceType, address, isBit, out) != 0) {
        plc_set_error(client, -1,
                      "Address not representable in ASCII protocol");
        return -1;
    }
    return 0;
}

/* ============================================================================
 * Alignment
 * ========================================================================== */

/* Parse a textual address with the FBs-series parser (ascii_protocol's
 * fatek_ascii_address_parser.c). Keeping this per-protocol means the ASCII
 * build never compiles the M-series table and vice versa: the two device
 * allocations and the two alignment rules are genuinely different. */
int plc_proto_parse_address(const char* address, uint32_t* deviceType,
                            uint16_t* addr, int* isBit,
                            char* error, size_t errorSize) {
    /* The parser owns both the range check and the alignment check, so the
     * failure message (out of range vs. not aligned vs. bad format) comes from
     * the same table that made the decision. */
    return fatek_ascii_parse_address_ex(address, deviceType, addr, isBit,
                                        error, errorSize);
}

uint8_t plc_proto_word_alignment(uint32_t deviceType) {
    /* Single source: the alignment column of the ASCII device table. It covers
     * all six word overlays (WX/WY/WM/WS/WT/WC, multiple of 8) and all eight
     * double-word overlays (DWX..DWC, multiple of 16), not only the three of
     * each that were listed here before. isBit is always 0 for these types. */
    int align = fatek_ascii_get_device_alignment(deviceType, 0);
    return (align > 1) ? (uint8_t)align : 0;
}

/* ============================================================================
 * 16-bit register access
 * ========================================================================== */

int plc_proto_read_register(PlcClient* client, uint32_t deviceType,
                            uint16_t address, uint16_t* value) {
    if (!value) return -1;

    char addrStr[16];
    if (require_address(client, deviceType, address, 0, addrStr) != 0) {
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
        plc_set_error(client, -1, "ASCII: short register response");
        return -1;
    }
    unsigned int parsed = 0;
    if (sscanf(respData, "%4x", &parsed) != 1) {
        free(respData);
        plc_set_error(client, -1, "ASCII: bad register response");
        return -1;
    }
    *value = (uint16_t)parsed;
    free(respData);
    return 0;
}

int plc_proto_write_register(PlcClient* client, uint32_t deviceType,
                             uint16_t address, uint16_t value) {
    char addrStr[16];
    if (require_address(client, deviceType, address, 0, addrStr) != 0) {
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

/* ============================================================================
 * 32-bit register access
 *
 * NUM counts ELEMENTS of the named type, not 16-bit words: one DD/DR/DF
 * element is already 32 bits (8 hex chars). NUM=02 would mean two elements and
 * require 16 hex chars on write, which the PLC rejects as "Illegal format".
 * ========================================================================== */

int plc_proto_read_register_32(PlcClient* client, uint32_t deviceType,
                               uint16_t address, uint32_t* value) {
    if (!value) return -1;

    char addrStr[16];
    if (require_address(client, deviceType, address, 0, addrStr) != 0) {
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
    if (!respData || respDataLen < 8) {
        if (respData) free(respData);
        plc_set_error(client, -1, "ASCII: short 32-bit register response");
        return -1;
    }
    unsigned int highWord = 0, lowWord = 0;
    char tmp[9];
    memcpy(tmp, respData, 8);
    tmp[8] = '\0';
    if (sscanf(tmp, "%4x", &highWord) != 1 ||
        sscanf(tmp + 4, "%4x", &lowWord) != 1) {
        free(respData);
        plc_set_error(client, -1, "ASCII: bad 32-bit register response");
        return -1;
    }
    *value = ((uint32_t)highWord << 16) | (uint32_t)lowWord;
    free(respData);
    return 0;
}

int plc_proto_write_register_32(PlcClient* client, uint32_t deviceType,
                                uint16_t address, uint32_t value) {
    char addrStr[16];
    if (require_address(client, deviceType, address, 0, addrStr) != 0) {
        return -1;
    }

    uint16_t lowWord  = (uint16_t)(value & 0xFFFF);
    uint16_t highWord = (uint16_t)((value >> 16) & 0xFFFF);

    char dataStr[40];
    snprintf(dataStr, sizeof(dataStr), "01%s%04X%04X",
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

/* ============================================================================
 * Batch register access
 * ========================================================================== */

int plc_proto_read_registers(PlcClient* client, uint32_t deviceType,
                             uint16_t startAddress, uint16_t count,
                             uint16_t* values) {
    if (!values || count == 0) return -1;

    char addrStr[16];
    if (require_address(client, deviceType, startAddress, 0, addrStr) != 0) {
        return -1;
    }

    /* A count of 256 is encoded as 0x00 in a single byte. */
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
        plc_set_error(client, -1, "ASCII: short batch read response");
        return -1;
    }
    for (uint16_t i = 0; i < count; i++) {
        unsigned int parsed = 0;
        char tmp[5];
        memcpy(tmp, respData + (i * 4), 4);
        tmp[4] = '\0';
        if (sscanf(tmp, "%4x", &parsed) != 1) {
            free(respData);
            plc_set_error(client, -1, "ASCII: bad batch read value");
            return -1;
        }
        values[i] = (uint16_t)parsed;
    }
    free(respData);
    return 0;
}

int plc_proto_write_registers(PlcClient* client, uint32_t deviceType,
                              uint16_t startAddress, uint16_t count,
                              const uint16_t* values) {
    if (!values || count == 0) return -1;

    char addrStr[16];
    if (require_address(client, deviceType, startAddress, 0, addrStr) != 0) {
        return -1;
    }

    size_t dataLen = 2 + strlen(addrStr) + (size_t)count * 4;
    char* dataStr = (char*)malloc(dataLen + 1);
    if (!dataStr) {
        plc_set_error(client, -1, "ASCII: out of memory");
        return -1;
    }
    uint8_t nByte = (count == 256) ? 0x00 : (uint8_t)count;
    int pos = snprintf(dataStr, dataLen + 1, "%02X%s",
                       (unsigned)nByte, addrStr);
    for (uint16_t i = 0; i < count; i++) {
        pos += snprintf(dataStr + pos, dataLen + 1 - (size_t)pos,
                        "%04X", values[i]);
    }

    char* respData = NULL;
    size_t respDataLen = 0;
    int rc = ascii_send_and_receive_nolock(client, 0x47, dataStr,
                                           &respData, &respDataLen);
    free(dataStr);
    if (respData) free(respData);
    return rc;
}

/* The ASCII protocol addresses one 32-bit element per frame, so a batch is a
 * loop of single reads rather than one bulk transfer. */
int plc_proto_read_registers_32(PlcClient* client, uint32_t deviceType,
                                uint16_t startAddress, uint16_t count,
                                uint32_t* values) {
    for (uint16_t i = 0; i < count; i++) {
        if (plc_proto_read_register_32(client, deviceType,
                                       (uint16_t)(startAddress + i),
                                       &values[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

int plc_proto_write_registers_32(PlcClient* client, uint32_t deviceType,
                                 uint16_t startAddress, uint16_t count,
                                 const uint32_t* values) {
    for (uint16_t i = 0; i < count; i++) {
        if (plc_proto_write_register_32(client, deviceType,
                                        (uint16_t)(startAddress + i),
                                        values[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

/* ============================================================================
 * Discrete (bit) access
 * ========================================================================== */

int plc_proto_read_discrete(PlcClient* client, uint8_t deviceType,
                            uint16_t startAddress, uint16_t count,
                            uint8_t* values) {
    if (!values || count == 0) return -1;

    char addrStr[16];
    if (require_address(client, (uint32_t)deviceType, startAddress, 1,
                        addrStr) != 0) {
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
        plc_set_error(client, -1, "ASCII: short discrete read response");
        return -1;
    }
    for (uint16_t i = 0; i < count; i++) {
        values[i] = (respData[i] == '1') ? 1 : 0;
    }
    free(respData);
    return 0;
}

int plc_proto_write_discrete(PlcClient* client, uint8_t deviceType,
                             uint16_t startAddress, uint16_t count,
                             const uint8_t* values) {
    if (!values || count == 0) return -1;

    char addrStr[16];
    if (require_address(client, (uint32_t)deviceType, startAddress, 1,
                        addrStr) != 0) {
        return -1;
    }

    size_t dataLen = 2 + strlen(addrStr) + count;
    char* dataStr = (char*)malloc(dataLen + 1);
    if (!dataStr) {
        plc_set_error(client, -1, "ASCII: out of memory");
        return -1;
    }
    uint8_t nByte = (count == 256) ? 0x00 : (uint8_t)count;
    int pos = snprintf(dataStr, dataLen + 1, "%02X%s",
                       (unsigned)nByte, addrStr);
    for (uint16_t i = 0; i < count; i++) {
        dataStr[pos++] = values[i] ? '1' : '0';
    }
    dataStr[pos] = '\0';

    char* respData = NULL;
    size_t respDataLen = 0;
    int rc = ascii_send_and_receive_nolock(client, 0x45, dataStr,
                                           &respData, &respDataLen);
    free(dataStr);
    if (respData) free(respData);
    return rc;
}

/* ============================================================================
 * PLC control
 * ========================================================================== */

int plc_proto_get_system_status(PlcClient* client, PlcSystemStatus* status) {
    char* respData = NULL;
    size_t respDataLen = 0;
    if (ascii_send_and_receive_nolock(client, 0x40, NULL,
                                      &respData, &respDataLen) != 0) {
        return -1;
    }
    if (!respData || respDataLen < 6) {
        if (respData) free(respData);
        plc_set_error(client, -1, "ASCII: short status response");
        return -1;
    }
    unsigned int s1 = 0, s2 = 0, s3 = 0;
    char tmp[7];
    memcpy(tmp, respData, 6);
    tmp[6] = '\0';
    sscanf(tmp, "%2x", &s1);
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
    return 0;
}

/* ----------------------------------------------------------------------------
 * Command "53" - detailed system status (ASCII only)
 *
 * The reply carries 64 status bytes, each encoded as two hex characters, so
 * the DATA field is exactly 128 characters. STATUS 1 holds the status bits and
 * STATUS 5..28 are 16-bit big-endian values (Hi byte first), as described in
 * FATEK Appendix 1, section 1.4.2.
 * -------------------------------------------------------------------------- */

/* Decode one two-character hex byte. Returns 0 on success. */
static int ascii_hex_byte(const char* p, uint8_t* out) {
    char tmp[3] = { p[0], p[1], '\0' };
    char* end = NULL;
    long v = strtol(tmp, &end, 16);
    if (end != tmp + 2) return -1;
    *out = (uint8_t)(v & 0xFF);
    return 0;
}

/* Big-endian 16-bit value from two consecutive status bytes. */
static uint16_t ascii_detail_word(const uint8_t* raw, size_t hiIndex) {
    return (uint16_t)(((uint16_t)raw[hiIndex] << 8) | raw[hiIndex + 1]);
}

int plc_proto_get_detail_system_status(PlcClient* client,
                                       PlcDetailSystemStatus* status) {
    if (!client || !status) return -1;

    char* respData = NULL;
    size_t respDataLen = 0;
    if (ascii_send_and_receive_nolock(client, 0x53, NULL,
                                      &respData, &respDataLen) != 0) {
        return -1;
    }
    if (!respData ||
        respDataLen < FATEK_ASCII_DETAIL_STATUS_BYTES * 2) {
        if (respData) free(respData);
        plc_set_error(client, -1, "ASCII: short detail status response");
        return -1;
    }

    uint8_t raw[FATEK_ASCII_DETAIL_STATUS_BYTES];
    for (size_t i = 0; i < FATEK_ASCII_DETAIL_STATUS_BYTES; i++) {
        if (ascii_hex_byte(respData + i * 2, &raw[i]) != 0) {
            free(respData);
            plc_set_error(client, -1, "ASCII: malformed detail status response");
            return -1;
        }
    }
    free(respData);

    memset(status, 0, sizeof(*status));
    memcpy(status->raw, raw, sizeof(raw));

    /* STATUS 1 (index 0) - status bits */
    status->isRunning         = (raw[0] & FATEK_ASCII_DETAIL_RUN_STOP)         ? 1 : 0;
    status->batteryLow        = (raw[0] & FATEK_ASCII_DETAIL_BATTERY_LOW)      ? 1 : 0;
    status->checksumError     = (raw[0] & FATEK_ASCII_DETAIL_CHECKSUM_ERROR)   ? 1 : 0;
    status->memoryCardPresent = (raw[0] & FATEK_ASCII_DETAIL_MEMORY_PACK)      ? 1 : 0;
    status->watchdogTimeout   = (raw[0] & FATEK_ASCII_DETAIL_WDT_TIMEOUT)      ? 1 : 0;
    status->idSet             = (raw[0] & FATEK_ASCII_DETAIL_ID_SET)           ? 1 : 0;
    status->emergencyStop     = (raw[0] & FATEK_ASCII_DETAIL_EMERGENCY_STOP)   ? 1 : 0;

    /* STATUS 2..4 (index 1..3) - single-byte codes */
    status->plcType     = raw[1];
    status->ioPointCode = raw[2];
    status->osVersion   = raw[3];

    /* STATUS 5..28 (index 4..27) - 16-bit big-endian values */
    status->ladderSize      = ascii_detail_word(raw, 4);   /* STATUS 5-6   */
    status->discreteInput   = ascii_detail_word(raw, 6);   /* STATUS 7-8   */
    status->discreteOutput  = ascii_detail_word(raw, 8);   /* STATUS 9-10  */
    status->registerInput   = ascii_detail_word(raw, 10);  /* STATUS 11-12 */
    status->registerOutput  = ascii_detail_word(raw, 12);  /* STATUS 13-14 */
    status->mRelay          = ascii_detail_word(raw, 14);  /* STATUS 15-16 */
    status->sRelay          = ascii_detail_word(raw, 16);  /* STATUS 17-18 */
    status->lRelay          = ascii_detail_word(raw, 18);  /* STATUS 19-20 */
    status->rRegister       = ascii_detail_word(raw, 20);  /* STATUS 21-22 */
    status->dRegister       = ascii_detail_word(raw, 22);  /* STATUS 23-24 */
    status->timer           = ascii_detail_word(raw, 24);  /* STATUS 25-26 */
    status->counter         = ascii_detail_word(raw, 26);  /* STATUS 27-28 */

    return 0;
}

int plc_proto_set_run_stop(PlcClient* client, uint8_t run) {
    const char* data = run ? "1" : "0";
    char* respData = NULL;
    size_t respDataLen = 0;
    int rc = ascii_send_and_receive_nolock(client, 0x41, data,
                                           &respData, &respDataLen);
    if (respData) free(respData);
    return rc;
}

int plc_proto_control_discrete(PlcClient* client, uint8_t deviceType,
                               uint16_t address, uint8_t action) {
    const char* prefix = NULL;
    switch (deviceType) {
        case 0x58: prefix = "X"; break;
        case 0x59: prefix = "Y"; break;
        case 0x4D: prefix = "M"; break;
        case 0x53: prefix = "S"; break;
        case 0x54: prefix = "T"; break;
        case 0x43: prefix = "C"; break;
        default:
            plc_set_error(client, -1, "ASCII: unsupported bit device");
            return -1;
    }

    /* The running code is a DECIMAL digit written as a single ASCII character,
     * not a two-digit hex value: the manual's cmd 42 example for "DISABLE X16"
     * is 0 1 4 2 1 X 0 0 1 6, i.e. the byte 0x31 ('1') - not 0x30 0x31 ("01").
     * Encoding it with %02X produced a 7-character data field and the PLC
     * rejected the frame as an illegal format. */
    char dataStr[24];
    snprintf(dataStr, sizeof(dataStr), "%u%s%04u",
             (unsigned)action, prefix, (unsigned)address);

    char* respData = NULL;
    size_t respDataLen = 0;
    int rc = ascii_send_and_receive_nolock(client, 0x42, dataStr,
                                           &respData, &respDataLen);
    if (respData) free(respData);
    return rc;
}

int plc_proto_read_enable_status(PlcClient* client, uint8_t deviceType,
                                 uint16_t startAddress, uint16_t count,
                                 uint8_t* enabled) {
    if (!enabled || count == 0) return -1;

    char addrStr[16];
    if (require_address(client, (uint32_t)deviceType, startAddress, 1,
                        addrStr) != 0) {
        return -1;
    }

    uint8_t nByte = (count == 256) ? 0x00 : (uint8_t)count;
    char dataStr[32];
    snprintf(dataStr, sizeof(dataStr), "%02X%s", (unsigned)nByte, addrStr);

    char* respData = NULL;
    size_t respDataLen = 0;
    if (ascii_send_and_receive_nolock(client, 0x43, dataStr,
                                      &respData, &respDataLen) != 0) {
        return -1;
    }
    if (!respData || respDataLen < count) {
        if (respData) free(respData);
        plc_set_error(client, -1, "ASCII: short enable status response");
        return -1;
    }
    /* Unlike Binary, ASCII reports '0' for "enabled". */
    for (uint16_t i = 0; i < count; i++) {
        enabled[i] = (respData[i] == '0') ? 1 : 0;
    }
    free(respData);
    return 0;
}

int plc_proto_loopback(PlcClient* client, const uint8_t* testData,
                       size_t dataLen, uint8_t* response,
                       size_t* responseLen) {
    char* dataStr = (char*)malloc(dataLen + 1);
    if (!dataStr) return -1;
    memcpy(dataStr, testData, dataLen);
    dataStr[dataLen] = '\0';

    uint8_t* frame = NULL;
    size_t frameLen = 0;
    if (fatek_ascii_build_query(client->params.stationId, "4E", dataStr,
                                &frame, &frameLen) != 0) {
        free(dataStr);
        plc_set_error(client, -1, "ASCII: failed to build loopback query");
        return -1;
    }
    free(dataStr);

    plc_transport_flush(client);

    if (plc_transport_send(client, frame, frameLen) != (int)frameLen) {
        free(frame);
        plc_set_error(client, -1, "ASCII: loopback send failed");
        return -1;
    }
    free(frame);

    uint8_t recvBuffer[1024];
    size_t received = 0;
    if (ascii_receive_frame(client, recvBuffer, sizeof(recvBuffer),
                            &received) != 0) {
        return -1;
    }
    if (fatek_ascii_verify_frame(recvBuffer, received) != 1) {
        plc_set_error(client, -1, "ASCII: loopback frame verification failed");
        return -1;
    }
    if (received < 7) {
        plc_set_error(client, -1, "ASCII: loopback response too short");
        return -1;
    }

    /* STX(1) + station(2) + command(2) ... ETX(1) + LRC(2) */
    size_t echoStart = 5;
    size_t echoEnd   = received - 3;
    size_t echoLen   = (echoEnd > echoStart) ? (echoEnd - echoStart) : 0;
    size_t copyLen = (echoLen < dataLen) ? echoLen : dataLen;
    if (copyLen > 0) {
        memcpy(response, recvBuffer + echoStart, copyLen);
    }
    *responseLen = copyLen;
    if (copyLen == dataLen && memcmp(testData, response, dataLen) == 0) {
        return 0;
    }
    return -1;
}

/* ============================================================================
 * Random mixed access
 *
 * ASCII has no random-access frame, so each item is issued as its own
 * single-element read or write.
 * ========================================================================== */

int plc_proto_random_read(PlcClient* client, const RandomReadItem* items,
                          uint16_t count, RandomReadResult* results) {
    for (uint16_t i = 0; i < count; i++) {
        if (items[i].isBit) {
            uint8_t v = 0;
            if (plc_proto_read_discrete(client, (uint8_t)items[i].deviceType,
                                        items[i].address, 1, &v) != 0) {
                results[i].success = 0;
                results[i].errorCode = (uint8_t)client->lastError;
                results[i].value = 0;
            } else {
                results[i].success = 1;
                results[i].errorCode = 0;
                results[i].value = v;
            }
            continue;
        }

        int dataSize = plc_device_data_size(items[i].deviceType, 0);
        if (dataSize == 4) {
            uint32_t v = 0;
            if (plc_proto_read_register_32(client, items[i].deviceType,
                                           items[i].address, &v) != 0) {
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
            if (plc_proto_read_register(client, items[i].deviceType,
                                        items[i].address, &v) != 0) {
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
    return 0;
}

int plc_proto_random_write(PlcClient* client, const RandomWriteItem* items,
                           uint16_t count) {
    for (uint16_t i = 0; i < count; i++) {
        if (items[i].isBit) {
            uint8_t v = items[i].value ? 1 : 0;
            if (plc_proto_write_discrete(client, (uint8_t)items[i].deviceType,
                                         items[i].address, 1, &v) != 0) {
                return -1;
            }
            continue;
        }

        int dataSize = plc_device_data_size(items[i].deviceType, 0);
        if (dataSize == 4) {
            if (plc_proto_write_register_32(client, items[i].deviceType,
                                            items[i].address,
                                            items[i].value) != 0) {
                return -1;
            }
        } else {
            if (plc_proto_write_register(client, items[i].deviceType,
                                         items[i].address,
                                         (uint16_t)items[i].value) != 0) {
                return -1;
            }
        }
    }
    return 0;
}

#endif /* FATEK_BUILD_ASCII */
