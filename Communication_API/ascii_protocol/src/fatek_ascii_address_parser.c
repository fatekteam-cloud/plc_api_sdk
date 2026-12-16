#include "fatek_ascii_address_parser.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>

typedef struct {
    const char* prefix;
    uint32_t    type;
    int         isBit;
    int         minAddr;
    int         maxAddr;
    int         width;      /* digits after prefix */
    int         alignment;  /* 1 = none, 8 = word overlay, 16 = double-word overlay */
} AsciiDeviceMap;

/* Longest prefixes first so 3-char and 2-char prefixes are matched before
 * 1-char prefixes (e.g. "DWX" before "D").
 *
 * The ranges below are the CPU allocation for the bench FBs-40MAT2 (MA CPU)
 * as shown in WinProladder "裝置及暫存器之配置", not the protocol's maximum
 * ("FATEK PLC largest boundary" in ASCII_Protocol.pdf p3, which is
 * X/Y/M/S/T/C 9999, WX..WC 9984, DW* 9968, RT/RC 9999, DRT/DRC 9998,
 * R/D/F 65535, DR/DD/DF 65534). The CPU allocation is what actually exists on
 * the target, so the string-address API validates against it; callers that
 * need an address outside the allocation use the numeric API
 * (plc_client_read_register_ex / plc_client_write_register_ex and friends),
 * which takes the device type and offset directly and does no range check.
 *
 * Word/double-word devices are derived from their bit-device allocation: a
 * word view address is the first bit of the group it covers, so the highest
 * valid start is the last multiple of the group size whose whole group stays
 * inside the bit range.
 *   WX/WY/WT/WC 0-248   (8 bits per word, 248 covers 248-255)
 *   WM          0-1904  (8 bits per word, 1904 covers M1904-M1911)
 *   WS          0-992   (8 bits per word, 992 covers S992-S999)
 *   DWX/DWY/DWT/DWC 0-240  (16 bits per double word, 240 covers 240-255)
 *   DWM         0-1888  (16 bits per double word, 1888 covers M1888-M1903)
 *   DWS         0-976   (16 bits per double word, 976 covers S976-S991)
 * RT/RC/DRT/DRC are not listed in the CPU allocation dialog; the protocol
 * limits are kept for them so a valid address is never rejected on a guess.
 *
 * Alignment follows ASCII_Protocol.pdf p4: a word view of discrete devices
 * ("WX", "DWX") must start at a multiple of 8, and a double-word view at a
 * multiple of 16. The PLC itself accepts an unaligned address and silently
 * returns the containing group, so this has to be rejected client side.
 * DD/DR/DF are word-addressed (DDn = Dn low + D(n+1) high) and an odd address
 * is a defined, non-overlapping read of the two words starting there, so they
 * carry no alignment constraint.
 */
static const AsciiDeviceMap ASCII_DEVICE_MAP[] = {
    /* --- 3-character prefixes (32-bit) --- */
    { "DWX", 0x445758, 0, 0,  240, 4, 16 },
    { "DWY", 0x445759, 0, 0,  240, 4, 16 },
    { "DWM", 0x44574D, 0, 0, 1888, 4, 16 },
    { "DWS", 0x445753, 0, 0,  976, 4, 16 },
    { "DWT", 0x445754, 0, 0,  240, 4, 16 },
    { "DWC", 0x445743, 0, 0,  240, 4, 16 },
    { "DRT", 0x445254, 0, 0, 9998, 4,  1 },
    { "DRC", 0x445243, 0, 0, 9998, 4,  1 },

    /* --- 2-character prefixes --- */
    { "WX",  0x5758,   0, 0,  248, 4,  8 },
    { "WY",  0x5759,   0, 0,  248, 4,  8 },
    { "WM",  0x574D,   0, 0, 1904, 4,  8 },
    { "WS",  0x5753,   0, 0,  992, 4,  8 },
    { "WT",  0x5754,   0, 0,  248, 4,  8 },
    { "WC",  0x5743,   0, 0,  248, 4,  8 },
    { "RT",  0x5254,   0, 0, 9999, 4,  1 },
    { "RC",  0x5243,   0, 0, 9999, 4,  1 },
    { "DR",  0x4452,   0, 0, 8070, 5,  1 },
    { "DD",  0x4444,   0, 0, 4094, 5,  1 },
    { "DF",  0x4446,   0, 0, 8070, 5,  1 },

    /* --- 1-character prefixes --- */
    { "X",   0x58,     1, 0,  255, 4,  1 },
    { "Y",   0x59,     1, 0,  255, 4,  1 },
    { "M",   0x4D,     1, 0, 1911, 4,  1 },
    { "S",   0x53,     1, 0,  999, 4,  1 },
    { "T",   0x54,     1, 0,  255, 4,  1 },
    { "C",   0x43,     1, 0,  255, 4,  1 },
    { "R",   0x52,     0, 0, 8071, 5,  1 },
    { "D",   0x44,     0, 0, 4095, 5,  1 },
    { "F",   0x46,     0, 0, 8071, 5,  1 },

    { NULL,  0,        0, 0, 0,    0,  1 }
};

/* Record a reason into the caller's buffer when one was supplied. */
static void set_error(char* error, size_t errorSize, const char* fmt, ...) {
    va_list args;
    if (!error || errorSize == 0) return;
    va_start(args, fmt);
    vsnprintf(error, errorSize, fmt, args);
    va_end(args);
}

int fatek_ascii_parse_address_ex(const char* asciiAddr, uint32_t* deviceType,
                                 uint16_t* address, int* isBit,
                                 char* error, size_t errorSize) {
    if (error && errorSize > 0) error[0] = 0;
    if (!asciiAddr || !deviceType || !address || !isBit) {
        set_error(error, errorSize, "Invalid argument: NULL pointer");
        return -1;
    }

    /* Try longest prefixes first */
    for (int prefixLen = 3; prefixLen >= 1; prefixLen--) {
        for (const AsciiDeviceMap* dev = ASCII_DEVICE_MAP; dev->prefix != NULL; dev++) {
            if ((int)strlen(dev->prefix) != prefixLen) continue;

            if (strncmp(asciiAddr, dev->prefix, prefixLen) == 0) {
                const char* numStr = asciiAddr + prefixLen;

                if (!isdigit((unsigned char)numStr[0])) {
                    set_error(error, errorSize,
                              "Invalid address format: '%s'", asciiAddr);
                    return -1;
                }

                char* endptr;
                long addr = strtol(numStr, &endptr, 10);
                if (*endptr != '\0') {
                    set_error(error, errorSize,
                              "Invalid address format: '%s'", asciiAddr);
                    return -1;
                }
                if (addr < dev->minAddr || addr > dev->maxAddr) {
                    set_error(error, errorSize,
                              "Address %ld out of range for %s (valid: %d-%d)",
                              addr, dev->prefix, dev->minAddr, dev->maxAddr);
                    return -1;
                }
                if (dev->alignment > 1 && (addr % dev->alignment) != 0) {
                    set_error(error, errorSize,
                              "Address %s%ld is not aligned: %s requires a "
                              "multiple of %d (e.g. %s0, %s%d ...)",
                              dev->prefix, addr, dev->prefix, dev->alignment,
                              dev->prefix, dev->prefix, dev->alignment);
                    return -1;
                }

                *deviceType = dev->type;
                *address = (uint16_t)addr;
                *isBit = dev->isBit;
                return 0;
            }
        }
    }
    set_error(error, errorSize, "Invalid address format: '%s'", asciiAddr);
    return -1;
}

int fatek_ascii_parse_address(const char* asciiAddr, uint32_t* deviceType,
                              uint16_t* address, int* isBit) {
    return fatek_ascii_parse_address_ex(asciiAddr, deviceType, address, isBit,
                                        NULL, 0);
}

int fatek_ascii_format_address(char* buffer, size_t bufferSize,
                               uint32_t deviceType, uint16_t address, int isBit) {
    if (!buffer || bufferSize == 0) return -1;

    const AsciiDeviceMap* found = NULL;
    for (const AsciiDeviceMap* dev = ASCII_DEVICE_MAP; dev->prefix != NULL; dev++) {
        if (dev->type == deviceType && dev->isBit == isBit) {
            found = dev;
            break;
        }
    }
    if (!found) return -1;

    int result = snprintf(buffer, bufferSize, "%s%0*d",
                          found->prefix, found->width, address);
    if (result < 0 || (size_t)result >= bufferSize) return -1;
    return 0;
}

const char* fatek_ascii_get_prefix(uint32_t deviceType, int isBit) {
    for (const AsciiDeviceMap* dev = ASCII_DEVICE_MAP; dev->prefix != NULL; dev++) {
        if (dev->type == deviceType && dev->isBit == isBit) return dev->prefix;
    }
    return NULL;
}

int fatek_ascii_get_address_width(uint32_t deviceType, int isBit) {
    for (const AsciiDeviceMap* dev = ASCII_DEVICE_MAP; dev->prefix != NULL; dev++) {
        if (dev->type == deviceType && dev->isBit == isBit) return dev->width;
    }
    return -1;
}

int fatek_ascii_get_device_alignment(uint32_t deviceType, int isBit) {
    for (const AsciiDeviceMap* dev = ASCII_DEVICE_MAP; dev->prefix != NULL; dev++) {
        if (dev->type == deviceType && dev->isBit == isBit) return dev->alignment;
    }
    return 1;
}
