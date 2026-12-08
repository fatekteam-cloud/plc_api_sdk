#include <stdio.h>
#include <windows.h>
#include "plc_client_binary.h"

// Helper function to test 16-bit register using string addresses
void test_16bit_register(PlcClient* client, const char* deviceName, uint16_t address, uint16_t testValue) {
    char addrStr[20];
    sprintf(addrStr, "%s%d", deviceName, address);
    
    printf("\n  Testing %s = %d... ", addrStr, testValue);
    
    // Write
    if (plc_client_write_typed(client, addrStr, DATA_TYPE_WORD, &testValue) != 0) {
        printf("WRITE FAILED: %s\n", plc_client_get_last_error_string(client));
        return;
    }
    
    Sleep(100);
    
    // Read
    uint16_t readValue;
    if (plc_client_read_typed(client, addrStr, DATA_TYPE_WORD, &readValue) != 0) {
        printf("READ FAILED: %s\n", plc_client_get_last_error_string(client));
        return;
    }
    
    // Verify
    if (testValue == readValue) {
        printf("PASSED (Read: %d)\n", readValue);
    } else {
        printf("FAILED! Wrote %d, Read %d\n", testValue, readValue);
    }
}

// Helper function to test 32-bit register using string addresses
void test_32bit_register(PlcClient* client, const char* deviceName, uint16_t address, uint32_t testValue) {
    char addrStr[20];
    sprintf(addrStr, "%s%d", deviceName, address);
    
    printf("\n  Testing %s = %u (0x%08X)... ", addrStr, testValue, testValue);
    
    // Write
    if (plc_client_write_typed(client, addrStr, DATA_TYPE_DWORD, &testValue) != 0) {
        printf("WRITE FAILED: %s\n", plc_client_get_last_error_string(client));
        return;
    }
    
    Sleep(100);
    
    // Read
    uint32_t readValue;
    if (plc_client_read_typed(client, addrStr, DATA_TYPE_DWORD, &readValue) != 0) {
        printf("READ FAILED: %s\n", plc_client_get_last_error_string(client));
        return;
    }
    
    // Verify
    if (testValue == readValue) {
        printf("PASSED (Read: %u / 0x%08X)\n", readValue, readValue);
    } else {
        printf("FAILED! Wrote %u, Read %u\n", testValue, readValue);
    }
}

// Helper function to test float using string addresses
void test_float_register(PlcClient* client, const char* deviceName, uint16_t address, float testValue) {
    char addrStr[20];
    sprintf(addrStr, "%s%d", deviceName, address);
    
    printf("\n  Testing %s = %.6f... ", addrStr, testValue);
    
    // Write
    if (plc_client_write_typed(client, addrStr, DATA_TYPE_FLOAT, &testValue) != 0) {
        printf("WRITE FAILED: %s\n", plc_client_get_last_error_string(client));
        return;
    }
    
    Sleep(100);
    
    // Read
    float readValue;
    if (plc_client_read_typed(client, addrStr, DATA_TYPE_FLOAT, &readValue) != 0) {
        printf("READ FAILED: %s\n", plc_client_get_last_error_string(client));
        return;
    }
    
    // Verify
    float diff = readValue - testValue;
    if (diff < 0) diff = -diff;
    if (diff < 0.0001f) {
        printf("PASSED (Read: %.6f)\n", readValue);
    } else {
        printf("FAILED! Wrote %.6f, Read %.6f\n", testValue, readValue);
    }
}

int main() {
    printf("========================================\n");
    printf("  Register Write-Verify Test\n");
    printf("  (All Device Types)\n");
    printf("========================================\n\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    // ========== Connection Selection ==========
    printf("Connection Options:\n");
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
        printf("Invalid choice!\n");
        plc_client_destroy(client);
        return 1;
    }
    
    if (result != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    
    printf("Connected to PLC!\n\n");
    
    // ========== SECTION 1: 16-bit Register Tests ==========
    printf("========================================\n");
    printf("  SECTION 1: 16-bit Register Tests (D, R, F)\n");
    printf("========================================\n");
    
    // Test D register
    printf("\n--- D Register (Data Register) ---");
    uint16_t testValues16[] = {12345, 0, 65535, 1, 32767, 50000};
    for (int i = 0; i < 6; i++) {
        test_16bit_register(client, "D", 100 + i, testValues16[i]);
    }
    
    // Test R register
    printf("\n--- R Register ---");
    test_16bit_register(client, "R", 100, 54321);
    test_16bit_register(client, "R", 101, 0);
    test_16bit_register(client, "R", 102, 65535);
    
    // Test F register
    printf("\n--- F Register (File Register) ---");
    test_16bit_register(client, "F", 100, 9876);
    test_16bit_register(client, "F", 101, 1234);
    
    // ========== SECTION 2: 16-bit Word Device Tests ==========
    printf("\n========================================\n");
    printf("  SECTION 2: 16-bit Word Device Tests\n");
    printf("  (WX/WY/WM/WS/WT/WC/RT/RC)\n");
    printf("========================================\n");
    
    printf("\n--- WX (Word Input - Read Only) ---");
    test_16bit_register(client, "WX", 100, 0xABCD);
    
    printf("\n--- WY (Word Output) ---");
    test_16bit_register(client, "WY", 100, 0x1234);
    test_16bit_register(client, "WY", 101, 5678);
    
    printf("\n--- WM (Word Internal) ---");
    test_16bit_register(client, "WM", 100, 0xDEAD);
    test_16bit_register(client, "WM", 101, 0xBEEF);
    
    printf("\n--- WS (Word Step) ---");
    test_16bit_register(client, "WS", 100, 0xCAFE);
    test_16bit_register(client, "WS", 101, 0xBABE);
    
    printf("\n--- WT (Word Timer) ---");
    test_16bit_register(client, "WT", 50, 0x1234);
    test_16bit_register(client, "WT", 51, 5678);
    
    printf("\n--- WC (Word Counter) ---");
    test_16bit_register(client, "WC", 200, 0x4321);
    test_16bit_register(client, "WC", 201, 8765);
    
    // ADDED: RT and RC tests
    printf("\n--- RT (Retentive Timer) ---");
    test_16bit_register(client, "RT", 50, 0x1111);
    test_16bit_register(client, "RT", 51, 0x2222);
    
    printf("\n--- RC (Retentive Counter) ---");
    test_16bit_register(client, "RC", 100, 0x3333);
    test_16bit_register(client, "RC", 101, 0x4444);
    
    // ========== SECTION 3: 32-bit Register Tests ==========
    printf("\n========================================\n");
    printf("  SECTION 3: 32-bit Register Tests (DD/DR/DF)\n");
    printf("========================================\n");
    
    uint32_t testValues32[] = {0x12345678, 0, 0xFFFFFFFF, 0x0000FFFF, 0xFFFF0000, 0x89ABCDEF};
    
    printf("\n--- DD (Double Data Register) ---");
    for (int i = 0; i < 6; i++) {
        test_32bit_register(client, "DD", 100 + i, testValues32[i]);
    }
    
    printf("\n--- DR (Double Register) ---");
    test_32bit_register(client, "DR", 200, 0xAABBCCDD);
    test_32bit_register(client, "DR", 201, 0x11223344);
    
    printf("\n--- DF (Double File Register) ---");
    test_32bit_register(client, "DF", 300, 0x55667788);
    test_32bit_register(client, "DF", 301, 0x99AABBCC);
    
    // ========== SECTION 4: Extended 32-bit Device Tests ==========
    printf("\n========================================\n");
    printf("  SECTION 4: Extended 32-bit Device Tests\n");
    printf("  (DWX/DWY/DWM/DWS/DWT/DWC/DRT/DRC)\n");
    printf("========================================\n");
    
    printf("\n--- DWX (Double Word Input) ---");
    test_32bit_register(client, "DWX", 100, 0xDEADBEEF);
    
    printf("\n--- DWY (Double Word Output) ---");
    test_32bit_register(client, "DWY", 100, 0xCAFEBABE);
    test_32bit_register(client, "DWY", 101, 0x12345678);
    
    printf("\n--- DWM (Double Word Internal) ---");
    test_32bit_register(client, "DWM", 100, 0x89ABCDEF);
    test_32bit_register(client, "DWM", 101, 0x01234567);
    
    printf("\n--- DWS (Double Word Step) ---");
    test_32bit_register(client, "DWS", 100, 0xFEDCBA98);
    test_32bit_register(client, "DWS", 101, 0x76543210);
    
    printf("\n--- DWT (Double Word Timer) ---");
    test_32bit_register(client, "DWT", 50, 0x11112222);
    test_32bit_register(client, "DWT", 51, 0x33334444);
    
    printf("\n--- DWC (Double Word Counter) ---");
    test_32bit_register(client, "DWC", 200, 0x55556666);
    test_32bit_register(client, "DWC", 201, 0x77778888);
    
    printf("\n--- DRT (Double Retentive Timer) ---");
    test_32bit_register(client, "DRT", 100, 0x9999AAAA);
    test_32bit_register(client, "DRT", 101, 0xBBBBCCCC);
    
    printf("\n--- DRC (Double Retentive Counter) ---");
    test_32bit_register(client, "DRC", 100, 0xDDDDEEEE);
    test_32bit_register(client, "DRC", 101, 0xFFFF0000);
    
    // ========== SECTION 5: Float Tests (IEEE 754) ==========
    printf("\n========================================\n");
    printf("  SECTION 5: Float Tests (IEEE 754)\n");
    printf("========================================\n");
    
    float floatValues[] = {123.456f, 3.14159f, 0.0f, -123.456f, 98765.4321f, 0.0001f};
    
    printf("\n--- Float on DD ---");
    for (int i = 0; i < 6; i++) {
        test_float_register(client, "DD", 500 + i, floatValues[i]);
    }
    
    printf("\n--- Float on DR ---");
    test_float_register(client, "DR", 600, 2.71828f);
    test_float_register(client, "DR", 601, -3.14159f);
    
    printf("\n--- Float on DF ---");
    test_float_register(client, "DF", 700, 1.41421f);
    test_float_register(client, "DF", 701, 0.57721f);
    
    printf("\n--- Float on DWS ---");
    test_float_register(client, "DWS", 200, 99.999f);
    
    printf("\n--- Float on DWT ---");
    test_float_register(client, "DWT", 100, 88.888f);
    
    // ========== SECTION 6: Batch Write and Verify ==========
    printf("\n========================================\n");
    printf("  SECTION 6: Batch Write and Verify\n");
    printf("========================================\n");
    
    // Test 6.1: Batch on D registers (16-bit)
    printf("\n--- Batch Test 1: D200-D204 (16-bit) ---\n");
    
    uint16_t writeRegs16[5] = {100, 200, 300, 400, 500};
    uint16_t readRegs16[5] = {0};
    
    printf("  Writing to D200-D204: ");
    for (int i = 0; i < 5; i++) {
        printf("%d ", writeRegs16[i]);
    }
    printf("\n");
    
    if (plc_client_write_registers_ex(client, 0x44, 200, 5, writeRegs16) != 0) {
        printf("  Batch write failed: %s\n", plc_client_get_last_error_string(client));
    } else {
        printf("  Batch write successful\n");
        
        Sleep(100);
        
        if (plc_client_read_registers_ex(client, 0x44, 200, 5, readRegs16) != 0) {
            printf("  Batch read failed: %s\n", plc_client_get_last_error_string(client));
        } else {
            printf("  Read back: ");
            int allMatch = 1;
            for (int i = 0; i < 5; i++) {
                printf("%d ", readRegs16[i]);
                if (readRegs16[i] != writeRegs16[i]) allMatch = 0;
            }
            printf("\n");
            
            if (allMatch) {
                printf("  ALL VALUES MATCH!\n");
            } else {
                printf("  MISMATCH detected!\n");
            }
        }
    }
    
    // Test 6.2: Batch on DD registers (32-bit) using string addresses
    printf("\n--- Batch Test 2: DD200-DD203 (32-bit) ---\n");
    
    uint32_t writeRegs32[4] = {0x11111111, 0x22222222, 0x33333333, 0x44444444};
    uint32_t readRegs32[4] = {0};
    
    printf("  Writing to DD200-DD203:\n");
    for (int i = 0; i < 4; i++) {
        printf("    DD%d = 0x%08X\n", 200 + i, writeRegs32[i]);
    }
    
    int batch32Passed = 1;
    for (int i = 0; i < 4; i++) {
        char addrStr[20];
        sprintf(addrStr, "DD%d", 200 + i);
        if (plc_client_write_typed(client, addrStr, DATA_TYPE_DWORD, &writeRegs32[i]) != 0) {
            printf("  Write to %s failed\n", addrStr);
            batch32Passed = 0;
        }
    }
    
    if (batch32Passed) {
        printf("  All writes successful\n");
        Sleep(100);
        
        for (int i = 0; i < 4; i++) {
            char addrStr[20];
            sprintf(addrStr, "DD%d", 200 + i);
            if (plc_client_read_typed(client, addrStr, DATA_TYPE_DWORD, &readRegs32[i]) != 0) {
                printf("  Read from %s failed\n", addrStr);
                batch32Passed = 0;
            }
        }
        
        if (batch32Passed) {
            printf("  Read back:\n");
            int allMatch = 1;
            for (int i = 0; i < 4; i++) {
                printf("    DD%d = 0x%08X\n", 200 + i, readRegs32[i]);
                if (readRegs32[i] != writeRegs32[i]) allMatch = 0;
            }
            
            if (allMatch) {
                printf("  ALL 32-bit VALUES MATCH!\n");
            } else {
                printf("  MISMATCH detected!\n");
            }
        }
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\n========================================\n");
    printf("  Test Complete\n");
    printf("========================================\n");
    
    return 0;
}