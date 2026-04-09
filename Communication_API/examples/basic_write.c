#include <stdio.h>
#include "plc_client.h"

int main() {
    printf("=== M-PLC Basic Write Example ===\n");
    
    PlcClient* client = plc_client_create();
    if (!client) return 1;
    
    ConnectionParams params;
    params.ipAddress = "192.168.1.100";
    params.port = 500;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed\n");
        plc_client_destroy(client);
        return 1;
    }
    
    // Write value 12345 to D200
    if (plc_client_write_register(client, 200, 12345) == 0) {
        printf("D200 = 12345 written successfully!\n");
    } else {
        printf("Write failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    return 0;
}