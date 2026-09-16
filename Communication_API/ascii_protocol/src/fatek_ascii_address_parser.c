#include "fatek_ascii_address_parser.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

typedef struct {
    const char* prefix;
    uint32_t    type;
    int         isBit;
    int         minAddr;
    int         maxAddr;
    int         width;      /* digits after prefix */
} AsciiDeviceMap;

/* Longest prefixes first so 3-char and 2-char prefixes are matched before
 * 1-char prefixes (e.g. "DWX" before "D"). */
static const AsciiDeviceMap ASCII_DEVICE_MAP[] = {
    /* --- 3-character prefixes (32-bit) --- */
    { "DWX", 0x445758, 0, 0,  9968, 4 },
    { "DWY", 0x445759, 0, 0,  9968, 4 },
    { "DWM", 0x44574D, 0, 0,  9968, 4 },
    { "DWS", 0x445753, 0, 0,  9968, 4 },
    { "DWT", 0x445754, 0, 0,  9968, 4 },
    { "DWC", 0x445743, 0, 0,  9968, 4 },
    { "DRT", 0x445254, 0, 0,  9998, 4 },
    { "DRC", 0x445243, 0, 0,  9998, 4 },

    /* --- 2-character prefixes --- */
    { "WX",  0x5758,   0, 0,  9984, 4 },
    { "WY",  0x5759,   0, 0,  9984, 4 },
    { "WM",  0x574D,   0, 0,  9984, 4 },
    { "WS",  0x5753,   0, 0,  9984, 4 },
    { "WT",  0x5754,   0, 0,  9984, 4 },
    { "WC",  0x5743,   0, 0,  9984, 4 },
    { "RT",  0x5254,   0, 0,  9999, 4 },
    { "RC",  0x5243,   0, 0,  9999, 4 },
    { "DR",  0x4452,   0, 0, 65534, 5 },
    { "DD",  0x4444,   0, 0, 65534, 5 },
    { "DF",  0x4446,   0, 0, 65534, 5 },

    /* --- 1-character prefixes --- */
    { "X",   0x58,     1, 0,  9999, 4 },
    { "Y",   0x59,     1, 0,  9999, 4 },
    { "M",   0x4D,     1, 0,  9999, 4 },
    { "S",   0x53,     1, 0,  9999, 4 },
    { "T",   0x54,     1, 0,  9999, 4 },
    { "C",   0x43,     1, 0,  9999, 4 },
    { "R",   0x52,     0, 0, 65535, 5 },
    { "D",   0x44,     0, 0, 65535, 5 },
    { "F",   0x46,     0, 0, 65535, 5 },

    { NULL,  0,        0, 0, 0,    0 }
};

int fatek_ascii_parse_address(const char* asciiAddr, uint32_t* deviceType,
                              uint16_t* address, int* isBit) {
    if (!asciiAddr || !deviceType || !address || !isBit) return -1;

    /* Try longest prefixes first */
    for (int prefixLen = 3; prefixLen >= 1; prefixLen--) {
        for (const AsciiDeviceMap* dev = ASCII_DEVICE_MAP; dev->prefix != NULL; dev++) {
            if ((int)strlen(dev->prefix) != prefixLen) continue;

            if (strncmp(asciiAddr, dev->prefix, prefixLen) == 0) {
                const char* numStr = asciiAddr + prefixLen;

                if (!isdigit((unsigned char)numStr[0])) return -1;

                char* endptr;
                long addr = strtol(numStr, &endptr, 10);
                if (*endptr != '\0') return -1;
                if (addr < dev->minAddr || addr > dev->maxAddr) return -1;

                *deviceType = dev->type;
                *address = (uint16_t)addr;
                *isBit = dev->isBit;
                return 0;
            }
        }
    }
    return -1;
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