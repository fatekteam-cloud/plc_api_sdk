#ifndef ADDRESS_PARSER_H
#define ADDRESS_PARSER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Device type codes — M series (Binary protocol)
 *
 * These are the numeric values the Binary protocol puts on the wire, not an
 * arbitrary enum: a 1-byte device type (X, Y, M, S, T, C, D, R, F), a 2-byte
 * one (WX ... RC, DD, DR, DF) or a 3-byte one (DWX ... DRC). They are built
 * from the protocol manual's "類型碼" table, so
 *     WX = 'W'<<8 | 'X'      DD = 'D'<<8 | 'D'      DWX = 'D'<<16|'W'<<8|'X'
 * ========================================================================== */

/* Bit devices */
#define DEVICE_TYPE_X   0x58
#define DEVICE_TYPE_Y   0x59
#define DEVICE_TYPE_M   0x4D
#define DEVICE_TYPE_S   0x53
#define DEVICE_TYPE_T   0x54
#define DEVICE_TYPE_C   0x43

/* 16-bit Register devices */
#define DEVICE_TYPE_D   0x44
#define DEVICE_TYPE_R   0x52
#define DEVICE_TYPE_F   0x46

/* 16-bit Word devices */
#define DEVICE_TYPE_WX  0x5758
#define DEVICE_TYPE_WY  0x5759
#define DEVICE_TYPE_WM  0x574D
#define DEVICE_TYPE_WS  0x5753   /* Word Step */
#define DEVICE_TYPE_WT  0x5754   /* Word Timer */
#define DEVICE_TYPE_WC  0x5743   /* Word Counter */
#define DEVICE_TYPE_RT  0x5254   /* Retentive Timer */
#define DEVICE_TYPE_RC  0x5243   /* Retentive Counter */

/* 32-bit Double Word devices */
#define DEVICE_TYPE_DD  0x4444
#define DEVICE_TYPE_DR  0x4452
#define DEVICE_TYPE_DF  0x4446

/* 32-bit Double Word for Word types */
#define DEVICE_TYPE_DWX 0x445758
#define DEVICE_TYPE_DWY 0x445759
#define DEVICE_TYPE_DWM 0x44574D
#define DEVICE_TYPE_DWS 0x445753
#define DEVICE_TYPE_DWT 0x445754
#define DEVICE_TYPE_DWC 0x445743

/* 32-bit Double Word Timer/Counter registers */
#define DEVICE_TYPE_DRT 0x445254  /* Double Retentive Timer */
#define DEVICE_TYPE_DRC 0x445243  /* Double Retentive Counter */

/* ============================================================================
 * Parsed address
 * ========================================================================== */

typedef struct {
    uint32_t deviceType;     /* one of the DEVICE_TYPE_* codes above          */
    uint16_t address;        /* numeric part, already range/alignment checked */
    bool     isBitDevice;    /* true for X/Y/M/S/T/C                          */
    bool     is32Bit;        /* true for DD/DR/DF/DWX..DRC (two words wide)   */
    bool     isValid;        /* false when parsing failed                     */
    char     errorMsg[256];  /* why parsing failed, empty on success          */
} ParsedAddress;

/* Parse "D100", "WX16", "DR200" into a ParsedAddress.
 *
 * Accepts an optional run of spaces before and after the token, and the device
 * prefix in either case. The numeric part must be a plain non-negative decimal
 * integer with nothing after it.
 *
 * On success returns 0 and fills every field, including isValid = true.
 * On failure returns -1, leaves isValid = false and fills errorMsg with a
 * message that names the offending input and the reason.
 *
 * The address is validated against the device's real range for the M series
 * AND against the device's alignment rule:
 *   - WX/WY/WM/WS/WT/WC must be a multiple of 16
 *   - DWX/DWY/DWM/DWS/DWT/DWC must be a multiple of 32
 *   - DD/DR/DF/DRT/DRC must be even (they overlay two 16-bit words)
 */
int parse_plc_address(const char* addressStr, ParsedAddress* result);

/* Convenience wrapper: true only when the address parses and is valid. */
bool is_valid_plc_address(const char* addressStr);

/* "D", "WX", "DWX", ... or "Unknown". */
const char* get_device_type_name(uint32_t deviceType);

/* true when the device is a 32-bit (two-word) device. */
bool is_32bit_device_type(uint32_t deviceType);

/* Required address multiple: 1 (no constraint), 2, 16 or 32. */
uint32_t get_device_type_alignment(uint32_t deviceType);

/* Highest address the device supports, or 0 when the type is unknown. */
uint32_t get_device_type_max_address(uint32_t deviceType);

#ifdef __cplusplus
}
#endif

#endif /* ADDRESS_PARSER_H */
