#ifndef FATEK_ASCII_PROTOCOL_H
#define FATEK_ASCII_PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ==================== Frame constants ==================== */

#define FATEK_ASCII_STX             0x02
#define FATEK_ASCII_ETX             0x03
#define FATEK_ASCII_MAX_DATA        500
#define FATEK_ASCII_STATION_LEN     2
#define FATEK_ASCII_CMD_LEN         2
#define FATEK_ASCII_LRC_LEN         2
#define FATEK_ASCII_MIN_FRAME_LEN   7      /* STX+STN(2)+CMD(2)+ERR(1)+LRC(2)+ETX */
#define FATEK_ASCII_STATION_MAX     254    /* 0xFE */

/* ==================== Command codes (ASCII strings) ==================== */

#define FATEK_ASCII_CMD_SYSTEM_STATUS   "40"
#define FATEK_ASCII_CMD_RUN_STOP        "41"
#define FATEK_ASCII_CMD_SINGLE_DISCRETE "42"
#define FATEK_ASCII_CMD_READ_ENABLE     "43"
#define FATEK_ASCII_CMD_READ_DISCRETE   "44"
#define FATEK_ASCII_CMD_WRITE_DISCRETE  "45"
#define FATEK_ASCII_CMD_READ_REGISTER   "46"
#define FATEK_ASCII_CMD_WRITE_REGISTER  "47"
#define FATEK_ASCII_CMD_RANDOM_READ     "48"
#define FATEK_ASCII_CMD_RANDOM_WRITE    "49"
#define FATEK_ASCII_CMD_LOOPBACK        "4E"
#define FATEK_ASCII_CMD_DETAIL_STATUS   "53"

/* ==================== Error codes (ASCII characters) ==================== */

#define FATEK_ASCII_ERR_NO_ERROR        '0'
#define FATEK_ASCII_ERR_ILLEGAL_VALUE   '2'
#define FATEK_ASCII_ERR_ILLEGAL_FORMAT  '4'
#define FATEK_ASCII_ERR_CHECKSUM_ERROR  '5'
#define FATEK_ASCII_ERR_ID_MISMATCH     '6'
#define FATEK_ASCII_ERR_SYNTAX_ERROR    '7'
#define FATEK_ASCII_ERR_FUNC_NOT_SUPP   '9'
#define FATEK_ASCII_ERR_ILLEGAL_ADDR    'A'

/* ==================== API ==================== */
int fatek_ascii_build_query(uint8_t stationId, const char* command,
                            const char* data, uint8_t** outFrame, size_t* outLen);


int fatek_ascii_parse_response(const uint8_t* frame, size_t frameLen,
                               uint8_t* stationId, char* command,
                               char* error, char** outData, size_t* outDataLen);
int fatek_ascii_verify_frame(const uint8_t* frame, size_t frameLen);
const char* fatek_ascii_error_string(char errorCode);
int fatek_ascii_format_station(uint8_t stationId, char* buffer);
int fatek_ascii_parse_station(const char* buffer, uint8_t* stationId);

#ifdef __cplusplus
}
#endif

#endif /* FATEK_ASCII_PROTOCOL_H */