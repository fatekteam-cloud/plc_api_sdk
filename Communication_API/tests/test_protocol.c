#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fatek_protocol.h"

int main() {
    printf("=== Protocol Frame Test ===\n");
    
    // Test: Build a query frame for reading system status (CMD 40H)
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_SYSTEM_STATUS, NULL, 0, &frame);
    
    if (frameLen < 0) {
        printf("❌ Failed to build frame\n");
        return 1;
    }
    
    printf("Frame length: %d bytes\n", frameLen);
    printf("Frame data: ");
    for (int i = 0; i < frameLen; i++) {
        printf("%02X ", frame[i]);
    }
    printf("\n");
    
    // Expected frame structure
    printf("\nFrame breakdown:\n");
    printf("  Header:      %02X (should be 51)\n", frame[0]);
    printf("  ID:          %02X (should be 10)\n", frame[1]);
    printf("  Length:      %02X%02X (payload length)\n", frame[2], frame[3]);
    printf("  STN:         %02X (station 1)\n", frame[4]);
    printf("  CMD:         %02X (system status)\n", frame[5]);
    
    if (frame[0] == 0x51 && frame[1] == 0x10 && frame[4] == 0x01 && frame[5] == 0x40) {
        printf("\n✅ Protocol test PASSED!\n");
    } else {
        printf("\n❌ Protocol test FAILED!\n");
    }
    
    free(frame);
    return 0;
}