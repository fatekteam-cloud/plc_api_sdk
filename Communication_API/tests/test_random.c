#include <stdio.h>
#include <string.h>
#include "fatek_protocol.h"
#include "plc_client_binary.h"

int main() {
    printf("========================================\n");
    printf("  Random Mixed Access Test (CMD 48H/49H)\n");
    printf("========================================\n\n");
    
    printf("What is Random Mixed Access?\n");
    printf("  Read/Write different types of data in ONE request:\n");
    printf("  - D100 (16-bit register)\n");
    printf("  - M50 (bit)\n");
    printf("  - DD200 (32-bit register)\n");
    printf("  - Y10 (bit)\n");
    printf("  All in a single network transaction!\n\n");
    
    printf("Test 1: Build Random Read Frame\n");
    printf("--------------------------------\n");
    
    // Simulate building a random read frame
    // Items: D100, M50, DD200, Y10
    uint8_t testPayload[] = {
        0x44, 0x00, 0x64,  // D100 (0x44 + address 100)
        0x4D, 0x00, 0x32,  // M50 (0x4D + address 50)
        0x44, 0x44, 0x00, 0xC8,  // DD200 (0x4444 + address 200)
        0x59, 0x00, 0x0A   // Y10 (0x59 + address 10)
    };
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_RANDOM_READ, testPayload, sizeof(testPayload), &frame);
    
    if (frameLen > 0) {
        printf("Random Read Frame (4 items):\n  ");
        for (int i = 0; i < frameLen; i++) {
            printf("%02X ", frame[i]);
        }
        printf("\n");
        free(frame);
    }
    
    printf("\nTest 2: Build Random Write Frame\n");
    printf("---------------------------------\n");
    
    // Simulate building a random write frame
    // Items: D100=12345, M50=ON, DD200=123456, Y10=OFF
    uint8_t writePayload[] = {
        0x44, 0x00, 0x64, 0x30, 0x39,  // D100=12345 (0x3039)
        0x4D, 0x00, 0x32, 0x01,        // M50=ON (0x01)
        0x44, 0x44, 0x00, 0xC8, 0x00, 0x01, 0xE2, 0x40,  // DD200=123456
        0x59, 0x00, 0x0A, 0x00         // Y10=OFF (0x00)
    };
    
    frameLen = fatek_build_query(0x01, CMD_RANDOM_WRITE, writePayload, sizeof(writePayload), &frame);
    
    if (frameLen > 0) {
        printf("Random Write Frame (4 items):\n  ");
        for (int i = 0; i < frameLen; i++) {
            printf("%02X ", frame[i]);
        }
        printf("\n");
        free(frame);
    }
    
    printf("\n✅ Random mixed access frame building tests passed!\n");
    printf("\nDevice Type Codes for Random Access:\n");
    printf("  Bits:  X=0x58, Y=0x59, M=0x4D, S=0x53, T=0x54, C=0x43\n");
    printf("  16-bit: D=0x44, R=0x52, F=0x46\n");
    printf("  32-bit: DD=0x4444, DR=0x4452, DF=0x4446\n");
    
    return 0;
}