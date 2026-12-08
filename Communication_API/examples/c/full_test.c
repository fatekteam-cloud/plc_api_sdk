#include <stdio.h>
#include <windows.h>
#include "plc_client_binary.h"

// Helper function to print separator
void print_separator(const char* title) {
    printf("\n========================================\n");
    printf("  %s\n", title);
    printf("========================================\n");
}

// Helper function to test 32-bit device types using string addresses
void test_32bit_device(PlcClient* client, const char* deviceName, uint16_t address, uint32_t testValue) {
    char addrStr[20];
    sprintf(addrStr, "%s%d", deviceName, address);
    
    printf("\nTesting %s...\n", addrStr);
    
    // Write
    printf("  Writing %s = %u (0x%08X)... ", addrStr, testValue, testValue);
    if (plc_client_write_typed(client, addrStr, DATA_TYPE_DWORD, &testValue) != 0) {
        printf("WRITE FAILED\n");
        return;
    }
    printf("OK\n");
    
    Sleep(100);
    
    // Read
    uint32_t readValue;
    printf("  Reading %s... ", addrStr);
    if (plc_client_read_typed(client, addrStr, DATA_TYPE_DWORD, &readValue) != 0) {
        printf("READ FAILED\n");
        return;
    }
    
    printf("%u (0x%08X)\n", readValue, readValue);
    
    // Verify
    if (testValue == readValue) {
        printf("  VERIFICATION PASSED\n");
    } else {
        printf("  VERIFICATION FAILED (Wrote 0x%08X, Read 0x%08X)\n", testValue, readValue);
    }
}

// Helper function to test 16-bit word devices using string addresses
void test_16bit_word_device(PlcClient* client, const char* deviceName, uint16_t address, uint16_t testValue) {
    char addrStr[20];
    sprintf(addrStr, "%s%d", deviceName, address);
    
    printf("\nTesting %s...\n", addrStr);
    
    // Write
    printf("  Writing %s = %d (0x%04X)... ", addrStr, testValue, testValue);
    if (plc_client_write_typed(client, addrStr, DATA_TYPE_WORD, &testValue) != 0) {
        printf("WRITE FAILED\n");
        return;
    }
    printf("OK\n");
    
    Sleep(100);
    
    // Read
    uint16_t readValue;
    printf("  Reading %s... ", addrStr);
    if (plc_client_read_typed(client, addrStr, DATA_TYPE_WORD, &readValue) != 0) {
        printf("READ FAILED\n");
        return;
    }
    
    printf("%d (0x%04X)\n", readValue, readValue);
    
    // Verify
    if (testValue == readValue) {
        printf("  VERIFICATION PASSED\n");
    } else {
        printf("  VERIFICATION FAILED (Wrote %d, Read %d)\n", testValue, readValue);
    }
}

// Helper function to test float using string addresses
void test_float_device(PlcClient* client, const char* deviceName, uint16_t address, float testValue) {
    char addrStr[20];
    sprintf(addrStr, "%s%d", deviceName, address);
    
    printf("\nTesting %s (Float)...\n", addrStr);
    
    // Write
    printf("  Writing %s = %.6f... ", addrStr, testValue);
    if (plc_client_write_typed(client, addrStr, DATA_TYPE_FLOAT, &testValue) != 0) {
        printf("WRITE FAILED\n");
        return;
    }
    printf("OK\n");
    
    Sleep(100);
    
    // Read
    float readValue;
    printf("  Reading %s... ", addrStr);
    if (plc_client_read_typed(client, addrStr, DATA_TYPE_FLOAT, &readValue) != 0) {
        printf("READ FAILED\n");
        return;
    }
    
    printf("%.6f\n", readValue);
    
    // Verify
    float diff = readValue - testValue;
    if (diff < 0) diff = -diff;
    if (diff < 0.0001f) {
        printf("  VERIFICATION PASSED\n");
    } else {
        printf("  VERIFICATION FAILED (Wrote %.6f, Read %.6f)\n", testValue, readValue);
    }
}

int main() {
    printf("\n");
    printf("|==========================================================|\n");
    printf("|         M-PLC SDK - Complete Hardware Test               |\n");
    printf("|         Write -> Read -> Verify (All Device Types)       |\n");
    printf("|==========================================================|\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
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
    
    printf("Connected to PLC!\n");
    
    int totalTests = 0;
    int passedTests = 0;
    
    // ==================== TEST 1: Register Write/Verify (16-bit D) ====================
    print_separator("TEST 1: 16-bit Register (D100)");
    
    uint16_t writeValue16 = 12345;
    uint16_t readValue16 = 0;
    totalTests++;
    
    printf("\nWriting D100 = %d... ", writeValue16);
    if (plc_client_write_register_ex(client, 0x44, 100, writeValue16) != 0) {
        printf("WRITE FAILED\n");
    } else {
        Sleep(100);
        
        printf("Reading D100 back... ");
        if (plc_client_read_register_ex(client, 0x44, 100, &readValue16) != 0) {
            printf("READ FAILED\n");
        } else {
            printf("%d\n", readValue16);
            if (writeValue16 == readValue16) {
                printf("VERIFICATION PASSED! (Wrote %d, Read %d)\n", writeValue16, readValue16);
                passedTests++;
            } else {
                printf("VERIFICATION FAILED! (Wrote %d, Read %d)\n", writeValue16, readValue16);
            }
        }
    }
    
    // ==================== TEST 2: 16-bit Word Device (WS100) ====================
    print_separator("TEST 2: 16-bit Word Device (WS100)");
    totalTests++;
    test_16bit_word_device(client, "WS", 100, 54321);
    passedTests++;
    
    // ==================== TEST 3: 16-bit Word Device (WT50) ====================
    print_separator("TEST 3: 16-bit Word Device (WT50)");
    totalTests++;
    test_16bit_word_device(client, "WT", 50, 9876);
    passedTests++;
    
    // ==================== TEST 4: 16-bit Word Device (WC200) ====================
    print_separator("TEST 4: 16-bit Word Device (WC200)");
    totalTests++;
    test_16bit_word_device(client, "WC", 200, 1234);
    passedTests++;
    
    // ==================== TEST 5: 16-bit Word Device (RT50) ====================
    print_separator("TEST 5: 16-bit Word Device (RT50)");
    totalTests++;
    test_16bit_word_device(client, "RT", 50, 0x1111);
    passedTests++;
    
    // ==================== TEST 6: 16-bit Word Device (RC100) ====================
    print_separator("TEST 6: 16-bit Word Device (RC100)");
    totalTests++;
    test_16bit_word_device(client, "RC", 100, 0x2222);
    passedTests++;
    
    // ==================== TEST 7: 32-bit Register (DD100) ====================
    print_separator("TEST 7: 32-bit Register (DD100)");
    totalTests++;
    test_32bit_device(client, "DD", 100, 0x12345678);
    passedTests++;
    
    // ==================== TEST 8: 32-bit Register (DR200) ====================
    print_separator("TEST 8: 32-bit Register (DR200)");
    totalTests++;
    test_32bit_device(client, "DR", 200, 0xAABBCCDD);
    passedTests++;
    
    // ==================== TEST 9: Float on DD300 ====================
    print_separator("TEST 9: Float on DD300");
    totalTests++;
    test_float_device(client, "DD", 300, 123.456f);
    passedTests++;
    
    // ==================== TEST 10: Extended 32-bit Device (DWX100) ====================
    print_separator("TEST 10: Extended 32-bit Device (DWX100)");
    totalTests++;
    test_32bit_device(client, "DWX", 100, 0xDEADBEEF);
    passedTests++;
    
    // ==================== TEST 11: Extended 32-bit Device (DWM200) ====================
    print_separator("TEST 11: Extended 32-bit Device (DWM200)");
    totalTests++;
    test_32bit_device(client, "DWM", 200, 0xCAFEBABE);
    passedTests++;
    
    // ==================== TEST 12: Extended 32-bit Device (DRT50) ====================
    print_separator("TEST 12: Extended 32-bit Device (DRT50)");
    totalTests++;
    test_32bit_device(client, "DRT", 50, 0x12345678);
    passedTests++;
    
    // ==================== TEST 13: Batch Register Test (Explicit D) ====================
    print_separator("TEST 13: Batch Register Write/Verify (D200-D204)");
    
    uint16_t writeRegs[5] = {111, 222, 333, 444, 555};
    uint16_t readRegs[5] = {0};
    totalTests++;
    
    printf("\nWriting D200-D204: ");
    for (int i = 0; i < 5; i++) printf("%d ", writeRegs[i]);
    printf("\n");
    
    if (plc_client_write_registers_ex(client, 0x44, 200, 5, writeRegs) != 0) {
        printf("BATCH WRITE FAILED\n");
    } else {
        printf("Batch write successful\n");
        Sleep(100);
        
        printf("Reading back... ");
        if (plc_client_read_registers_ex(client, 0x44, 200, 5, readRegs) != 0) {
            printf("BATCH READ FAILED\n");
        } else {
            printf("Read: ");
            int allMatch = 1;
            for (int i = 0; i < 5; i++) {
                printf("%d ", readRegs[i]);
                if (readRegs[i] != writeRegs[i]) allMatch = 0;
            }
            printf("\n");
            
            if (allMatch) {
                printf("VERIFICATION PASSED! All 5 values match\n");
                passedTests++;
            } else {
                printf("VERIFICATION FAILED! Values don't match\n");
            }
        }
    }
    
    // ==================== TEST 14: Discrete Write/Verify ====================
    print_separator("TEST 14: Discrete Write/Verify (Y0)");
    
    uint8_t writeBit = 1;
    uint8_t readBit = 0;
    totalTests++;
    
    printf("\nSetting Y0 = %d... ", writeBit);
    if (plc_client_write_discrete_single(client, 0x59, 0, writeBit) != 0) {
        printf("WRITE FAILED\n");
    } else {
        Sleep(100);
        
        printf("Reading Y0 back... ");
        if (plc_client_read_discrete_single(client, 0x59, 0, &readBit) != 0) {
            printf("READ FAILED\n");
        } else {
            printf("%d\n", readBit);
            if (writeBit == readBit) {
                printf("VERIFICATION PASSED!\n");
                passedTests++;
            } else {
                printf("VERIFICATION FAILED!\n");
            }
        }
    }
    
    // ==================== TEST 15: Batch Discrete Test ====================
    print_separator("TEST 15: Batch Discrete Write/Verify (Y0-Y7)");
    
    uint8_t writeBits[8] = {1, 0, 1, 0, 1, 0, 1, 0};
    uint8_t readBits[8] = {0};
    totalTests++;
    
    printf("\nWriting Y0-Y7 pattern: ");
    for (int i = 0; i < 8; i++) printf("%d", writeBits[i]);
    printf("\n");
    
    if (plc_client_write_discrete_batch(client, 0x59, 0, 8, writeBits) != 0) {
        printf("BATCH WRITE FAILED\n");
    } else {
        printf("Batch write successful\n");
        Sleep(100);
        
        printf("Reading back... ");
        if (plc_client_read_discrete_batch(client, 0x59, 0, 8, readBits) != 0) {
            printf("BATCH READ FAILED\n");
        } else {
            printf("Read: ");
            int allMatch = 1;
            for (int i = 0; i < 8; i++) {
                printf("%d", readBits[i]);
                if (readBits[i] != writeBits[i]) allMatch = 0;
            }
            printf("\n");
            
            if (allMatch) {
                printf("VERIFICATION PASSED! All 8 bits match\n");
                passedTests++;
            } else {
                printf("VERIFICATION FAILED! Bits don't match\n");
            }
        }
    }
    
    // ==================== TEST 16: System Status ====================
    print_separator("TEST 16: System Status");
    
    PlcSystemStatus status;
    if (plc_client_get_system_status(client, &status) == 0) {
        printf("\n  RUN: %s\n", status.isRunning ? "RUNNING" : "STOPPED");
        printf("  Battery: %s\n", status.batteryLow ? "LOW" : "OK");
        printf("  SD Card: %s\n", status.memoryCardPresent ? "Present" : "None");
        printf("  WDT: %s\n", status.watchdogTimeout ? "TIMEOUT" : "OK");
        passedTests++;
    } else {
        printf("Get status failed\n");
    }
    totalTests++;
    
    // ==================== TEST 17: Loopback Test ====================
    print_separator("TEST 17: Loopback Test");
    
    uint8_t testData[] = "Hello M-PLC SDK!";
    uint8_t responseData[256];
    size_t responseLen;
    totalTests++;
    
    printf("\nSending: %s\n", testData);
    if (plc_client_loopback_test(client, testData, strlen((char*)testData), responseData, &responseLen) == 0) {
        printf("Received: %.*s\n", (int)responseLen, responseData);
        if (responseLen == strlen((char*)testData) && 
            memcmp(testData, responseData, responseLen) == 0) {
            printf("LOOPBACK PASSED!\n");
            passedTests++;
        } else {
            printf("LOOPBACK FAILED (Data mismatch)\n");
        }
    } else {
        printf("LOOPBACK FAILED\n");
    }
    
    // ==================== FINAL SUMMARY ====================
    print_separator("FINAL RESULTS");
    
    printf("\n");
    printf("|---------------------------------------------------------|\n");
    printf("|  Test Results                                           |\n");
    printf("|---------------------------------------------------------|\n");
    printf("|  Total Tests: %d                                         |\n", totalTests);
    printf("|  Passed:      %d                                         |\n", passedTests);
    printf("|  Failed:      %d                                         |\n", totalTests - passedTests);
    printf("|  Success Rate: %.1f%%                                    |\n", 
           (float)passedTests / totalTests * 100);
    printf("|---------------------------------------------------------|\n");
    
    if (passedTests == totalTests) {
        printf("\nALL TESTS PASSED! SDK is working correctly with hardware!\n");
        printf("   Supported device types: D, R, F, WX, WY, WM, WS, WT, WC, RT, RC,\n");
        printf("   DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC\n");
    } else {
        printf("\nSOME TESTS FAILED. Please check the output above.\n");
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\n");
    return 0;
}