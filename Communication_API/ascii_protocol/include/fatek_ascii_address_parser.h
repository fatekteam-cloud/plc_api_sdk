#ifndef FATEK_ASCII_ADDRESS_PARSER_H
#define FATEK_ASCII_ADDRESS_PARSER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int fatek_ascii_parse_address(const char* asciiAddr, uint32_t* deviceType,
                              uint16_t* address, int* isBit);

int fatek_ascii_format_address(char* buffer, size_t bufferSize,
                               uint32_t deviceType, uint16_t address, int isBit);
const char* fatek_ascii_get_prefix(uint32_t deviceType, int isBit);
int fatek_ascii_get_address_width(uint32_t deviceType, int isBit);

#ifdef __cplusplus
}
#endif

#endif /* FATEK_ASCII_ADDRESS_PARSER_H */