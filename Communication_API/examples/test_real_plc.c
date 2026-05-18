#include "plc_client.h"
#include <stdio.h>

#ifdef _WIN32
    #include <windows.h>
    #define SLEEP_SECONDS(sec) Sleep((sec) * 1000)
#else
    #include <unistd.h>
    #define SLEEP_SECONDS(sec) sleep(sec)
#endif

void on_connection_change(int connected, const char* message, void* userData) {
    printf("[CONNECTION] %s: %s\n", connected ? "CONNECTED" : "DISCONNECTED", message);
}

void on_error(int errorCode, const char* message, void* userData) {
    printf("[ERROR] Code %d: %s\n", errorCode, message);
}

int main() {
    PlcClient* client = plc_client_create();
    
    plc_client_set_connection_callback(client, on_connection_change, NULL);
    plc_client_set_error_callback(client, on_error, NULL);
    
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("Connecting to PLC...\n");
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed!\n");
        plc_client_destroy(client);
        return 1;
    }
    
    // Test 1: String address read
    uint32_t value;
    if (plc_client_read_string(client, "D100", &value) == 0) {
        printf("D100 = %u\n", value);
    }
    
    // Test 2: String address write
    printf("Writing D200 = 12345\n");
    plc_client_write_string(client, "D200", 12345);
    
    // Test 3: Typed read (Float)
    float temperature;
    if (plc_client_read_typed(client, "D300", DATA_TYPE_FLOAT, &temperature) == 0) {
        printf("Temperature = %.2f\n", temperature);
    }
    
    // Test 4: Typed read (32-bit unsigned)
    uint32_t dwordValue;
    if (plc_client_read_typed(client, "DD100", DATA_TYPE_DWORD, &dwordValue) == 0) {
        printf("DD100 = %u\n", dwordValue);
    }
    
    // Test 5: Bulk operations
    const char* addresses[] = {"D100", "D101", "D102"};
    uint32_t values[3];
    if (plc_client_read_multiple_string(client, addresses, 3, values) == 0) {
        printf("Bulk read: %u, %u, %u\n", values[0], values[1], values[2]);
    }
    
    printf("Monitoring for 10 seconds...\n");
    SLEEP_SECONDS(10);
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("Done!\n");
    return 0;
}