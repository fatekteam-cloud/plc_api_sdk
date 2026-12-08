#ifndef PLC_CLIENT_ASCII_H
#define PLC_CLIENT_ASCII_H

/* ============================================================================
 * FATEK PLC client library - ASCII protocol (FBs series)
 *
 * Include this header instead of plc_client.h when building against the ASCII
 * protocol stack (ascii_protocol). It pulls in the protocol-neutral API and
 * then adds the ASCII-specific pieces.
 *
 * The Binary counterpart is plc_client_binary.h. A translation unit includes
 * exactly one of them; the two are never combined in a single build.
 * ========================================================================== */

#include "plc_client.h"

/* Build identity. Kept here (not in plc_client.h) so the neutral header stays
 * free of protocol-specific definitions. */
#define FATEK_BUILD_NAME "ASCII (FBs Series)"
#define FATEK_BUILD_ID   1

/* ASCII command codes (FATEK_ASCII_CMD_*), frame constants and LRC helpers. */
#include "fatek_ascii_protocol.h"

/* ============================================================================
 * Error codes
 *
 * The Binary header gets these from packet_maker. The ASCII stack reports
 * errors as characters, so the numeric equivalents the client library exposes
 * are declared here. fatek_error_string() is provided by the ASCII build.
 * ========================================================================== */
#define ERR_NO_ERROR                0x00
#define ERR_ILLEGAL_VALUE           0x02
#define ERR_ILLEGAL_FORMAT          0x04
#define ERR_CHECKSUM_ERROR          0x05
#define ERR_ID_MISMATCH             0x06
#define ERR_SYNTAX_ERROR            0x07
#define ERR_FUNCTION_NOT_SUPPORTED  0x09
#define ERR_ILLEGAL_ADDRESS         0x0A

#ifdef __cplusplus
extern "C" {
#endif

const char* fatek_error_string(uint8_t errorCode);

#ifdef __cplusplus
}
#endif

/* ============================================================================
 * Detail system status (command "53", ASCII only)
 *
 * Command "53" reads a 64-byte detailed status block that describes the PLC
 * model, firmware and memory layout. It is an ASCII (FBs series) command: the
 * Binary (M series) command set ends at 0x4E, so this API exists only here.
 * ========================================================================== */
#ifdef __cplusplus
extern "C" {
#endif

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

#ifdef __cplusplus
}
#endif

#endif /* PLC_CLIENT_ASCII_H */
