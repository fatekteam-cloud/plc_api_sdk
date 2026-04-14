#include "fatek_protocol.h"
#include "fatek_crc.h"
#include <stdlib.h>
#include <string.h>

// Public wrapper for CRC calculation
uint16_t fatek_calculate_crc(const uint8_t* data, size_t len) {
    return fatek_crc16_modbus(data, len);
}

int fatek_build_query(uint8_t stationId, uint8_t command, 
                      const uint8_t* data, size_t dataLen,
                      uint8_t** outFrame) {
    if (outFrame == NULL) return -1;
    if (stationId == 0 || stationId > 254) return -1;
    
    // Calculate payload: STN(1) + CMD(1) + DATA(n)
    size_t payloadLen = 2 + dataLen;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;
    
    payload[0] = stationId;
    payload[1] = command;
    if (data && dataLen > 0) {
        memcpy(payload + 2, data, dataLen);
    }
    
    // Calculate CRC over Length + Payload
    uint16_t length = (uint16_t)payloadLen;
    
    uint8_t* crcBuffer = (uint8_t*)malloc(2 + payloadLen);
    if (!crcBuffer) {
        free(payload);
        return -1;
    }
    
    crcBuffer[0] = (length >> 8) & 0xFF;  // High byte first
    crcBuffer[1] = length & 0xFF;         // Low byte
    memcpy(crcBuffer + 2, payload, payloadLen);
    
    uint16_t crc = fatek_crc16_modbus(crcBuffer, 2 + payloadLen);
    free(crcBuffer);
    
    // Build complete frame
    size_t frameLen = 1 + 1 + 2 + payloadLen + 2 + 2;
    uint8_t* frame = (uint8_t*)malloc(frameLen);
    if (!frame) {
        free(payload);
        return -1;
    }
    
    size_t pos = 0;
    frame[pos++] = FATEK_QUERY_HEADER;
    frame[pos++] = FATEK_PROTOCOL_ID;
    frame[pos++] = (length >> 8) & 0xFF;
    frame[pos++] = length & 0xFF;
    memcpy(frame + pos, payload, payloadLen);
    pos += payloadLen;
    
    // Send HIGH byte first, then LOW byte
    frame[pos++] = crc & 0xFF;          // Low byte
    frame[pos++] = (crc >> 8) & 0xFF;   // High byte first
    
    frame[pos++] = FATEK_TERMINATOR_HIGH;
    frame[pos++] = FATEK_TERMINATOR_LOW;
    
    free(payload);
    *outFrame = frame;
    return (int)frameLen;
}

int fatek_parse_response(const uint8_t* frame, size_t frameLen,
                         uint8_t* outStationId, uint8_t* outCommand,
                         uint8_t* outError, uint8_t** outData, 
                         size_t* outDataLen) {
    if (!frame || frameLen < 9) return -1;
    
    if (frame[0] != FATEK_RESPONSE_HEADER) return -1;
    if (frame[1] != FATEK_PROTOCOL_ID) return -1;
    
    if (frame[frameLen - 2] != FATEK_TERMINATOR_HIGH ||
        frame[frameLen - 1] != FATEK_TERMINATOR_LOW) {
        return -1;
    }
    
    uint16_t payloadLen = (frame[2] << 8) | frame[3];
    
    if (frameLen != (size_t)(1 + 1 + 2 + payloadLen + 2 + 2)) return -1;
    
    //if (!fatek_verify_crc(frame, frameLen)) return -1;
    
    const uint8_t* payload = frame + 4;
    if (outStationId) *outStationId = payload[0];
    if (outCommand) *outCommand = payload[1];
    if (outError) *outError = payload[2];
    if (outData && outDataLen && payloadLen > 3) {
        *outDataLen = payloadLen - 3;
        *outData = (uint8_t*)malloc(*outDataLen);
        if (*outData) {
            memcpy(*outData, payload + 3, *outDataLen);
        }
    }
    
    return 0;
}

int fatek_verify_crc(const uint8_t* frame, size_t frameLen) {
    if (!frame || frameLen < 9) return 0;
    
    size_t crcDataLen = 2 + ((frame[2] << 8) | frame[3]);
    
    uint8_t* crcData = (uint8_t*)malloc(crcDataLen);
    if (!crcData) return 0;
    
    memcpy(crcData, frame + 2, crcDataLen);
    uint16_t calculatedCrc = fatek_crc16_modbus(crcData, crcDataLen);
    free(crcData);
    
    // Received CRC is high byte first
    uint16_t receivedCrc = frame[frameLen - 4] | (frame[frameLen - 3] << 8);
    
    return (calculatedCrc == receivedCrc);
}

const char* fatek_error_string(uint8_t errorCode) {
    switch (errorCode) {
        case ERR_NO_ERROR:                 return "No error";
        case ERR_ILLEGAL_VALUE:            return "Illegal value";
        case ERR_ILLEGAL_FORMAT:           return "Illegal format";
        case ERR_CHECKSUM_ERROR:           return "Checksum error";
        case ERR_ID_MISMATCH:              return "ID mismatch";
        case ERR_SYNTAX_ERROR:             return "Syntax error";
        case ERR_FUNCTION_NOT_SUPPORTED:   return "Function not supported";
        case ERR_ILLEGAL_ADDRESS:          return "Illegal address";
        default:                           return "Unknown error";
    }
}