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

/* Command codes as numeric values, for callers that dispatch on the byte
 * instead of the two-character string. 0x53 (detail system status) is an
 * ASCII-protocol-only command: the Binary (M-series) command set ends at
 * 0x4E, so this enum deliberately lives here and not in fatek_protocol.h. */
typedef enum {
    FATEK_ASCII_CMD_NUM_SYSTEM_STATUS   = 0x40,
    FATEK_ASCII_CMD_NUM_RUN_STOP        = 0x41,
    FATEK_ASCII_CMD_NUM_SINGLE_DISCRETE = 0x42,
    FATEK_ASCII_CMD_NUM_READ_ENABLE     = 0x43,
    FATEK_ASCII_CMD_NUM_READ_DISCRETE   = 0x44,
    FATEK_ASCII_CMD_NUM_WRITE_DISCRETE  = 0x45,
    FATEK_ASCII_CMD_NUM_READ_REGISTER   = 0x46,
    FATEK_ASCII_CMD_NUM_WRITE_REGISTER  = 0x47,
    FATEK_ASCII_CMD_NUM_RANDOM_READ     = 0x48,
    FATEK_ASCII_CMD_NUM_RANDOM_WRITE    = 0x49,
    FATEK_ASCII_CMD_NUM_LOOPBACK        = 0x4E,
    FATEK_ASCII_CMD_NUM_DETAIL_STATUS   = 0x53
} FatekAsciiCommand;

/* ==================== Detail system status (command "53") ==================== */

/* A command-53 response carries 64 status bytes (STATUS 1 .. STATUS 64).
 * The byte order below follows FATEK Appendix 1, section 1.4.2. */
#define FATEK_ASCII_DETAIL_STATUS_BYTES 64

/* STATUS 1 bit assignments. */
#define FATEK_ASCII_DETAIL_RUN_STOP         0x01
#define FATEK_ASCII_DETAIL_BATTERY_LOW      0x02  /* reserved on FBs, BAT LOW on M */
#define FATEK_ASCII_DETAIL_CHECKSUM_ERROR   0x04
#define FATEK_ASCII_DETAIL_MEMORY_PACK      0x08
#define FATEK_ASCII_DETAIL_WDT_TIMEOUT      0x10
#define FATEK_ASCII_DETAIL_ID_SET           0x20
#define FATEK_ASCII_DETAIL_EMERGENCY_STOP   0x40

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

/**
 * @brief Build a command-"53" (detail system status) query frame.
 *
 * The query has no data field: STX + STN(2) + "53" + LRC(2) + ETX.
 * For station 1 this produces 02 30 31 35 33 43 42 03.
 *
 * @param stationId  Slave station number (1..254).
 * @param outFrame   Receives a malloc()ed frame; the caller must free() it.
 * @param outLen     Receives the frame length in bytes.
 * @return 0 on success, -1 on invalid arguments or allocation failure.
 */
int fatek_ascii_build_detail_status_query(uint8_t stationId,
                                          uint8_t** outFrame, size_t* outLen);

#ifdef __cplusplus
}
#endif

#endif /* FATEK_ASCII_PROTOCOL_H */