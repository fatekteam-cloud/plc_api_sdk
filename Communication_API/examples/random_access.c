#include <stdio.h>
#include "plc_client.h"

int main() {
    printf("=== M-PLC Random Mixed Access Example ===\n\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    ConnectionParams params;
    params.ipAddress = "192.168.1.100";  // Change to your PLC IP
    params.port = 500;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("Connecting to %s:%d...\n", params.ipAddress, params.port);
    
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        printf("\nNote: This example requires an actual M-PLC.\n");
        plc_client_destroy(client);
        return 1;
    }
    
    printf("Connected!\n\n");
    
    // Example 1: Random Read - Read different types in ONE request
    printf("Example 1: Random Read (4 different items)\n");
    printf("-------------------------------------------\n");
    
    RandomReadItem readItems[4];
    readItems[0] = (RandomReadItem){0x44, 100, 0};  // D100 (16-bit register)
    readItems[1] = (RandomReadItem){0x4D, 50, 1};   // M50 (bit)
    readItems[2] = (RandomReadItem){0x4444, 200, 0}; // DD200 (32-bit register)
    readItems[3] = (RandomReadItem){0x59, 10, 1};   // Y10 (bit)
    
    RandomReadResult readResults[4];
    
    if (plc_client_random_read(client, readItems, 4, readResults) == 0) {
        for (int i = 0; i < 4; i++) {
            if (readResults[i].success) {
                printf("  Item %d: value = %u (0x%04X)\n", i, readResults[i].value, readResults[i].value);
            } else {
                printf("  Item %d: read failed, error=0x%02X\n", i, readResults[i].errorCode);
            }
        }
    } else {
        printf("Random read failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Example 2: Random Write - Write different types in ONE request
    printf("\nExample 2: Random Write (3 different items)\n");
    printf("--------------------------------------------\n");
    
    RandomWriteItem writeItems[3];
    writeItems[0] = (RandomWriteItem){0x44, 300, 0, 12345};  // D300 = 12345
    writeItems[1] = (RandomWriteItem){0x4D, 100, 1, 1};       // M100 = ON
    writeItems[2] = (RandomWriteItem){0x59, 20, 1, 0};        // Y20 = OFF
    
    if (plc_client_random_write(client, writeItems, 3) == 0) {
        printf("  D300 = 12345\n");
        printf("  M100 = ON\n");
        printf("  Y20 = OFF\n");
        printf("  All written successfully in ONE request!\n");
    } else {
        printf("Random write failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Example 3: Verify by reading back
    printf("\nExample 3: Verify writes\n");
    printf("------------------------\n");
    
    RandomReadItem verifyItems[3];
    verifyItems[0] = (RandomReadItem){0x44, 300, 0};   // D300
    verifyItems[1] = (RandomReadItem){0x4D, 100, 1};   // M100
    verifyItems[2] = (RandomReadItem){0x59, 20, 1};    // Y20
    
    if (plc_client_random_read(client, verifyItems, 3, readResults) == 0) {
        printf("  D300 = %u\n", readResults[0].value);
        printf("  M100 = %s\n", readResults[1].value ? "ON" : "OFF");
        printf("  Y20 = %s\n", readResults[2].value ? "ON" : "OFF");
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\nDone!\n");
    return 0;
}