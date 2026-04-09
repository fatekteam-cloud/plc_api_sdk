#include <stdio.h>
#include "plc_client.h"

int main() {
    printf("=== M-PLC Discrete Operations Example ===\n\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    ConnectionParams params;
    params.ipAddress = "192.168.1.100";
    params.port = 500;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("Connecting to %s:%d...\n", params.ipAddress, params.port);
    
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        printf("\nNote: This example requires an actual M-PLC.\n");
        plc_client_destroy(client);
        return 1;
    }
    
    printf("Connected!\n\n");
    
    // Example 1: Single point read/write (using _single functions)
    printf("Example 1: Single Point Operations\n");
    printf("----------------------------------\n");
    
    uint8_t value;
    if (plc_client_read_discrete_single(client, 0x58, 0, &value) == 0) {
        printf("X0 = %d\n", value);
    }
    
    if (plc_client_write_discrete_single(client, 0x59, 10, 1) == 0) {
        printf("Y10 = ON\n");
    }
    
    // Example 2: Batch read (8 points from Y0)
    printf("\nExample 2: Batch Read (Y0-Y7)\n");
    printf("------------------------------\n");
    
    uint8_t values[8];
    if (plc_client_read_discrete_batch(client, 0x59, 0, 8, values) == 0) {
        printf("Y0-Y7: ");
        for (int i = 0; i < 8; i++) {
            printf("%d", values[i]);
        }
        printf("\n");
    } else {
        printf("Batch read failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Example 3: Batch write (pattern to Y0-Y7)
    printf("\nExample 3: Batch Write (Y0-Y7)\n");
    printf("-------------------------------\n");
    
    uint8_t writeValues[8] = {1, 0, 1, 0, 1, 0, 1, 0};
    if (plc_client_write_discrete_batch(client, 0x59, 0, 8, writeValues) == 0) {
        printf("Pattern 10101010 written to Y0-Y7\n");
    } else {
        printf("Batch write failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\nDone!\n");
    return 0;
}