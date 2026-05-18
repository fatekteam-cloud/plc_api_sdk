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
    printf("|         M-PLC SDK - Complete Hardware Test               |\n");
    printf("|         Write → Read → Verify                            |\n");
    printf("|==========================================================|\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("❌ Failed to create client\n");
        return 1;
    }
    
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("\nConnecting to %s:%d...\n", params.ipAddress, params.port);
    
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    
    printf("Connected to PLC!\n");
    
    int totalTests = 0;
    int passedTests = 0;
    
    // ==================== TEST 1: Register Write/Verify (16-bit) ====================
    print_separator("TEST 1: Register Write/Verify (D100)");
    
    uint16_t writeValue = 12345;
    uint16_t readValue = 0;
    totalTests++;
    
    printf("\nWriting D100 = %d... ", writeValue);
    if (plc_client_write_register(client, 100, writeValue) != 0) {
        printf("WRITE FAILED\n");
    } else {
        Sleep(100);
        
        printf("📖 Reading D100 back... ");
        if (plc_client_read_register(client, 100, &readValue) != 0) {
            printf("READ FAILED\n");
        } else {
            printf("%d\n", readValue);
            if (writeValue == readValue) {
                printf("VERIFICATION PASSED! (Wrote %d, Read %d)\n", writeValue, readValue);
                passedTests++;
            } else {
                printf("VERIFICATION FAILED! (Wrote %d, Read %d)\n", writeValue, readValue);
            }
        }
    }
    
    // ==================== TEST 2: 32-bit Register Write/Verify ====================
    print_separator("TEST 2: 32-bit Register Write/Verify (DD100)");
    
    uint32_t writeDWord = 0x12345678;
    uint32_t readDWord = 0;
    totalTests++;
    
    printf("\nWriting DD100 = 0x%08X (%u)... ", writeDWord, writeDWord);
    if (plc_client_write_typed(client, "DD100", DATA_TYPE_DWORD, &writeDWord) != 0) {
        printf("WRITE FAILED\n");
    } else {
        Sleep(100);
        
        printf("Reading DD100 back... ");
        if (plc_client_read_typed(client, "DD100", DATA_TYPE_DWORD, &readDWord) != 0) {
            printf("READ FAILED\n");
        } else {
            printf("0x%08X (%u)\n", readDWord, readDWord);
            if (writeDWord == readDWord) {
                printf("VERIFICATION PASSED!\n");
                passedTests++;
            } else {
                printf("VERIFICATION FAILED!\n");
            }
        }
    }
    
    // ==================== TEST 3: Float Write/Verify ====================
    print_separator("TEST 3: Float Write/Verify (DD200)");
    
    float writeFloat = 123.456f;
    float readFloat = 0;
    totalTests++;
    
    printf("\nWriting DD200 = %.3f... ", writeFloat);
    if (plc_client_write_typed(client, "DD200", DATA_TYPE_FLOAT, &writeFloat) != 0) {
        printf("WRITE FAILED\n");
    } else {
        Sleep(100);
        
        printf(" Reading DD200 back... ");
        if (plc_client_read_typed(client, "DD200", DATA_TYPE_FLOAT, &readFloat) != 0) {
            printf(" READ FAILED\n");
        } else {
            printf("%.3f\n", readFloat);
            if (writeFloat == readFloat) {
                printf("VERIFICATION PASSED!\n");
                passedTests++;
            } else {
                printf("VERIFICATION FAILED!\n");
            }
        }
    }
    
    // ==================== TEST 4: Batch Register Test ====================
    print_separator("TEST 4: Batch Register Write/Verify (D200-D204)");
    
    uint16_t writeRegs[5] = {111, 222, 333, 444, 555};
    uint16_t readRegs[5] = {0};
    totalTests++;
    
    printf("\nWriting D200-D204: ");
    for (int i = 0; i < 5; i++) printf("%d ", writeRegs[i]);
    printf("\n");
    
    if (plc_client_write_registers(client, 200, 5, writeRegs) != 0) {
        printf("BATCH WRITE FAILED\n");
    } else {
        printf("Batch write successful\n");
        Sleep(100);
        
        printf("Reading back... ");
        if (plc_client_read_registers(client, 200, 5, readRegs) != 0) {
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
    
    // ==================== TEST 5: Discrete Write/Verify ====================
    print_separator("TEST 5: Discrete Write/Verify (Y0)");
    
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
    
    // ==================== TEST 6: Batch Discrete Test ====================
    print_separator("TEST 6: Batch Discrete Write/Verify (Y0-Y7)");
    
    uint8_t writeBits[8] = {1, 0, 1, 0, 1, 0, 1, 0};
    uint8_t readBits[8] = {0};
    totalTests++;
    
    printf("\n Writing Y0-Y7 pattern: ");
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
    
    // ==================== TEST 7: System Status ====================
    print_separator("TEST 7: System Status");
    
    PlcSystemStatus status;
    if (plc_client_get_system_status(client, &status) == 0) {
        printf("\n  RUN: %s\n", status.isRunning ? "RUNNING" : "STOPPED");
        printf("  Battery: %s\n", status.batteryLow ? "LOW" : "OK");
        printf("  SD Card: %s\n", status.memoryCardPresent ? "Present" : "None");
        passedTests++;
    } else {
        printf("Get status failed\n");
    }
    totalTests++;
    
    // ==================== FINAL SUMMARY ====================
    print_separator("FINAL RESULTS");
    
    printf("\n");
    printf("|─────────────────────────────────────────────────────────|\n");
    printf("|  Test Results                                           |\n");
    printf("|─────────────────────────────────────────────────────────|\n");
    printf("|  Total Tests: %d                                         |\n", totalTests);
    printf("|  Passed:      %d                                         |\n", passedTests);
    printf("|  Failed:      %d                                         |\n", totalTests - passedTests);
    printf("|  Success Rate: %.1f%%                                    |\n", 
           (float)passedTests / totalTests * 100);
    printf("|─────────────────────────────────────────────────────────|\n");
    
    if (passedTests == totalTests) {
        printf("\n🎉 ALL TESTS PASSED! SDK is working correctly with hardware!\n");
    } else {
        printf("\n⚠️ SOME TESTS FAILED. Please check the output above.\n");
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\n");
    return 0;
}