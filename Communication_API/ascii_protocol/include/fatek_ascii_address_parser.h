#ifndef FATEK_ASCII_ADDRESS_PARSER_H
#define FATEK_ASCII_ADDRESS_PARSER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Parse "D00012" / "WX0008" / "DD00010" into device type, address and
 * bit/word flag. The address is checked against the CPU allocation for the
 * bench FBs-40MAT2 (see the table in fatek_ascii_address_parser.c) and against
 * the ASCII alignment rule (WX/WY/WM/WS/WT/WC a multiple of 8, DW* a multiple
 * of 16). Returns 0 on success, -1 on failure. */
int fatek_ascii_parse_address(const char* asciiAddr, uint32_t* deviceType,
                              uint16_t* address, int* isBit);

/* Same as fatek_ascii_parse_address, but writes the reason for a failure into
 * `error` (when non-NULL and errorSize > 0) instead of only returning -1. */
int fatek_ascii_parse_address_ex(const char* asciiAddr, uint32_t* deviceType,
                                 uint16_t* address, int* isBit,
                                 char* error, size_t errorSize);

int fatek_ascii_format_address(char* buffer, size_t bufferSize,
                               uint32_t deviceType, uint16_t address, int isBit);
const char* fatek_ascii_get_prefix(uint32_t deviceType, int isBit);
int fatek_ascii_get_address_width(uint32_t deviceType, int isBit);

/* Required address multiple for the device: 1 (none), 8 (word view of discrete
 * devices) or 16 (double-word view). Returns 1 for an unknown type. */
int fatek_ascii_get_device_alignment(uint32_t deviceType, int isBit);

#ifdef __cplusplus
}
#endif

#endif /* FATEK_ASCII_ADDRESS_PARSER_H */
