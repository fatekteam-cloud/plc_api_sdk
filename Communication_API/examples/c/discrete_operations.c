#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "plc_client_binary.h"

int main() {
    printf("=== M-PLC Discrete Operations Example ===\n");
    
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
    
    // Example 1: Single point operations
    printf("--- Single Point Operations ---\n");
    
    uint8_t value;
    if (plc_client_read_discrete_single(client, 0x58, 0, &value) == 0) {
        printf("X0 = %d\n", value);
    }
    
    if (plc_client_write_discrete_single(client, 0x59, 10, 1) == 0) {
        printf("Y10 = ON written\n");
    }
    
    Sleep(100);
    
    if (plc_client_read_discrete_single(client, 0x59, 10, &value) == 0) {
        printf("Y10 read back = %d\n", value);
    }
    
    // Example 2: Batch read
    printf("\n--- Batch Read (Y0-Y7) ---\n");
    
    uint8_t values[8];
    if (plc_client_read_discrete_batch(client, 0x59, 0, 8, values) == 0) {
        printf("Y0-Y7: ");
        for (int i = 0; i < 8; i++) {
            printf("%d", values[i]);
        }
        printf("\n");
    } else {
        printf("Batch read failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Example 3: Batch write
    printf("\n--- Batch Write (Y0-Y7) ---\n");
    
    uint8_t writeValues[8] = {1, 0, 1, 0, 1, 0, 1, 0};
    if (plc_client_write_discrete_batch(client, 0x59, 0, 8, writeValues) == 0) {
        printf("Pattern 10101010 written to Y0-Y7\n");
        
        Sleep(100);
        
        if (plc_client_read_discrete_batch(client, 0x59, 0, 8, values) == 0) {
            printf("Read back: ");
            for (int i = 0; i < 8; i++) {
                printf("%d", values[i]);
            }
            printf("\n");
        }
    } else {
        printf("Batch write failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\nDone!\n");
    return 0;
}