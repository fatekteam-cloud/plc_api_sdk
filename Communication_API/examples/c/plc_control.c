#include <stdio.h>
#include <windows.h>
#include "plc_client_binary.h"

int main() {
    printf("=== M-PLC Control Commands Example ===\n\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";  // Change to your PLC IP
    params.port = 501;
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
    
    // Example 1: Get PLC System Status
    printf("Example 1: PLC System Status\n");
    printf("----------------------------\n");
    
    PlcSystemStatus status;
    if (plc_client_get_system_status(client, &status) == 0) {
        printf("  RUN:           %s\n", status.isRunning ? "RUNNING" : "STOPPED");
        printf("  Battery Low:   %s\n", status.batteryLow ? "WARNING!" : "OK");
        printf("  Checksum Err:  %s\n", status.checksumError ? "ERROR!" : "OK");
        printf("  SD Card:       %s\n", status.memoryCardPresent ? "Present" : "Not Present");
        printf("  WDT Timeout:   %s\n", status.watchdogTimeout ? "TIMEOUT!" : "OK");
        printf("  ID Set:        %s\n", status.idSet ? "Set" : "Not Set");
        printf("  Emergency Stop:%s\n", status.emergencyStop ? "ACTIVE!" : "Normal");
    } else {
        printf("Failed to get status: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Example 2: Control Single Discrete Point
    printf("\nExample 2: Single Discrete Control\n");
    printf("----------------------------------\n");
    
    // Set Y10 to ON
    if (plc_client_control_discrete(client, 0x59, 10, DISCRETE_SET) == 0) {
        printf("  Y10 SET (turned ON)\n");
    } else {
        printf("  Failed to SET Y10: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Wait a moment
    printf("  Waiting 1 second...\n");
    #ifdef _WIN32
        Sleep(1000);
    #else
        sleep(1);
    #endif
    
    // Reset Y10 to OFF
    if (plc_client_control_discrete(client, 0x59, 10, DISCRETE_RESET) == 0) {
        printf("  Y10 RESET (turned OFF)\n");
    } else {
        printf("  Failed to RESET Y10: %s\n", plc_client_get_last_error_string(client));
    }
    
    // Example 3: Control PLC RUN/STOP (Use with caution!)
    printf("\nExample 3: PLC RUN/STOP Control\n");
    printf("--------------------------------\n");
    printf("  WARNING: This will affect the PLC execution!\n");
    printf("  Uncomment to test (use with caution):\n");
    printf("  // plc_client_set_run_stop(client, 0);  // STOP\n");
    printf("  // plc_client_set_run_stop(client, 1);  // RUN\n");
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\nDone!\n");
    return 0;
}