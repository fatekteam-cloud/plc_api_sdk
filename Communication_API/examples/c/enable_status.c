#include <stdio.h>
#include "plc_client_binary.h"

int main() {
    printf("=== Read Enable Status Example (CMD 43H) ===\n\n");
    
    PlcClient* client = plc_client_create();
    if (!client) return 1;
    
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        printf("Note: This requires an actual M-PLC.\n");
        plc_client_destroy(client);
        return 1;
    }
    
    // Read enable status for Y0-Y7
    uint8_t enabled[8];
    if (plc_client_read_enable_status(client, 0x59, 0, 8, enabled) == 0) {
        printf("Enable Status for Y0-Y7:\n");
        for (int i = 0; i < 8; i++) {
            printf("  Y%d: %s\n", i, enabled[i] ? "ENABLED" : "DISABLED");
        }
    } else {
        printf("Failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    return 0;
}