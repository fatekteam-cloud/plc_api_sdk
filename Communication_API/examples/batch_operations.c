#include <stdio.h>
#include "plc_client.h"

int main() {
    printf("=== M-PLC Batch Operations Example ===\n");
    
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
    
    // Read 5 registers starting from D100
    uint16_t values[5];
    if (plc_client_read_registers(client, 100, 5, values) == 0) {
        printf("Read D100-D104:\n");
        for (int i = 0; i < 5; i++) {
            printf("  D%d = %d\n", 100 + i, values[i]);
        }
    } else {
        printf("Batch read failed\n");
    }
    
    // Write 3 registers starting from D200
    uint16_t writeValues[3] = {100, 200, 300};
    if (plc_client_write_registers(client, 200, 3, writeValues) == 0) {
        printf("Written D200-D202 successfully!\n");
    } else {
        printf("Batch write failed\n");
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    return 0;
}