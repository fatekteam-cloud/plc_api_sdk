#include <stdio.h>
#include <windows.h>
#include "plc_client.h"

int main() {
    printf("========================================\n");
    printf("  Discrete Write-Verify Test\n");
    printf("========================================\n\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("Connecting to %s:%d...\n", params.ipAddress, params.port);
    
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    
    printf(" Connected!\n\n");
    
    // ========== TEST 1: Single Discrete Write and Verify ==========
    printf("--- Test 1: Single Discrete (Y0) Write and Verify ---\n");
    
    uint8_t testPatterns[] = {1, 0, 1, 0, 1};
    int numTests = sizeof(testPatterns) / sizeof(testPatterns[0]);
    
    for (int i = 0; i < numTests; i++) {
        uint8_t writeValue = testPatterns[i];
        uint8_t readValue = 0;
        
        printf("\nTest %d: Setting Y0 = %d... ", i + 1, writeValue);
        
        // Write to Y0
        if (plc_client_write_discrete_single(client, 0x59, 0, writeValue) != 0) {
            printf(" WRITE FAILED: %s\n", plc_client_get_last_error_string(client));
            continue;
        }
        
        Sleep(100);
        
        // Read back from Y0
        if (plc_client_read_discrete_single(client, 0x59, 0, &readValue) != 0) {
            printf(" READ FAILED: %s\n", plc_client_get_last_error_string(client));
            continue;
        }
        
        // Verify
        if (writeValue == readValue) {
            printf(" PASSED (Read: %d)\n", readValue);
        } else {
            printf(" FAILED! Wrote %d, Read %d\n", writeValue, readValue);
        }
    }
    
    // ========== TEST 2: Batch Discrete Write and Verify ==========
    printf("\n--- Test 2: Batch Discrete (Y0-Y7) Write and Verify ---\n");
    
    // Test pattern: alternating 1,0,1,0,1,0,1,0
    uint8_t writePattern[8] = {1, 0, 1, 0, 1, 0, 1, 0};
    uint8_t readPattern[8] = {0};
    
    printf("\nWriting pattern to Y0-Y7: ");
    for (int i = 0; i < 8; i++) {
        printf("%d", writePattern[i]);
    }
    printf("\n");
    
    if (plc_client_write_discrete_batch(client, 0x59, 0, 8, writePattern) != 0) {
        printf(" Batch write failed: %s\n", plc_client_get_last_error_string(client));
    } else {
        printf(" Batch write successful\n");
        
        Sleep(100);
        
        if (plc_client_read_discrete_batch(client, 0x59, 0, 8, readPattern) != 0) {
            printf("❌ Batch read failed: %s\n", plc_client_get_last_error_string(client));
        } else {
            printf("Read back pattern: ");
            int allMatch = 1;
            for (int i = 0; i < 8; i++) {
                printf("%d", readPattern[i]);
                if (readPattern[i] != writePattern[i]) allMatch = 0;
            }
            printf("\n");
            
            if (allMatch) {
                printf(" ALL BITS MATCH!\n");
            } else {
                printf(" MISMATCH detected!\n");
            }
        }
    }
    
    // ========== TEST 3: Test Y10 SET/RESET ==========
    printf("\n--- Test 3: Y10 SET/RESET Test ---\n");
    
    // Test SET (ON)
    printf("\nSetting Y10 to ON (SET)... ");
    if (plc_client_control_discrete(client, 0x59, 10, DISCRETE_SET) != 0) {
        printf(" SET failed: %s\n", plc_client_get_last_error_string(client));
    } else {
        printf(" SET successful\n");
        Sleep(100);
        
        uint8_t y10Value;
        if (plc_client_read_discrete_single(client, 0x59, 10, &y10Value) == 0) {
            printf("   Y10 value after SET: %d %s\n", y10Value, y10Value ? "✅" : "❌");
        }
    }
    
    // Test RESET (OFF)
    printf("\nResetting Y10 to OFF (RESET)... ");
    if (plc_client_control_discrete(client, 0x59, 10, DISCRETE_RESET) != 0) {
        printf(" RESET failed: %s\n", plc_client_get_last_error_string(client));
    } else {
        printf(" RESET successful\n");
        Sleep(100);
        
        uint8_t y10Value;
        if (plc_client_read_discrete_single(client, 0x59, 10, &y10Value) == 0) {
            printf("   Y10 value after RESET: %d %s\n", y10Value, !y10Value ? "✅" : "❌");
        }
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\n========================================\n");
    printf("  Test Complete\n");
    printf("========================================\n");
    
    return 0;
}