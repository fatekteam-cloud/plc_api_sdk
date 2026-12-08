#include "fatek_ascii_protocol.h"
#include "fatek_lrc.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

int fatek_ascii_format_station(uint8_t stationId, char* buffer) {
    if (!buffer) return -1;
    if (stationId == 0 || stationId > FATEK_ASCII_STATION_MAX) return -1;
    sprintf(buffer, "%02X", stationId);
    return 0;
}

int fatek_ascii_parse_station(const char* buffer, uint8_t* stationId) {
    if (!buffer || !stationId) return -1;
    if (strlen(buffer) != 2) return -1;
    if (!isxdigit((unsigned char)buffer[0]) ||
        !isxdigit((unsigned char)buffer[1])) return -1;

    long val = strtol(buffer, NULL, 16);
    if (val <= 0 || val > FATEK_ASCII_STATION_MAX) return -1;

    *stationId = (uint8_t)val;
    return 0;
}

int fatek_ascii_build_query(uint8_t stationId, const char* command,
                            const char* data, uint8_t** outFrame, size_t* outLen) {
    if (!command || !outFrame || !outLen) return -1;
    if (stationId == 0 || stationId > FATEK_ASCII_STATION_MAX) return -1;

    if (strlen(command) != 2) return -1;
    if (!isxdigit((unsigned char)command[0]) ||
        !isxdigit((unsigned char)command[1])) return -1;

    char stn[3] = {0};
    if (fatek_ascii_format_station(stationId, stn) != 0) return -1;

    size_t dataLen = data ? strlen(data) : 0;
    if (dataLen > FATEK_ASCII_MAX_DATA) return -1;

    /* STX(1) + STN(2) + CMD(2) + DATA(n) + LRC(2) + ETX(1) */
    size_t totalLen = 1 + 2 + 2 + dataLen + 2 + 1;

    uint8_t* frame = (uint8_t*)malloc(totalLen);
    if (!frame) return -1;

    size_t pos = 0;
    frame[pos++] = FATEK_ASCII_STX;
    frame[pos++] = (uint8_t)stn[0];
    frame[pos++] = (uint8_t)stn[1];
    frame[pos++] = (uint8_t)command[0];
    frame[pos++] = (uint8_t)command[1];

    if (data && dataLen > 0) {
        memcpy(frame + pos, data, dataLen);
        pos += dataLen;
    }

    /* Compute checksum over ALL bytes from STX through end of DATA.
     * The STX byte (frame[0]) is included — this matches FATEK Appendix 1. */
    char lrc[3] = {0};
    if (fatek_lrc_calculate(frame, pos, lrc) != 0) {
        free(frame);
        return -1;
    }

    frame[pos++] = (uint8_t)lrc[0];
    frame[pos++] = (uint8_t)lrc[1];
    frame[pos++] = FATEK_ASCII_ETX;

    *outFrame = frame;
    *outLen = pos;
    return 0;
}

int fatek_ascii_build_detail_status_query(uint8_t stationId,
                                          uint8_t** outFrame, size_t* outLen) {
    if (!outFrame || !outLen) return -1;
    /* Command "53" takes no data field, so this is just the generic builder
     * with a fixed command string. Kept as a named entry point because the
     * command is ASCII-only and callers should not have to hard-code "53". */
    return fatek_ascii_build_query(stationId, FATEK_ASCII_CMD_DETAIL_STATUS,
                                   NULL, outFrame, outLen);
}

int fatek_ascii_verify_frame(const uint8_t* frame, size_t frameLen) {
    if (!frame || frameLen < FATEK_ASCII_MIN_FRAME_LEN) return -1;
    if (frame[0] != FATEK_ASCII_STX) return 0;
    if (frame[frameLen - 1] != FATEK_ASCII_ETX) return 0;
    return fatek_lrc_verify(frame, frameLen);
}

int fatek_ascii_parse_response(const uint8_t* frame, size_t frameLen,
                               uint8_t* stationId, char* command,
                               char* error, char** outData, size_t* outDataLen) {
    if (outData)    *outData = NULL;
    if (outDataLen) *outDataLen = 0;

    if (!frame || frameLen < FATEK_ASCII_MIN_FRAME_LEN) return -1;

    int v = fatek_ascii_verify_frame(frame, frameLen);
    if (v != 1) return -1;

    /* Layout:
     *   frame[0]              = STX
     *   frame[1..2]           = STN
     *   frame[3..4]           = CMD
     *   frame[5]              = ERR
     *   frame[6 .. N-4]       = DATA
     *   frame[N-3 .. N-2]     = LRC
     *   frame[N-1]            = ETX
     */
    if (stationId) {
        char stn[3] = { (char)frame[1], (char)frame[2], '\0' };
        if (fatek_ascii_parse_station(stn, stationId) != 0) return -1;
    }

    if (command) {
        command[0] = (char)frame[3];
        command[1] = (char)frame[4];
        command[2] = '\0';
    }

    if (error) {
        *error = (char)frame[5];
    }

    if (outData && outDataLen) {
        size_t dataStart = 6;
        size_t dataEnd   = frameLen - 3;    /* exclude LRC(2) and ETX(1) */
        size_t dataLen   = (dataEnd > dataStart) ? (dataEnd - dataStart) : 0;

        if (dataLen > 0) {
            char* buf = (char*)malloc(dataLen + 1);
            if (!buf) return -1;
            memcpy(buf, frame + dataStart, dataLen);
            buf[dataLen] = '\0';
            *outData = buf;
            *outDataLen = dataLen;
        }
    }

    return 0;
}

const char* fatek_ascii_error_string(char errorCode) {
    switch (errorCode) {
        case FATEK_ASCII_ERR_NO_ERROR:       return "No error";
        case FATEK_ASCII_ERR_ILLEGAL_VALUE:  return "Illegal value";
        case FATEK_ASCII_ERR_ILLEGAL_FORMAT: return "Illegal format or command cannot be executed";
        case FATEK_ASCII_ERR_CHECKSUM_ERROR: return "Cannot run (Ladder checksum error)";
        case FATEK_ASCII_ERR_ID_MISMATCH:    return "Cannot run (PLC ID mismatch)";
        case FATEK_ASCII_ERR_SYNTAX_ERROR:   return "Cannot run (Syntax error)";
        case FATEK_ASCII_ERR_FUNC_NOT_SUPP:  return "Cannot run (Function not supported)";
        case FATEK_ASCII_ERR_ILLEGAL_ADDR:   return "Illegal address";
        default:                             return "Unknown error";
    }
}