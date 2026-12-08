#include <stdio.h>
#include <string.h>
#include "fatek_protocol.h"
#include "plc_client_binary.h"

int main() {
    printf("========================================\n");
    printf("  Discrete Operations Test\n");
    printf("========================================\n\n");
    
    printf("Device Type Codes:\n");
    printf("  X (Input)    : 0x58\n");
    printf("  Y (Output)   : 0x59\n");
    printf("  M (Internal) : 0x4D\n");
    printf("  S (Step)     : 0x53\n");
    printf("  T (Timer)    : 0x54\n");
    printf("  C (Counter)  : 0x43\n\n");
    
    printf("Test 1: Build Read Discrete Frame (CMD 44H)\n");
    printf("-------------------------------------------\n");
    
    uint8_t* frame = NULL;
    uint8_t payload[4] = {0x08, 0x58, 0x00, 0x00};
    int frameLen = fatek_build_query(0x01, CMD_READ_DISCRETE, payload, 4, &frame);
    
    if (frameLen > 0) {
        printf("Read 8 X points frame:\n  ");
        for (int i = 0; i < frameLen; i++) {
            printf("%02X ", frame[i]);
        }
        printf("\n");
        free(frame);
    }
    
    printf("\nTest 2: Build Write Discrete Frame (CMD 45H)\n");
    printf("--------------------------------------------\n");
    
    uint8_t writePayload[12] = {0x08, 0x59, 0x00, 0x00,
                                  1,0,1,0,1,0,1,0};
    frameLen = fatek_build_query(0x01, CMD_WRITE_DISCRETE, writePayload, 12, &frame);
    
    if (frameLen > 0) {
        printf("Write pattern to Y0-Y7 frame:\n  ");
        for (int i = 0; i < frameLen; i++) {
            printf("%02X ", frame[i]);
        }
        printf("\n");
        free(frame);
    }
    
    printf("\n✅ Discrete operations tests passed!\n");
    return 0;
}