#ifndef FATEK_PROTOCOL_H
#define FATEK_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

// ==================== Protocol Constants ====================
#define FATEK_QUERY_HEADER      0x51
#define FATEK_RESPONSE_HEADER   0x52
#define FATEK_PROTOCOL_ID       0x10
#define FATEK_TERMINATOR_HIGH   0x55
#define FATEK_TERMINATOR_LOW    0xAA

// ==================== Command Codes ====================
typedef enum {
    CMD_SYSTEM_STATUS   = 0x40,
    CMD_RUN_STOP        = 0x41,
    CMD_SINGLE_DISCRETE = 0x42,
    CMD_READ_ENABLE     = 0x43,
    CMD_READ_DISCRETE   = 0x44,
    CMD_WRITE_DISCRETE  = 0x45,
    CMD_READ_REGISTER   = 0x46,
    CMD_WRITE_REGISTER  = 0x47,
    CMD_RANDOM_READ     = 0x48,
    CMD_RANDOM_WRITE    = 0x49,
    CMD_LOOPBACK        = 0x4E
    /* 0x53 (detail system status) is ASCII-only. It lives in
     * ascii_protocol/include/fatek_ascii_protocol.h as
     * FATEK_ASCII_CMD_DETAIL_STATUS / FATEK_ASCII_CMD_DETAIL_SYSTEM_STATUS. */
} FatekCommand;

// ==================== Error Codes ====================
typedef enum {
    ERR_NO_ERROR                = 0x00,
    ERR_ILLEGAL_VALUE           = 0x02,
    ERR_ILLEGAL_FORMAT          = 0x04,
    ERR_CHECKSUM_ERROR          = 0x05,
    ERR_ID_MISMATCH             = 0x06,
    ERR_SYNTAX_ERROR            = 0x07,
    ERR_FUNCTION_NOT_SUPPORTED  = 0x09,
    ERR_ILLEGAL_ADDRESS         = 0x0A
} FatekErrorCode;

// ==================== Public Functions ====================

/**
 * @brief Build a query frame for sending to PLC
 */
int fatek_build_query(uint8_t stationId, uint8_t command, 
                      const uint8_t* data, size_t dataLen,
                      uint8_t** outFrame);

/**
 * @brief Parse a response frame from PLC
 */
int fatek_parse_response(const uint8_t* frame, size_t frameLen,
                         uint8_t* outStationId, uint8_t* outCommand,
                         uint8_t* outError, uint8_t** outData, 
                         size_t* outDataLen);

// ==================== Public Functions ====================

/**
 * @brief Calculate CRC16-Modbus checksum
 * @param data Input data
 * @param len Data length
 * @return CRC16 value
 */
uint16_t fatek_calculate_crc(const uint8_t* data, size_t len);

/**
 * @brief Verify frame CRC
 */
int fatek_verify_crc(const uint8_t* frame, size_t frameLen);

/**
 * @brief Get error code description string
 */
const char* fatek_error_string(uint8_t errorCode);

#ifdef __cplusplus
}
#endif

#endif // FATEK_PROTOCOL_H