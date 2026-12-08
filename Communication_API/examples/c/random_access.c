#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "plc_client_binary.h"

int main() {
    printf("=== M-PLC Random Mixed Access Example ===\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    printf("\nConnection Options:\n");
    printf("  1. Ethernet\n");
    printf("  2. Serial\n");
    printf("  3. USB\n");
    printf("Choose (1-3): ");
    
    int choice;
    scanf("%d", &choice);
    getchar();
    
    int result = -1;
    
    if (choice == 1) {
        ConnectionParams params;
        params.ipAddress = "192.168.2.4";
        params.port = 501;
        params.timeoutMs = 3000;
        params.retryCount = 3;
        params.stationId = 1;
        
        printf("\nConnecting via Ethernet to %s:%d...\n", params.ipAddress, params.port);
        result = plc_client_connect(client, &params);
    }
    else if (choice == 2 || choice == 3) {
        ExtendedConnectionParams params;
        params.type = (choice == 2) ? CONNECTION_SERIAL : CONNECTION_USB;
        params.timeoutMs = 3000;
        params.retryCount = 3;
        params.stationId = 1;
        
        printf("Enter COM port (e.g., COM3): ");
        char portName[16];
        fgets(portName, sizeof(portName), stdin);
        portName[strcspn(portName, "\n")] = 0;
        strcpy(params.connection.serial.portName, portName);
        
        printf("Enter baud rate [9600]: ");
        char baudStr[10];
        fgets(baudStr, sizeof(baudStr), stdin);
        params.connection.serial.baudRate = (strlen(baudStr) <= 1) ? 9600 : atoi(baudStr);
        
        params.connection.serial.dataBits = 8;
        params.connection.serial.stopBits = 1;
        params.connection.serial.parity = 'N';
        
        const char* connType = (choice == 2) ? "Serial" : "USB";
        printf("\nConnecting via %s to %s at %d baud...\n", 
               connType, params.connection.serial.portName, params.connection.serial.baudRate);
        result = plc_client_connect_ex(client, &params);
    }
    else {
        printf("Invalid choice!\n");
        plc_client_destroy(client);
        return 1;
    }
    
    if (result != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    
    printf("Connected!\n\n");
    
    // Example 1: Random Read (expanded with more device types)
    printf("--- Random Read (Mixed Types) ---\n");
    
    RandomReadItem readItems[8];
    readItems[0] = (RandomReadItem){0x44, 100, 0};      // D100 (16-bit)
    readItems[1] = (RandomReadItem){0x4D, 50, 1};       // M50 (bit)
    readItems[2] = (RandomReadItem){0x4444, 200, 0};    // DD200 (32-bit)
    readItems[3] = (RandomReadItem){0x59, 10, 1};       // Y10 (bit)
    readItems[4] = (RandomReadItem){0x5753, 100, 0};    // WS100 (16-bit word)
    readItems[5] = (RandomReadItem){0x5254, 50, 0};     // RT50 (retentive timer)
    readItems[6] = (RandomReadItem){0x44574D, 300, 0};  // DWM300 (32-bit double word internal)
    readItems[7] = (RandomReadItem){0x445254, 10, 0};   // DRT10 (double retentive timer)
    
    RandomReadResult readResults[8];
    
    if (plc_client_random_read(client, readItems, 8, readResults) == 0) {
        printf("  D100 = %u\n", readResults[0].value);
        printf("  M50 = %u (%s)\n", readResults[1].value, readResults[1].value ? "ON" : "OFF");
        printf("  DD200 = %u (0x%08X)\n", readResults[2].value, readResults[2].value);
        printf("  Y10 = %u (%s)\n", readResults[3].value, readResults[3].value ? "ON" : "OFF");
        printf("  WS100 = %u\n", readResults[4].value);
        printf("  RT50 = %u\n", readResults[5].value);
        printf("  DWM300 = %u (0x%08X)\n", readResults[6].value, readResults[6].value);
        printf("  DRT10 = %u (0x%08X)\n", readResults[7].value, readResults[7].value);
    } else {
        printf("Random read failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Example 2: Random Write (expanded)
    printf("\n--- Random Write (Mixed Types) ---\n");
    
    RandomWriteItem writeItems[6];
    writeItems[0] = (RandomWriteItem){0x44, 300, 0, 12345};           // D300 = 12345
    writeItems[1] = (RandomWriteItem){0x4D, 100, 1, 1};               // M100 = ON
    writeItems[2] = (RandomWriteItem){0x59, 20, 1, 0};                // Y20 = OFF
    writeItems[3] = (RandomWriteItem){0x4444, 400, 0, 0x12345678};    // DD400 = 0x12345678
    writeItems[4] = (RandomWriteItem){0x5753, 200, 0, 4321};          // WS200 = 4321
    writeItems[5] = (RandomWriteItem){0x44574D, 500, 0, 0xABCD1234};  // DWM500 = 0xABCD1234
    
    if (plc_client_random_write(client, writeItems, 6) == 0) {
        printf("  D300 = 12345\n");
        printf("  M100 = ON\n");
        printf("  Y20 = OFF\n");
        printf("  DD400 = 0x12345678\n");
        printf("  WS200 = 4321\n");
        printf("  DWM500 = 0xABCD1234\n");
        printf("  All written in ONE request!\n");
    } else {
        printf("Random write failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    Sleep(100);
    
    // Example 3: Verify by reading back
    printf("\n--- Verify Writes ---\n");
    
    RandomReadItem verifyItems[6];
    verifyItems[0] = (RandomReadItem){0x44, 300, 0};
    verifyItems[1] = (RandomReadItem){0x4D, 100, 1};
    verifyItems[2] = (RandomReadItem){0x59, 20, 1};
    verifyItems[3] = (RandomReadItem){0x4444, 400, 0};
    verifyItems[4] = (RandomReadItem){0x5753, 200, 0};
    verifyItems[5] = (RandomReadItem){0x44574D, 500, 0};
    
    if (plc_client_random_read(client, verifyItems, 6, readResults) == 0) {
        printf("  D300 = %u\n", readResults[0].value);
        printf("  M100 = %s\n", readResults[1].value ? "ON" : "OFF");
        printf("  Y20 = %s\n", readResults[2].value ? "ON" : "OFF");
        printf("  DD400 = 0x%08X\n", readResults[3].value);
        printf("  WS200 = %u\n", readResults[4].value);
        printf("  DWM500 = 0x%08X\n", readResults[5].value);
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\nDone!\n");
    return 0;
}