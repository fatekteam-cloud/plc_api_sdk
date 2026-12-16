/* ============================================================================
 * Address parser — M series (Binary protocol)
 *
 * Turns a textual address ("D100", "WX16", "DR200") into the numeric device
 * type and offset the protocol needs.
 *
 * Two things are validated here, and both used to be wrong:
 *
 *  1. RANGE. The old table was a copy of a small generic FATEK mapping
 *     (X/Y 0-255, M 0-4095, D/R/F 0-4095, ...) that has nothing to do with an
 *     M-series PLC. The real limits come from the WinProladder "Discrete &
 *     Register Allocation" dialog for the target CPU and were confirmed
 *     against the bench PLC at 192.168.0.9 by reading each device until the
 *     PLC answered 0x0A (illegal address).
 *
 *  2. ALIGNMENT. WX/WY/WM/WS/WT/WC address a *group* of 16 bit devices and
 *     DWX/DWY/DWM/DWS/DWT/DWC a group of 32, so only multiples of 16 / 32 are
 *     meaningful. DD/DR/DF/DRT/DRC overlay two consecutive 16-bit words, so
 *     they must start on an even word. The PLC itself accepts an unaligned
 *     address and returns the containing group, which silently reads or
 *     writes the wrong bits, so this has to be rejected client side.
 *
 * Range is checked against the allocation table, not against whatever the PLC
 * happens to answer: the bench CPU replies with 0x00 all the way up to D12000
 * and F65535, but only the addresses listed in the allocation are real memory.
 * ========================================================================== */

#include "address_parser.h"

#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

typedef struct {
    const char* prefix;
    uint32_t    type;
    bool        isBit;
    bool        is32Bit;
    uint32_t    maxAddr;    /* highest address the device really has          */
    uint32_t    alignment;  /* 1 = none, 2 = even word, 16 / 32 = group       */
} DeviceMapping;

/* Longest prefixes first: the parser walks the table in order and takes the
 * first match, so "DWX"/"DRT" must precede "D"/"DR", and "WX" must precede
 * "W". */
static const DeviceMapping deviceTable[] = {
    /* ---- 3-character prefixes (32-bit) ---- */
    {"DWX", DEVICE_TYPE_DWX, false, true,   992, 32},
    {"DWY", DEVICE_TYPE_DWY, false, true,   992, 32},
    {"DWM", DEVICE_TYPE_DWM, false, true, 25568, 32},
    {"DWS", DEVICE_TYPE_DWS, false, true,  3072, 32},
    {"DWT", DEVICE_TYPE_DWT, false, true,   992, 32},
    {"DWC", DEVICE_TYPE_DWC, false, true,  1248, 32},
    {"DRT", DEVICE_TYPE_DRT, false, true,  1022,  2},
    /* The allocation dialog claims DRC 0-1278, but this CPU answers 0x0A from
     * DRC256 up (verified on the bench unit). 254 is the last even address
     * whose two words (255, 256) are both inside the real 0-255 range. */
    {"DRC", DEVICE_TYPE_DRC, false, true,   254,  2},

    /* ---- 2-character prefixes ---- */
    {"WX",  DEVICE_TYPE_WX,  false, false,  1008, 16},
    {"WY",  DEVICE_TYPE_WY,  false, false,  1008, 16},
    {"WM",  DEVICE_TYPE_WM,  false, false, 25584, 16},
    {"WS",  DEVICE_TYPE_WS,  false, false,  3088, 16},
    {"WT",  DEVICE_TYPE_WT,  false, false,  1008, 16},
    {"WC",  DEVICE_TYPE_WC,  false, false,  1264, 16},
    {"RT",  DEVICE_TYPE_RT,  false, false,  1024,  1},
    {"RC",  DEVICE_TYPE_RC,  false, false,  1024,  1},
    {"DD",  DEVICE_TYPE_DD,  false, true,   7998,  2},
    {"DR",  DEVICE_TYPE_DR,  false, true,  47318,  2},
    {"DF",  DEVICE_TYPE_DF,  false, true,  32766,  2},

    /* ---- 1-character prefixes ---- */
    {"X",   DEVICE_TYPE_X,   true,  false,  1023,  1},
    {"Y",   DEVICE_TYPE_Y,   true,  false,  1023,  1},
    {"M",   DEVICE_TYPE_M,   true,  false, 25599,  1},
    {"S",   DEVICE_TYPE_S,   true,  false,  3103,  1},
    {"T",   DEVICE_TYPE_T,   true,  false,  1023,  1},
    {"C",   DEVICE_TYPE_C,   true,  false,  1279,  1},
    {"D",   DEVICE_TYPE_D,   false, false,  7999,  1},
    {"R",   DEVICE_TYPE_R,   false, false, 47319,  1},
    {"F",   DEVICE_TYPE_F,   false, false, 32767,  1},

    {NULL, 0, false, false, 0, 1}
};

/* Look up a table entry by device type code. */
static const DeviceMapping* find_by_type(uint32_t type) {
    for (const DeviceMapping* dev = deviceTable; dev->prefix != NULL; dev++) {
        if (dev->type == type) return dev;
    }
    return NULL;
}

/* Report a failure. Always leaves result->isValid == false. */
static int fail(ParsedAddress* result, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(result->errorMsg, sizeof(result->errorMsg), fmt, args);
    va_end(args);
    result->isValid = false;
    return -1;
}

/* ----------------------------------------------------------------------------
 * Type-code aliasing guard
 *
 * The Binary protocol encodes a device type as its ASCII letters: R is 0x52,
 * RC is 0x52 0x43, RT is 0x52 0x54. The address follows as two big-endian
 * bytes, so the frame for R<addr> is
 *
 *     01 52 <addrHi> <addrLo>
 *
 * The PLC parses the type by consuming bytes until it has a known code, then
 * reads two address bytes. When addrHi is itself a device letter the PLC
 * consumes it as part of the type and shifts the address by one byte: the
 * remaining bytes are <addrLo> and the first CRC byte. Measured on a real M
 * PLC:
 *
 *     R17152 -> 01 52 43 00 ...  read as RC<0x3F>  (0x3F = CRC low byte)
 *     R17153 -> 01 52 43 01 ...  read as RC<510>
 *     R21504 -> 01 52 54 00 ...  read as RT<...>
 *
 * The first two cases return 0x00 and a plausible-looking value, so the caller
 * gets silently wrong data instead of an error. The rest of the block returns
 * 0x0A or 0x04. Either way those addresses must be rejected here, because the
 * PLC cannot address them.
 *
 * This is derived from the device table rather than hard-coded: for each device
 * whose type code is a single byte, any address whose high byte equals the
 * SECOND character of a longer device code that starts with the same first
 * character is unreachable. R and F are the only devices with a maxAddr above
 * 0x4000, so in practice this hits R17152-17155 / R21504-21507 (silently wrong)
 * and the blocks around them.
 * -------------------------------------------------------------------------- */
static bool is_shadowed_by_type_code(const DeviceMapping* dev, unsigned long addr) {
    size_t prefixLen = strlen(dev->prefix);
    if (prefixLen != 1) return false;          /* only single-letter codes shift */

    unsigned hi = (unsigned)((addr >> 8) & 0xFF);
    if (hi == 0) return false;

    char first = dev->prefix[0];

    for (const DeviceMapping* other = deviceTable; other->prefix != NULL; other++) {
        if (strlen(other->prefix) != 2) continue;
        if (other->prefix[0] != first) continue;
        if ((unsigned char)other->prefix[1] != hi) continue;

        /* The PLC would consume this byte as the second half of `other`'s type
         * code, shifting the address. Reject it: the requested address does not
         * exist, and for the first few values the PLC answers 0x00 with data
         * from a different device. */
        return true;
    }
    return false;
}

int parse_plc_address(const char* addressStr, ParsedAddress* result) {
    if (!result) return -1;
    memset(result, 0, sizeof(*result));

    if (!addressStr) {
        return fail(result, "Address is NULL");
    }

    /* Skip surrounding whitespace: an address usually comes from a config file
     * or a UI field where a stray space is common and harmless. */
    const char* p = addressStr;
    while (*p == ' ' || *p == '\t') p++;

    if (*p == '\0') {
        return fail(result, "Address is empty");
    }

    /* Longest prefix wins. The table lists 3-character prefixes first, then
     * 2, then 1, so taking the first entry whose prefix matches gives the
     * longest match: "DRT10" hits DRT before DR, and "DWX0" hits DWX before D.
     * No nested loop over prefix lengths is needed. */
    const DeviceMapping* match = NULL;
    size_t prefixLen = 0;
    for (const DeviceMapping* dev = deviceTable; dev->prefix != NULL; dev++) {
        size_t len = strlen(dev->prefix);
        if (strncmp(p, dev->prefix, len) == 0) {
            match = dev;
            prefixLen = len;
            break;
        }
    }
    if (!match) {
        return fail(result, "Unknown device type in '%s' (expected a prefix such "
                            "as X, Y, M, S, T, C, D, R, F, WX, WM, DD, DR, DF, "
                            "DWX, DWM ...)", addressStr);
    }

    const char* numStr = p + prefixLen;

    if (!isdigit((unsigned char)*numStr)) {
        if (*numStr == '\0') {
            return fail(result, "'%s' has no address number after '%s'",
                        addressStr, match->prefix);
        }
        return fail(result, "Missing address number after '%s' in '%s'",
                    match->prefix, addressStr);
    }

    /* Digits only, then optional trailing whitespace, then end of string.
     * Doing this by hand instead of trusting strtol's endptr alone also
     * rejects "D10A" and "-D10", and stops "D1 0" from becoming 1. */
    const char* scan = numStr;
    while (isdigit((unsigned char)*scan)) scan++;

    const char* tail = scan;
    while (*tail == ' ' || *tail == '\t') tail++;
    if (*tail != '\0') {
        return fail(result, "Invalid characters after address number: '%s' "
                            "(in '%s')", tail, addressStr);
    }

    /* Convert with an explicit overflow check: the address is stored in a
     * uint16_t, and "D99999" must be a clean error rather than a wrap-around
     * to a valid-looking address. */
    unsigned long addr = 0;
    for (const char* d = numStr; d < scan; d++) {
        addr = addr * 10u + (unsigned long)(*d - '0');
        if (addr > 0xFFFFFFFFul) {
            return fail(result, "Address number too large in '%s'", addressStr);
        }
    }

    if (addr > match->maxAddr) {
        return fail(result, "Address %lu out of range for %s (valid: 0-%lu)",
                    addr, match->prefix, (unsigned long)match->maxAddr);
    }

    if (match->alignment > 1 && (addr % match->alignment) != 0) {
        return fail(result, "Address %s%lu is not aligned: %s requires a "
                            "multiple of %lu (e.g. %s0, %s%lu ...)",
                    match->prefix, addr, match->prefix,
                    (unsigned long)match->alignment, match->prefix,
                    match->prefix, (unsigned long)match->alignment);
    }

    /* Reject addresses the PLC cannot represent: see is_shadowed_by_type_code.
     * Without this the PLC shifts the address by one byte and, for the first few
     * values, answers 0x00 with data belonging to another device. */
    if (is_shadowed_by_type_code(match, addr)) {
        return fail(result, "Address %s%lu cannot be addressed by the Binary "
                            "protocol: the high byte 0x%02lX is the ASCII code of "
                            "'%c', which the PLC consumes as the second character "
                            "of the '%c%c' type code. The address would be silently "
                            "misread.",
                    match->prefix, addr, (unsigned long)((addr >> 8) & 0xFF),
                    (char)((addr >> 8) & 0xFF),
                    match->prefix[0], (char)((addr >> 8) & 0xFF));
    }

    result->deviceType  = match->type;
    result->address     = (uint16_t)addr;
    result->isBitDevice = match->isBit;
    result->is32Bit     = match->is32Bit;
    result->isValid     = true;
    result->errorMsg[0] = '\0';
    return 0;
}

bool is_valid_plc_address(const char* addressStr) {
    ParsedAddress result;
    return parse_plc_address(addressStr, &result) == 0 && result.isValid;
}

const char* get_device_type_name(uint32_t deviceType) {
    const DeviceMapping* dev = find_by_type(deviceType);
    return dev ? dev->prefix : "Unknown";
}

bool is_32bit_device_type(uint32_t deviceType) {
    const DeviceMapping* dev = find_by_type(deviceType);
    return dev ? dev->is32Bit : false;
}

uint32_t get_device_type_alignment(uint32_t deviceType) {
    const DeviceMapping* dev = find_by_type(deviceType);
    return dev ? dev->alignment : 0;
}

uint32_t get_device_type_max_address(uint32_t deviceType) {
    const DeviceMapping* dev = find_by_type(deviceType);
    return dev ? dev->maxAddr : 0;
}
