#include <stdio.h>
#include <string.h>
#include "plc_client_binary.h"

int main() {
    printf("=== M-PLC Basic Write Example ===\n");
    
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
    
    // ========== 16-bit Register Write (Explicit D) ==========
    printf("--- 16-bit Register Write (D) ---\n");
    if (plc_client_write_register_ex(client, 0x44, 200, 12345) == 0) {
        printf("D200 = 12345 written\n");
    } else {
        printf("Write D200 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== 16-bit Word Device Write (String Address) ==========
    printf("\n--- 16-bit Word Device Write (String Address) ---\n");
    uint16_t wsValue = 5678;
    if (plc_client_write_typed(client, "WS200", DATA_TYPE_WORD, &wsValue) == 0) {
        printf("WS200 = %d written\n", wsValue);
    } else {
        printf("Write WS200 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== 32-bit Unsigned Write (String Address) ==========
    printf("\n--- 32-bit Unsigned Write (String Address) ---\n");
    uint32_t value32 = 0x12345678;
    if (plc_client_write_typed(client, "DD300", DATA_TYPE_DWORD, &value32) == 0) {
        printf("DD300 = 0x%08X written\n", value32);
    } else {
        printf("Write DD300 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== Float Write to DD (String Address) ==========
    printf("\n--- Float Write to DD (IEEE 754) ---\n");
    float ddFloat = 123.456f;
    if (plc_client_write_typed(client, "DD400", DATA_TYPE_FLOAT, &ddFloat) == 0) {
        printf("DD400 = %.3f written as float\n", ddFloat);
    } else {
        printf("Write DD400 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== Float Write to DR (String Address - Most Common) ==========
    printf("\n--- Float Write to DR (String Address) ---\n");
    float drFloat = 3.14159f;
    if (plc_client_write_typed(client, "DR500", DATA_TYPE_FLOAT, &drFloat) == 0) {
        printf("DR500 = %.5f written as float\n", drFloat);
    } else {
        printf("Write DR500 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== Float Write to DF (String Address) ==========
    printf("\n--- Float Write to DF (String Address) ---\n");
    float dfFloat = -987.654f;
    if (plc_client_write_typed(client, "DF600", DATA_TYPE_FLOAT, &dfFloat) == 0) {
        printf("DF600 = %.3f written as float\n", dfFloat);
    } else {
        printf("Write DF600 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== Extended 32-bit Device Write (String Address) ==========
    printf("\n--- Extended 32-bit Device Write (String Address) ---\n");
    uint32_t dwmValue = 0xABCD1234;
    if (plc_client_write_typed(client, "DWM700", DATA_TYPE_DWORD, &dwmValue) == 0) {
        printf("DWM700 = 0x%08X written\n", dwmValue);
    } else {
        printf("Write DWM700 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\nDone!\n");
    return 0;
}