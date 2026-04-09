#ifndef FATEK_CRC_H
#define FATEK_CRC_H

#include <stdint.h>
#include <stddef.h>

uint16_t fatek_crc16_modbus(const uint8_t* data, size_t len);

#endif