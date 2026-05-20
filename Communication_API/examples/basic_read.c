#include <stdio.h>
#include <string.h>
#include "plc_client.h"

int main() {
    printf("=== M-PLC Basic Read Example ===\n");
    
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
    
    // Read 16-bit register D100
    uint16_t value16;
    if (plc_client_read_register(client, 100, &value16) == 0) {
        printf("D100 = %d (0x%04X)\n", value16, value16);
    } else {
        printf("Read D100 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Read 32-bit register DD100
    uint32_t value32;
    if (plc_client_read_typed(client, "DD100", DATA_TYPE_DWORD, &value32) == 0) {
        printf("DD100 = %u (0x%08X)\n", value32, value32);
    } else {
        printf("Read DD100 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Read float from DD200
    float valueFloat;
    if (plc_client_read_typed(client, "DD200", DATA_TYPE_FLOAT, &valueFloat) == 0) {
        printf("DD200 = %.3f\n", valueFloat);
    } else {
        printf("Read DD200 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Read word device WS100
    uint16_t wsValue;
    if (plc_client_read_typed(client, "WS100", DATA_TYPE_WORD, &wsValue) == 0) {
        printf("WS100 = %d\n", wsValue);
    } else {
        printf("Read WS100 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\nDone!\n");
    return 0;
}