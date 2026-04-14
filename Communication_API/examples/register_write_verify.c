#include <stdio.h>
#include <windows.h>
#include "plc_client.h"

int main() {
    printf("========================================\n");
    printf("  Register Write-Verify Test\n");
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
    
    // ========== TEST 1: Write and Verify Single Register ==========
    printf("--- Test 1: Write and Verify Single Register ---\n");
    
    uint16_t testValues[] = {12345, 0, 65535, 1, 32767};
    int numTests = sizeof(testValues) / sizeof(testValues[0]);
    
    for (int i = 0; i < numTests; i++) {
        uint16_t writeValue = testValues[i];
        uint16_t readValue = 0;
        
        printf("\nTest %d: Writing D100 = %d... ", i + 1, writeValue);
        
        // Write to D100
        if (plc_client_write_register(client, 100, writeValue) != 0) {
            printf(" WRITE FAILED: %s\n", plc_client_get_last_error_string(client));
            continue;
        }
        
        // Small delay for PLC to process
        Sleep(100);
        
        // Read back from D100
        if (plc_client_read_register(client, 100, &readValue) != 0) {
            printf(" READ FAILED: %s\n", plc_client_get_last_error_string(client));
            continue;
        }
        
        // Verify
        if (writeValue == readValue) {
            printf("PASSED (Read: %d)\n", readValue);
        } else {
            printf("FAILED! Wrote %d, Read %d\n", writeValue, readValue);
        }
    }
    
    // ========== TEST 2: Write and Verify Multiple Registers ==========
    printf("\n--- Test 2: Batch Write and Verify ---\n");
    
    uint16_t writeRegs[5] = {100, 200, 300, 400, 500};
    uint16_t readRegs[5] = {0};
    
    printf("\nWriting to D200-D204: ");
    for (int i = 0; i < 5; i++) {
        printf("%d ", writeRegs[i]);
    }
    printf("\n");
    
    if (plc_client_write_registers(client, 200, 5, writeRegs) != 0) {
        printf(" Batch write failed: %s\n", plc_client_get_last_error_string(client));
    } else {
        printf(" Batch write successful\n");
        
        Sleep(100);
        
        if (plc_client_read_registers(client, 200, 5, readRegs) != 0) {
            printf(" Batch read failed: %s\n", plc_client_get_last_error_string(client));
        } else {
            printf("Read back: ");
            int allMatch = 1;
            for (int i = 0; i < 5; i++) {
                printf("%d ", readRegs[i]);
                if (readRegs[i] != writeRegs[i]) allMatch = 0;
            }
            printf("\n");
            
            if (allMatch) {
                printf("ALL VALUES MATCH!\n");
            } else {
                printf(" MISMATCH detected!\n");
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