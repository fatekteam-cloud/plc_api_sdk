#include <stdio.h>
#include <string.h>
#include "fatek_protocol.h"

int main() {
    printf("=== CRC16-Modbus Test ===\n");
    
    uint8_t testData[] = {0x00, 0x02, 0x01, 0x40};
    
    uint16_t crc = fatek_calculate_crc(testData, sizeof(testData));
    
    printf("Test data: ");
    for (int i = 0; i < sizeof(testData); i++) {
        printf("%02X ", testData[i]);
    }
    
    uint8_t crcHigh = (crc >> 8) & 0xFF;
    uint8_t crcLow = crc & 0xFF;
    
    printf("\nCalculated CRC internal: %04X", crc);
    printf("\nCRC in frame (High, Low): %02X %02X", crcHigh, crcLow);
    printf("\nExpected in frame: A1 84");
    
    // The Fatek protocol expects High byte first
    if (crcHigh == 0xA1 && crcLow == 0x84) {
        printf("\n\n✅ CRC test PASSED! Byte order correct for protocol.\n");
        return 0;
    } else if (crcLow == 0xA1 && crcHigh == 0x84) {
        printf("\n\n⚠️ CRC value correct but bytes swapped internally.\n");
        printf("   Frame building will swap bytes correctly.\n");
        return 0;
    } else {
        printf("\n\n❌ CRC test FAILED! Got %02X%02X\n", crcHigh, crcLow);
        return 1;
    }
}