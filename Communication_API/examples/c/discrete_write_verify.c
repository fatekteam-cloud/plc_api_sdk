#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "plc_client_binary.h"

int main() {
    printf("========================================\n");
    printf("  Discrete Write-Verify Test\n");
    printf("========================================\n");
    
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
    
    // Test 1: Single discrete write and verify
    printf("--- Test 1: Single Discrete (Y0) Write and Verify ---\n");
    
    uint8_t testPatterns[] = {1, 0, 1, 0, 1};
    int numTests = sizeof(testPatterns) / sizeof(testPatterns[0]);
    
    for (int i = 0; i < numTests; i++) {
        uint8_t writeValue = testPatterns[i];
        uint8_t readValue = 0;
        
        printf("\nTest %d: Setting Y0 = %d... ", i + 1, writeValue);
        
        if (plc_client_write_discrete_single(client, 0x59, 0, writeValue) != 0) {
            printf("WRITE FAILED\n");
            continue;
        }
        
        Sleep(100);
        
        if (plc_client_read_discrete_single(client, 0x59, 0, &readValue) != 0) {
            printf("READ FAILED\n");
            continue;
        }
        
        if (writeValue == readValue) {
            printf("PASSED (Read: %d)\n", readValue);
        } else {
            printf("FAILED! Wrote %d, Read %d\n", writeValue, readValue);
        }
    }
    
    // Test 2: Batch discrete write and verify
    printf("\n--- Test 2: Batch Discrete (Y0-Y7) Write and Verify ---\n");
    
    uint8_t writePattern[8] = {1, 0, 1, 0, 1, 0, 1, 0};
    uint8_t readPattern[8] = {0};
    
    printf("\nWriting pattern to Y0-Y7: ");
    for (int i = 0; i < 8; i++) {
        printf("%d", writePattern[i]);
    }
    printf("\n");
    
    if (plc_client_write_discrete_batch(client, 0x59, 0, 8, writePattern) != 0) {
        printf("Batch write failed: %s\n", plc_client_get_last_error_string(client));
    } else {
        printf("Batch write successful\n");
        
        Sleep(100);
        
        if (plc_client_read_discrete_batch(client, 0x59, 0, 8, readPattern) != 0) {
            printf("Batch read failed: %s\n", plc_client_get_last_error_string(client));
        } else {
            printf("Read back pattern: ");
            int allMatch = 1;
            for (int i = 0; i < 8; i++) {
                printf("%d", readPattern[i]);
                if (readPattern[i] != writePattern[i]) allMatch = 0;
            }
            printf("\n");
            
            if (allMatch) {
                printf("ALL BITS MATCH!\n");
            } else {
                printf("MISMATCH detected!\n");
            }
        }
    }
    
    // Test 3: SET/RESET operations
    printf("\n--- Test 3: Y10 SET/RESET Test ---\n");
    
    printf("\nSetting Y10 to ON (SET)... ");
    if (plc_client_control_discrete(client, 0x59, 10, DISCRETE_SET) != 0) {
        printf("SET failed\n");
    } else {
        printf("SET successful\n");
        Sleep(100);
        
        uint8_t y10Value;
        if (plc_client_read_discrete_single(client, 0x59, 10, &y10Value) == 0) {
            printf("  Y10 value after SET: %d\n", y10Value);
        }
    }
    
    printf("\nResetting Y10 to OFF (RESET)... ");
    if (plc_client_control_discrete(client, 0x59, 10, DISCRETE_RESET) != 0) {
        printf("RESET failed\n");
    } else {
        printf("RESET successful\n");
        Sleep(100);
        
        uint8_t y10Value;
        if (plc_client_read_discrete_single(client, 0x59, 10, &y10Value) == 0) {
            printf("  Y10 value after RESET: %d\n", y10Value);
        }
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\n========================================\n");
    printf("  Test Complete\n");
    printf("========================================\n");
    
    return 0;
}