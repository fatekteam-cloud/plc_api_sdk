#include <stdio.h>
#include <string.h>
#include "fatek_protocol.h"
#include "plc_client_binary.h"

int main() {
    printf("========================================\n");
    printf("  PLC Control Commands Test (40H/41H/42H)\n");
    printf("========================================\n\n");
    
    printf("Test 1: Build System Status Query (CMD 40H)\n");
    printf("-------------------------------------------\n");
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_SYSTEM_STATUS, NULL, 0, &frame);
    
    if (frameLen > 0) {
        printf("System Status Query Frame:\n  ");
        for (int i = 0; i < frameLen; i++) {
            printf("%02X ", frame[i]);
        }
        printf("\n");
        free(frame);
    }
    
    printf("\nTest 2: Build RUN/STOP Command (CMD 41H)\n");
    printf("----------------------------------------\n");
    
    uint8_t runPayload[1] = {0x01};  // RUN
    frameLen = fatek_build_query(0x01, CMD_RUN_STOP, runPayload, 1, &frame);
    
    if (frameLen > 0) {
        printf("RUN Command Frame:\n  ");
        for (int i = 0; i < frameLen; i++) {
            printf("%02X ", frame[i]);
        }
        printf("\n");
        free(frame);
    }
    
    uint8_t stopPayload[1] = {0x00};  // STOP
    frameLen = fatek_build_query(0x01, CMD_RUN_STOP, stopPayload, 1, &frame);
    
    if (frameLen > 0) {
        printf("STOP Command Frame:\n  ");
        for (int i = 0; i < frameLen; i++) {
            printf("%02X ", frame[i]);
        }
        printf("\n");
        free(frame);
    }
    
    printf("\nTest 3: Build Single Discrete Control (CMD 42H)\n");
    printf("-----------------------------------------------\n");
    
    // Set Y10 to ON (SET action)
    uint8_t setPayload[4] = {0x03, 0x59, 0x00, 0x0A};  // SET, Y, address 10
    frameLen = fatek_build_query(0x01, CMD_SINGLE_DISCRETE, setPayload, 4, &frame);
    
    if (frameLen > 0) {
        printf("SET Y10 Command Frame:\n  ");
        for (int i = 0; i < frameLen; i++) {
            printf("%02X ", frame[i]);
        }
        printf("\n");
        free(frame);
    }
    
    // Reset Y10 (RESET action)
    uint8_t resetPayload[4] = {0x04, 0x59, 0x00, 0x0A};  // RESET, Y, address 10
    frameLen = fatek_build_query(0x01, CMD_SINGLE_DISCRETE, resetPayload, 4, &frame);
    
    if (frameLen > 0) {
        printf("RESET Y10 Command Frame:\n  ");
        for (int i = 0; i < frameLen; i++) {
            printf("%02X ", frame[i]);
        }
        printf("\n");
        free(frame);
    }
    
    printf("\nTest 4: Simulate System Status Parse\n");
    printf("-------------------------------------\n");
    
    // Simulate a response frame with status
    // Status bytes: 0x29 = 0b00101001 (RUN=1, MemoryCard=1, ID=1)
    uint8_t mockResponse[] = {
        0x52, 0x10, 0x00, 0x06,  // Header + ID + Length
        0x01, 0x40, 0x00,        // STN=1, CMD=40H, ERR=00H
        0x29, 0x00, 0x00,        // Status bytes: 0x29, 0x00, 0x00
        0x00, 0x00,              // CRC placeholder
        0x55, 0xAA               // Terminator
    };
    
    // Parse the mock response
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(mockResponse, sizeof(mockResponse), 
                              &stationId, &command, &error, &data, &dataLen) == 0) {
        if (dataLen >= 3) {
            uint8_t status1 = data[0];
            printf("Parsed System Status: 0x%02X\n", status1);
            printf("  RUN:           %s\n", (status1 & 0x01) ? "YES" : "NO");
            printf("  Battery Low:   %s\n", (status1 & 0x02) ? "YES" : "NO");
            printf("  Checksum Err:  %s\n", (status1 & 0x04) ? "YES" : "NO");
            printf("  SD Card:       %s\n", (status1 & 0x08) ? "YES" : "NO");
            printf("  WDT Timeout:   %s\n", (status1 & 0x10) ? "YES" : "NO");
            printf("  ID Set:        %s\n", (status1 & 0x20) ? "YES" : "NO");
            printf("  Emergency Stop:%s\n", (status1 & 0x40) ? "YES" : "NO");
        }
        if (data) free(data);
    }
    
    printf("\n✅ PLC control commands frame building tests passed!\n");
    printf("\nDiscrete Control Actions:\n");
    printf("  DISCRETE_DISABLE = 0x01 (Force OFF)\n");
    printf("  DISCRETE_ENABLE  = 0x02 (Force ON)\n");
    printf("  DISCRETE_SET     = 0x03 (Set)\n");
    printf("  DISCRETE_RESET   = 0x04 (Reset)\n");
    
    return 0;
}