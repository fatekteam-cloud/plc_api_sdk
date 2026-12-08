#include <stdio.h>
#include "plc_client_binary.h"

int main() {
    printf("=== Testing System Status (CMD 40H) ===\n");
    
    PlcClient* client = plc_client_create();
    
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 5000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("Connecting to %s:%d...\n", params.ipAddress, params.port);
    
    if (plc_client_connect(client, &params) == 0) {
        printf(" Connected!\n");
        
        PlcSystemStatus status;
        if (plc_client_get_system_status(client, &status) == 0) {
            printf(" System Status:\n");
            printf("   RUN: %s\n", status.isRunning ? "RUNNING" : "STOPPED");
            printf("   Battery: %s\n", status.batteryLow ? "LOW" : "OK");
            printf("   SD Card: %s\n", status.memoryCardPresent ? "Present" : "None");
        } else {
            printf(" Get status failed: %s\n", plc_client_get_last_error_string(client));
        }
        
        plc_client_disconnect(client);
    } else {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_destroy(client);
    return 0;
}