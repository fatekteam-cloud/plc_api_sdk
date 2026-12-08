#include <stdio.h>
#include <windows.h>
#include "plc_client_binary.h"

int main() {
    printf("========================================\n");
    printf("  Enable/Disable Test (CMD 43H & 42H)\n");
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
    
    // ========== STEP 1: Read Current Enable Status ==========
    printf("--- Step 1: Read Current Enable Status ---\n");
    uint8_t enabled[8];
    if (plc_client_read_enable_status(client, 0x59, 0, 8, enabled) == 0) {
        printf("Current Y0-Y7 Enable Status:\n");
        for (int i = 0; i < 8; i++) {
            printf("  Y%d: %s\n", i, enabled[i] ? "ENABLED" : "DISABLED");
        }
    } else {
        printf("Failed to read enable status: %s\n", plc_client_get_last_error_string(client));
    }
    
    // ========== STEP 2: Try to ENABLE a point (Y0) ==========
    printf("\n--- Step 2: Enable Y0 using Single Discrete Control ---\n");
    printf("Sending ENABLE command to Y0...\n");
    
    // Using CMD 42H with action ENABLE (0x02)
    if (plc_client_control_discrete(client, 0x59, 0, DISCRETE_ENABLE) == 0) {
        printf("ENABLE command sent successfully\n");
    } else {
        printf("ENABLE failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    Sleep(500);
    
    // Read back to verify
    printf("\nReading back enable status after ENABLE...\n");
    if (plc_client_read_enable_status(client, 0x59, 0, 8, enabled) == 0) {
        printf("Updated Y0-Y7 Enable Status:\n");
        for (int i = 0; i < 8; i++) {
            printf("  Y%d: %s\n", i, enabled[i] ? "ENABLED" : "DISABLED");
        }
    }
    
    // ========== STEP 3: Try to DISABLE a point (Y0) ==========
    printf("\n--- Step 3: Disable Y0 using Single Discrete Control ---\n");
    printf("Sending DISABLE command to Y0...\n");
    
    // Using CMD 42H with action DISABLE (0x01)
    if (plc_client_control_discrete(client, 0x59, 0, DISCRETE_DISABLE) == 0) {
        printf("DISABLE command sent successfully\n");
    } else {
        printf("DISABLE failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    Sleep(500);
    
    // Read back to verify
    printf("\nReading back enable status after DISABLE...\n");
    if (plc_client_read_enable_status(client, 0x59, 0, 8, enabled) == 0) {
        printf("Updated Y0-Y7 Enable Status:\n");
        for (int i = 0; i < 8; i++) {
            printf("  Y%d: %s\n", i, enabled[i] ? "ENABLED" : "DISABLED");
        }
    }
    
    // ========== STEP 4: Test writing actual value to disabled point ==========
    printf("\n--- Step 4: Test Writing to Disabled Point (Y0) ---\n");
    printf("Trying to write Y0 = ON while disabled...\n");
    
    if (plc_client_write_discrete_single(client, 0x59, 0, 1) == 0) {
        printf("Write command sent (may or may not take effect)\n");
    }
    
    Sleep(500);
    
    // Read actual output value
    uint8_t outputValue;
    if (plc_client_read_discrete_single(client, 0x59, 0, &outputValue) == 0) {
        printf("Actual Y0 output value: %d (DISABLED points are forced OFF)\n", outputValue);
    }
    
    // ========== STEP 5: Re-enable and test ==========
    printf("\n--- Step 5: Re-enable Y0 and Test ---\n");
    printf("Enabling Y0 again...\n");
    
    if (plc_client_control_discrete(client, 0x59, 0, DISCRETE_ENABLE) == 0) {
        printf("ENABLE command sent\n");
    }
    
    Sleep(500);
    
    printf("Writing Y0 = ON...\n");
    if (plc_client_write_discrete_single(client, 0x59, 0, 1) == 0) {
        printf("Write command sent\n");
    }
    
    Sleep(500);
    
    if (plc_client_read_discrete_single(client, 0x59, 0, &outputValue) == 0) {
        printf("Actual Y0 output value: %d (should be 1)\n", outputValue);
    }
    
    // ========== STEP 6: Final Status ==========
    printf("\n--- Step 6: Final Enable Status ---\n");
    if (plc_client_read_enable_status(client, 0x59, 0, 8, enabled) == 0) {
        printf("Final Y0-Y7 Enable Status:\n");
        for (int i = 0; i < 8; i++) {
            printf("  Y%d: %s\n", i, enabled[i] ? "ENABLED" : "DISABLED");
        }
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\n========================================\n");
    printf("  Test Complete\n");
    printf("========================================\n");
    printf("\nNote: If the PLC shows the output LED changing,\n");
    printf("      the enable/disable commands are working!\n");
    
    return 0;
}