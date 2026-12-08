#include <stdio.h>
#include <string.h>
#include "plc_client_binary.h"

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
    
    // ========== 16-bit Register Read (Explicit D) ==========
    printf("--- 16-bit Register Read (D) ---\n");
    uint16_t value16;
    if (plc_client_read_register_ex(client, 0x44, 100, &value16) == 0) {
        printf("D100 = %d (0x%04X)\n", value16, value16);
    } else {
        printf("Read D100 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== 16-bit Word Device Read (String Address) ==========
    printf("\n--- 16-bit Word Device Read (String Address) ---\n");
    uint32_t wsValue;
    if (plc_client_read_string(client, "WS100", &wsValue) == 0) {
        printf("WS100 = %u\n", wsValue);
    } else {
        printf("Read WS100 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== 32-bit Register Read (String Address) ==========
    printf("\n--- 32-bit Register Read (String Address) ---\n");
    uint32_t ddValue;
    if (plc_client_read_string(client, "DD100", &ddValue) == 0) {
        printf("DD100 = %u (0x%08X)\n", ddValue, ddValue);
    } else {
        printf("Read DD100 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== Float Read from DD (String Address) ==========
    printf("\n--- Float Read from DD (IEEE 754) ---\n");
    float ddFloat;
    if (plc_client_read_typed(client, "DD200", DATA_TYPE_FLOAT, &ddFloat) == 0) {
        printf("DD200 as float = %.6f\n", ddFloat);
    } else {
        printf("Read DD200 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== Float Read from DR (String Address - Most Common) ==========
    printf("\n--- Float Read from DR (String Address) ---\n");
    float drFloat;
    if (plc_client_read_typed(client, "DR100", DATA_TYPE_FLOAT, &drFloat) == 0) {
        printf("DR100 as float = %.6f\n", drFloat);
    } else {
        printf("Read DR100 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== Float Read from DF (String Address) ==========
    printf("\n--- Float Read from DF (String Address) ---\n");
    float dfFloat;
    if (plc_client_read_typed(client, "DF300", DATA_TYPE_FLOAT, &dfFloat) == 0) {
        printf("DF300 as float = %.6f\n", dfFloat);
    } else {
        printf("Read DF300 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== Extended 32-bit Device Read (String Address) ==========
    printf("\n--- Extended 32-bit Device Read (String Address) ---\n");
    uint32_t dwmValue;
    if (plc_client_read_string(client, "DWM200", &dwmValue) == 0) {
        printf("DWM200 = %u (0x%08X)\n", dwmValue, dwmValue);
    } else {
        printf("Read DWM200 failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\nDone!\n");
    return 0;
}