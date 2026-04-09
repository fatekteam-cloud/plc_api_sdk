#include <stdio.h>
#include "plc_client.h"

int main() {
    printf("=== M-PLC Basic Read Example ===\n");
    
    // Create client
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    // Configure connection
    ConnectionParams params;
    params.ipAddress = "192.168.1.100";
    params.port = 500;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("Connecting to %s:%d...\n", params.ipAddress, params.port);
    
    // Connect
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    
    printf("Connected!\n");
    
    // Read register D100
    uint16_t value;
    if (plc_client_read_register(client, 100, &value) == 0) {
        printf("D100 = %d (0x%04X)\n", value, value);
    } else {
        printf("Read failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Disconnect
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("Done!\n");
    return 0;
}