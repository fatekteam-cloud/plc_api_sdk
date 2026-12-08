#include <stdio.h>
#include <string.h>
#include "plc_client_binary.h"

int main() {
    printf("=== Loopback Test Example (CMD 4EH) ===\n\n");
    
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
    
    // Test data
    uint8_t sendData[] = "Hello Fatek PLC!";
    uint8_t recvData[256];
    size_t recvLen;
    
    printf("Sending: %s\n", sendData);
    
    if (plc_client_loopback_test(client, sendData, sizeof(sendData), recvData, &recvLen) == 0) {
        printf("Received: ");
        for (size_t i = 0; i < recvLen; i++) {
            printf("%c", recvData[i]);
        }
        printf("\n");
        
        if (recvLen == sizeof(sendData) && memcmp(sendData, recvData, recvLen) == 0) {
            printf(" Loopback test PASSED! Communication is working.\n");
        } else {
            printf(" Loopback test FAILED! Data mismatch.\n");
        }
    } else {
        printf("Loopback test failed: %s\n", plc_client_get_last_error_string(client));
    }
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    return 0;
}