#include <stdio.h>
#include <windows.h>
#include "plc_client.h"

// Helper function to print separator
void print_separator(const char* title) {
    printf("\n========================================\n");
    printf("  %s\n", title);
    printf("========================================\n");
}

int main() {
    printf("\n");
    printf("|==========================================================|\n");
    printf("|         M-PLC Batch Operations Example                   |\n");
    printf("|         Read/Write Multiple Registers at Once            |\n");
    printf("|==========================================================|\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("❌ Failed to create client\n");
        return 1;
    }
    
    // ========== Connection Selection ==========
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
        // Ethernet Connection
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
        // Serial or USB Connection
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
        
        printf("Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ");
        char baudStr[10];
        fgets(baudStr, sizeof(baudStr), stdin);
        if (strlen(baudStr) <= 1) {
            params.connection.serial.baudRate = 9600;
        } else {
            params.connection.serial.baudRate = atoi(baudStr);
        }
        
        params.connection.serial.dataBits = 8;
        params.connection.serial.stopBits = 1;
        params.connection.serial.parity = 'N';
        
        const char* connType = (choice == 2) ? "Serial" : "USB";
        printf("\nConnecting via %s to %s at %d baud...\n", 
               connType, params.connection.serial.portName, params.connection.serial.baudRate);
        result = plc_client_connect_ex(client, &params);
    }
    else {
        printf("❌ Invalid choice!\n");
        plc_client_destroy(client);
        return 1;
    }
    
    if (result != 0) {
        printf("❌ Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    
    printf("✅ Connected to PLC!\n");
    
    // ========== 1. Batch Read 16-bit Registers (D) ==========
    print_separator("Batch Read 16-bit Registers (D100-D104)");
    
    uint16_t reg16Values[5];
    if (plc_client_read_registers(client, 100, 5, reg16Values) == 0) {
        printf("\n  D100 = %d\n", reg16Values[0]);
        printf("  D101 = %d\n", reg16Values[1]);
        printf("  D102 = %d\n", reg16Values[2]);
        printf("  D103 = %d\n", reg16Values[3]);
        printf("  D104 = %d\n", reg16Values[4]);
        printf("\n✅ Batch read successful\n");
    } else {
        printf("❌ Batch read failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== 2. Batch Write 16-bit Registers (D) ==========
    print_separator("Batch Write 16-bit Registers (D200-D202)");
    
    uint16_t writeRegs16[3] = {100, 200, 300};
    printf("\n  Writing: D200=100, D201=200, D202=300\n");
    
    if (plc_client_write_registers(client, 200, 3, writeRegs16) == 0) {
        printf("✅ Batch write successful\n");
        
        // Verify
        Sleep(100);
        uint16_t verifyRegs[3];
        if (plc_client_read_registers(client, 200, 3, verifyRegs) == 0) {
            printf("\n  Verification:\n");
            printf("  D200 = %d %s\n", verifyRegs[0], verifyRegs[0] == 100 ? "✓" : "✗");
            printf("  D201 = %d %s\n", verifyRegs[1], verifyRegs[1] == 200 ? "✓" : "✗");
            printf("  D202 = %d %s\n", verifyRegs[2], verifyRegs[2] == 300 ? "✓" : "✗");
        }
    } else {
        printf("❌ Batch write failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== 3. Batch Write 16-bit Word Devices (WS) ==========
    print_separator("Batch Write 16-bit Word Devices (WS100-WS102)");
    
    uint16_t writeWords16[3] = {111, 222, 333};
    printf("\n  Writing: WS100=%d, WS101=%d, WS102=%d\n", writeWords16[0], writeWords16[1], writeWords16[2]);
    
    int wsBatchSuccess = 1;
    for (int i = 0; i < 3; i++) {
        char addrStr[20];
        sprintf(addrStr, "WS%d", 100 + i);
        if (plc_client_write_typed(client, addrStr, DATA_TYPE_WORD, &writeWords16[i]) != 0) {
            printf("❌ Write to %s failed\n", addrStr);
            wsBatchSuccess = 0;
        }
    }
    
    if (wsBatchSuccess) {
        printf("✅ All writes successful\n");
        
        Sleep(100);
        printf("\n  Verification:\n");
        for (int i = 0; i < 3; i++) {
            char addrStr[20];
            sprintf(addrStr, "WS%d", 100 + i);
            uint16_t readVal;
            if (plc_client_read_typed(client, addrStr, DATA_TYPE_WORD, &readVal) == 0) {
                printf("  %s = %d %s\n", addrStr, readVal, readVal == writeWords16[i] ? "✓" : "✗");
            }
        }
    }
    
    // ========== 4. Batch Read 32-bit Registers (DD) ==========
    print_separator("Batch Read 32-bit Registers (DD100-DD103)");
    
    printf("\n");
    uint32_t reg32Values[4];
    int ddReadSuccess = 1;
    for (int i = 0; i < 4; i++) {
        char addrStr[20];
        sprintf(addrStr, "DD%d", 100 + i);
        if (plc_client_read_typed(client, addrStr, DATA_TYPE_DWORD, &reg32Values[i]) != 0) {
            printf("❌ Read from %s failed\n", addrStr);
            ddReadSuccess = 0;
        }
    }
    
    if (ddReadSuccess) {
        printf("  DD100 = %u (0x%08X)\n", reg32Values[0], reg32Values[0]);
        printf("  DD101 = %u (0x%08X)\n", reg32Values[1], reg32Values[1]);
        printf("  DD102 = %u (0x%08X)\n", reg32Values[2], reg32Values[2]);
        printf("  DD103 = %u (0x%08X)\n", reg32Values[3], reg32Values[3]);
        printf("\n✅ Batch read successful\n");
    }
    
    // ========== 5. Batch Write 32-bit Registers (DD) ==========
    print_separator("Batch Write 32-bit Registers (DD200-DD202)");
    
    uint32_t writeRegs32[3] = {0x12345678, 0xAABBCCDD, 0xDEADBEEF};
    printf("\n  Writing:\n");
    printf("  DD200 = 0x%08X\n", writeRegs32[0]);
    printf("  DD201 = 0x%08X\n", writeRegs32[1]);
    printf("  DD202 = 0x%08X\n", writeRegs32[2]);
    
    int ddWriteSuccess = 1;
    for (int i = 0; i < 3; i++) {
        char addrStr[20];
        sprintf(addrStr, "DD%d", 200 + i);
        if (plc_client_write_typed(client, addrStr, DATA_TYPE_DWORD, &writeRegs32[i]) != 0) {
            printf("❌ Write to %s failed\n", addrStr);
            ddWriteSuccess = 0;
        }
    }
    
    if (ddWriteSuccess) {
        printf("\n✅ All writes successful\n");
        
        Sleep(100);
        printf("\n  Verification:\n");
        for (int i = 0; i < 3; i++) {
            char addrStr[20];
            sprintf(addrStr, "DD%d", 200 + i);
            uint32_t readVal;
            if (plc_client_read_typed(client, addrStr, DATA_TYPE_DWORD, &readVal) == 0) {
                printf("  %s = 0x%08X %s\n", addrStr, readVal, readVal == writeRegs32[i] ? "✓" : "✗");
            }
        }
    }
    
    // ========== 6. Batch Write Extended 32-bit Devices (DWM) ==========
    print_separator("Batch Write Extended 32-bit Devices (DWM100-DWM102)");
    
    uint32_t writeDwm32[3] = {0x11112222, 0x33334444, 0x55556666};
    printf("\n  Writing:\n");
    printf("  DWM100 = 0x%08X\n", writeDwm32[0]);
    printf("  DWM101 = 0x%08X\n", writeDwm32[1]);
    printf("  DWM102 = 0x%08X\n", writeDwm32[2]);
    
    int dwmSuccess = 1;
    for (int i = 0; i < 3; i++) {
        char addrStr[20];
        sprintf(addrStr, "DWM%d", 100 + i);
        if (plc_client_write_typed(client, addrStr, DATA_TYPE_DWORD, &writeDwm32[i]) != 0) {
            printf("❌ Write to %s failed\n", addrStr);
            dwmSuccess = 0;
        }
    }
    
    if (dwmSuccess) {
        printf("\n✅ All writes successful\n");
        
        Sleep(100);
        printf("\n  Verification:\n");
        for (int i = 0; i < 3; i++) {
            char addrStr[20];
            sprintf(addrStr, "DWM%d", 100 + i);
            uint32_t readVal;
            if (plc_client_read_typed(client, addrStr, DATA_TYPE_DWORD, &readVal) == 0) {
                printf("  %s = 0x%08X %s\n", addrStr, readVal, readVal == writeDwm32[i] ? "✓" : "✗");
            }
        }
    }
    
    // ========== 7. Float Batch Operations ==========
    print_separator("Float Batch Operations (DD300-DD302)");
    
    float writeFloats[3] = {123.456f, 789.012f, 345.678f};
    printf("\n  Writing:\n");
    printf("  DD300 = %.3f\n", writeFloats[0]);
    printf("  DD301 = %.3f\n", writeFloats[1]);
    printf("  DD302 = %.3f\n", writeFloats[2]);
    
    int floatSuccess = 1;
    for (int i = 0; i < 3; i++) {
        char addrStr[20];
        sprintf(addrStr, "DD%d", 300 + i);
        if (plc_client_write_typed(client, addrStr, DATA_TYPE_FLOAT, &writeFloats[i]) != 0) {
            printf("❌ Write to %s failed\n", addrStr);
            floatSuccess = 0;
        }
    }
    
    if (floatSuccess) {
        printf("\n✅ All writes successful\n");
        
        Sleep(100);
        printf("\n  Verification:\n");
        for (int i = 0; i < 3; i++) {
            char addrStr[20];
            sprintf(addrStr, "DD%d", 300 + i);
            float readVal;
            if (plc_client_read_typed(client, addrStr, DATA_TYPE_FLOAT, &readVal) == 0) {
                float diff = readVal - writeFloats[i];
                if (diff < 0) diff = -diff;
                printf("  %s = %.3f %s\n", addrStr, readVal, diff < 0.0001f ? "✓" : "✗");
            }
        }
    }
    
    // ========== 8. Mixed Device Types Random Read ==========
    print_separator("Mixed Device Types (Random Read)");
    
    printf("\n  Reading multiple device types in one request:\n");
    
    RandomReadItem items[4];
    items[0].deviceType = 0x44; items[0].address = 100; items[0].isBit = 0;  // D100
    items[1].deviceType = 0x4D; items[1].address = 50;  items[1].isBit = 1;  // M50
    items[2].deviceType = 0x4444; items[2].address = 200; items[2].isBit = 0; // DD200
    items[3].deviceType = 0x59; items[3].address = 10;  items[3].isBit = 1;   // Y10
    
    RandomReadResult results[4];
    
    if (plc_client_random_read(client, items, 4, results) == 0) {
        printf("  D100 = %u\n", results[0].value);
        printf("  M50  = %u (%s)\n", results[1].value, results[1].value ? "ON" : "OFF");
        printf("  DD200 = %u (0x%08X)\n", results[2].value, results[2].value);
        printf("  Y10  = %u (%s)\n", results[3].value, results[3].value ? "ON" : "OFF");
        printf("\n✅ Random read successful!\n");
    } else {
        printf("❌ Random read failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\n========================================\n");
    printf("  Batch Operations Complete\n");
    printf("========================================\n");
    
    return 0;
}