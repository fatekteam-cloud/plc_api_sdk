#include "plc_client_binary.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
    #include <windows.h>
    #define SLEEP_SECONDS(sec) Sleep((sec) * 1000)
    #define SLEEP_MS(ms) Sleep(ms)
#else
    #include <unistd.h>
    #define SLEEP_SECONDS(sec) sleep(sec)
    #define SLEEP_MS(ms) usleep((ms) * 1000)
#endif

// Global counters for statistics
int totalOperations = 0;
int successfulOperations = 0;
int failedOperations = 0;

void on_connection_change(int connected, const char* message, void* userData) {
    printf("\n|===============================================================|\n");
    printf("| [CONNECTION] %s: %s\n", connected ? "CONNECTED" : "DISCONNECTED", message);
    printf("|===============================================================|\n");
}

void on_error(int errorCode, const char* message, void* userData) {
    printf("\n|===============================================================|\n");
    printf("| [ERROR] Code %d: %s\n", errorCode, message);
    printf("|===============================================================|\n");
    failedOperations++;
}

void test_result(const char* testName, int success) {
    if (success) {
        printf("  %s - PASSED\n", testName);
        successfulOperations++;
    } else {
        printf("  %s - FAILED\n", testName);
        failedOperations++;
    }
    totalOperations++;
}

// Helper function to read and display a typed value
void read_and_display(PlcClient* client, const char* address, DataType type, const char* description) {
    printf("\n  Reading %s (%s)... ", address, description);
    
    if (type == DATA_TYPE_BIT) {
        uint8_t value;
        if (plc_client_read_typed(client, address, type, &value) == 0) {
            printf("%s = %d (%s)\n", address, value, value ? "ON" : "OFF");
            successfulOperations++;
        } else {
            printf("Failed: %s\n", plc_client_get_last_error_string(client));
            failedOperations++;
        }
    }
    else if (type == DATA_TYPE_WORD) {
        uint16_t value;
        if (plc_client_read_typed(client, address, type, &value) == 0) {
            printf("%s = %d (0x%04X)\n", address, value, value);
            successfulOperations++;
        } else {
            printf("Failed: %s\n", plc_client_get_last_error_string(client));
            failedOperations++;
        }
    }
    else if (type == DATA_TYPE_DWORD) {
        uint32_t value;
        if (plc_client_read_typed(client, address, type, &value) == 0) {
            printf("%s = %u (0x%08X)\n", address, value, value);
            successfulOperations++;
        } else {
            printf("Failed: %s\n", plc_client_get_last_error_string(client));
            failedOperations++;
        }
    }
    else if (type == DATA_TYPE_FLOAT) {
        float value;
        if (plc_client_read_typed(client, address, type, &value) == 0) {
            printf("%s = %.6f\n", address, value);
            successfulOperations++;
        } else {
            printf("Failed: %s\n", plc_client_get_last_error_string(client));
            failedOperations++;
        }
    }
    totalOperations++;
}

// Helper function to write a value and verify
void write_and_verify(PlcClient* client, const char* address, DataType type, const void* value, const char* valueStr) {
    printf("\n  Writing %s = %s... ", address, valueStr);
    
    int writeResult;
    if (type == DATA_TYPE_BIT) {
        writeResult = plc_client_write_typed(client, address, type, value);
    }
    else if (type == DATA_TYPE_WORD) {
        writeResult = plc_client_write_typed(client, address, type, value);
    }
    else if (type == DATA_TYPE_DWORD) {
        writeResult = plc_client_write_typed(client, address, type, value);
    }
    else if (type == DATA_TYPE_FLOAT) {
        writeResult = plc_client_write_typed(client, address, type, value);
    }
    else {
        printf("Unknown type\n");
        failedOperations++;
        totalOperations++;
        return;
    }
    
    if (writeResult != 0) {
        printf("Write failed: %s\n", plc_client_get_last_error_string(client));
        failedOperations++;
        totalOperations++;
        return;
    }
    
    printf("Written\n");
    successfulOperations++;
    totalOperations++;
    
    SLEEP_MS(100);
    
    // Read back and verify
    if (type == DATA_TYPE_BIT) {
        uint8_t readValue;
        if (plc_client_read_typed(client, address, type, &readValue) == 0) {
            uint8_t expected = *(uint8_t*)value;
            printf("  Verify %s: Read = %d, Expected = %d %s\n", 
                   address, readValue, expected, (readValue == expected) ? "OK" : "FAIL");
            if (readValue == expected) successfulOperations++;
            else failedOperations++;
            totalOperations++;
        }
    }
    else if (type == DATA_TYPE_WORD) {
        uint16_t readValue;
        if (plc_client_read_typed(client, address, type, &readValue) == 0) {
            uint16_t expected = *(uint16_t*)value;
            printf("  Verify %s: Read = %d, Expected = %d %s\n", 
                   address, readValue, expected, (readValue == expected) ? "OK" : "FAIL");
            if (readValue == expected) successfulOperations++;
            else failedOperations++;
            totalOperations++;
        }
    }
    else if (type == DATA_TYPE_DWORD) {
        uint32_t readValue;
        if (plc_client_read_typed(client, address, type, &readValue) == 0) {
            uint32_t expected = *(uint32_t*)value;
            printf("  Verify %s: Read = %u, Expected = %u %s\n", 
                   address, readValue, expected, (readValue == expected) ? "OK" : "FAIL");
            if (readValue == expected) successfulOperations++;
            else failedOperations++;
            totalOperations++;
        }
    }
    else if (type == DATA_TYPE_FLOAT) {
        float readValue;
        if (plc_client_read_typed(client, address, type, &readValue) == 0) {
            float expected = *(float*)value;
            float diff = readValue - expected;
            if (diff < 0) diff = -diff;
            printf("  Verify %s: Read = %.6f, Expected = %.6f %s\n", 
                   address, readValue, expected, (diff < 0.0001f) ? "OK" : "FAIL");
            if (diff < 0.0001f) successfulOperations++;
            else failedOperations++;
            totalOperations++;
        }
    }
}

int main() {
    printf("\n");
    printf("|===============================================================|\n");
    printf("|                     M-PLC SDK - Real PLC Test                 |\n");
    printf("|                Complete Hardware Verification Suite           |\n");
    printf("|===============================================================|\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    // Set callbacks
    plc_client_set_connection_callback(client, on_connection_change, NULL);
    plc_client_set_error_callback(client, on_error, NULL);
    
    // ========== Connection Selection ==========
    printf("\n|---------------------------------------------------------------|\n");
    printf("|                      Connection Setup                         |\n");
    printf("|---------------------------------------------------------------|\n");
    printf("|  1. Ethernet (TCP/IP)                                         |\n");
    printf("|  2. Serial (COM port)                                         |\n");
    printf("|  3. USB (USB-to-Serial)                                       |\n");
    printf("|---------------------------------------------------------------|\n");
    printf("\nChoose connection type (1-3): ");
    
    int choice;
    scanf("%d", &choice);
    getchar();
    
    int result = -1;
    
    if (choice == 1) {
        // Ethernet Connection
        ConnectionParams params;
        
        printf("\nEnter PLC IP address [192.168.2.4]: ");
        char ip[50];
        fgets(ip, sizeof(ip), stdin);
        ip[strcspn(ip, "\n")] = 0;
        if (strlen(ip) == 0) strcpy(ip, "192.168.2.4");
        params.ipAddress = ip;
        
        printf("Enter PLC port [501]: ");
        char portStr[10];
        fgets(portStr, sizeof(portStr), stdin);
        if (strlen(portStr) <= 1) {
            params.port = 501;
        } else {
            params.port = atoi(portStr);
        }
        
        params.timeoutMs = 3000;
        params.retryCount = 3;
        params.stationId = 1;
        
        printf("\nConnecting via Ethernet to %s:%d...\n", params.ipAddress, params.port);
        result = plc_client_connect(client, &params);
    }
    else if (choice == 2 || choice == 3) {
        // Serial or USB Connection
        ExtendedConnectionParams params;
        params.type = (choice == 2) ? CONNECTION_SERIAL : CONNECTION_USB;
        params.timeoutMs = 3000;
        params.retryCount = 3;
        params.stationId = 1;
        
        printf("\nEnter COM port (e.g., COM3): ");
        char portName[16];
        fgets(portName, sizeof(portName), stdin);
        portName[strcspn(portName, "\n")] = 0;
        strcpy(params.connection.serial.portName, portName);
        
        printf("Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ");
        char baudStr[10];
        fgets(baudStr, sizeof(baudStr), stdin);
        if (strlen(baudStr) <= 1) {
            params.connection.serial.baudRate = 9600;
        } else {
            params.connection.serial.baudRate = atoi(baudStr);
        }
        
        params.connection.serial.dataBits = 8;
        params.connection.serial.stopBits = 1;
        params.connection.serial.parity = 'N';
        
        const char* connType = (choice == 2) ? "Serial" : "USB";
        printf("\nConnecting via %s to %s at %d baud...\n", 
               connType, params.connection.serial.portName, params.connection.serial.baudRate);
        result = plc_client_connect_ex(client, &params);
    }
    else {
        printf("Invalid choice!\n");
        plc_client_destroy(client);
        return 1;
    }
    
    if (result != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    
    printf("\nConnected to PLC successfully!\n");
    printf("\nStarting comprehensive hardware verification...\n");
    
    // ========== SECTION 1: 16-bit Register Tests ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 1: 16-bit Register Tests (D, R, F)                   |\n");
    printf("|===============================================================|\n");
    
    // Test D register
    uint16_t dTestValue = 12345;
    write_and_verify(client, "D100", DATA_TYPE_WORD, &dTestValue, "12345");
    read_and_display(client, "D100", DATA_TYPE_WORD, "16-bit unsigned");
    
    // Test R register
    uint16_t rTestValue = 54321;
    write_and_verify(client, "R100", DATA_TYPE_WORD, &rTestValue, "54321");
    read_and_display(client, "R100", DATA_TYPE_WORD, "16-bit unsigned");
    
    // Test F register
    uint16_t fTestValue = 9876;
    write_and_verify(client, "F100", DATA_TYPE_WORD, &fTestValue, "9876");
    read_and_display(client, "F100", DATA_TYPE_WORD, "16-bit unsigned");
    
    // ========== SECTION 2: 16-bit Word Device Tests ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 2: 16-bit Word Device Tests                          |\n");
    printf("|  (WX/WY/WM/WS/WT/WC/RT/RC)                                    |\n");
    printf("|===============================================================|\n");
    
    // Test WS (Word Step)
    uint16_t wsTestValue = 0x1234;
    write_and_verify(client, "WS100", DATA_TYPE_WORD, &wsTestValue, "0x1234");
    read_and_display(client, "WS100", DATA_TYPE_WORD, "Word Step");
    
    // Test WT (Word Timer)
    uint16_t wtTestValue = 0x5678;
    write_and_verify(client, "WT50", DATA_TYPE_WORD, &wtTestValue, "0x5678");
    read_and_display(client, "WT50", DATA_TYPE_WORD, "Word Timer");
    
    // Test WC (Word Counter)
    uint16_t wcTestValue = 0x9ABC;
    write_and_verify(client, "WC200", DATA_TYPE_WORD, &wcTestValue, "0x9ABC");
    read_and_display(client, "WC200", DATA_TYPE_WORD, "Word Counter");
    
    // Test WY (Word Output)
    uint16_t wyTestValue = 0xDEAD;
    write_and_verify(client, "WY100", DATA_TYPE_WORD, &wyTestValue, "0xDEAD");
    read_and_display(client, "WY100", DATA_TYPE_WORD, "Word Output");
    
    // Test WM (Word Internal)
    uint16_t wmTestValue = 0xBEEF;
    write_and_verify(client, "WM100", DATA_TYPE_WORD, &wmTestValue, "0xBEEF");
    read_and_display(client, "WM100", DATA_TYPE_WORD, "Word Internal");
    
    // ADDED: RT and RC tests
    printf("\n--- RT (Retentive Timer) ---");
    uint16_t rtTestValue = 0x1111;
    write_and_verify(client, "RT50", DATA_TYPE_WORD, &rtTestValue, "0x1111");
    read_and_display(client, "RT50", DATA_TYPE_WORD, "Retentive Timer");
    
    printf("\n--- RC (Retentive Counter) ---");
    uint16_t rcTestValue = 0x2222;
    write_and_verify(client, "RC100", DATA_TYPE_WORD, &rcTestValue, "0x2222");
    read_and_display(client, "RC100", DATA_TYPE_WORD, "Retentive Counter");
    
    // ========== SECTION 3: 32-bit Register Tests ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 3: 32-bit Register Tests (DD/DR/DF)                  |\n");
    printf("|===============================================================|\n");
    
    // Test DD (Double Data)
    uint32_t ddTestValue = 0x12345678;
    write_and_verify(client, "DD100", DATA_TYPE_DWORD, &ddTestValue, "0x12345678");
    read_and_display(client, "DD100", DATA_TYPE_DWORD, "32-bit unsigned");
    
    // Test DR (Double Register)
    uint32_t drTestValue = 0xAABBCCDD;
    write_and_verify(client, "DR200", DATA_TYPE_DWORD, &drTestValue, "0xAABBCCDD");
    read_and_display(client, "DR200", DATA_TYPE_DWORD, "32-bit unsigned");
    
    // Test DF (Double File)
    uint32_t dfTestValue = 0x11223344;
    write_and_verify(client, "DF300", DATA_TYPE_DWORD, &dfTestValue, "0x11223344");
    read_and_display(client, "DF300", DATA_TYPE_DWORD, "32-bit unsigned");
    
    // ========== SECTION 4: Extended 32-bit Device Tests ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 4: Extended 32-bit Device Tests                      |\n");
    printf("|  (DWX/DWY/DWM/DWS/DWT/DWC/DRT/DRC)                            |\n");
    printf("|===============================================================|\n");
    
    // Test DWX (Double Word Input)
    uint32_t dwxTestValue = 0xDEADBEEF;
    read_and_display(client, "DWX100", DATA_TYPE_DWORD, "Double Word Input (Read Only)");
    
    // Test DWM (Double Word Internal)
    uint32_t dwmTestValue = 0xCAFEBABE;
    write_and_verify(client, "DWM200", DATA_TYPE_DWORD, &dwmTestValue, "0xCAFEBABE");
    read_and_display(client, "DWM200", DATA_TYPE_DWORD, "Double Word Internal");
    
    // Test DWS (Double Word Step)
    uint32_t dwsTestValue = 0x89ABCDEF;
    write_and_verify(client, "DWS100", DATA_TYPE_DWORD, &dwsTestValue, "0x89ABCDEF");
    read_and_display(client, "DWS100", DATA_TYPE_DWORD, "Double Word Step");
    
    // Test DWT (Double Word Timer)
    uint32_t dwtTestValue = 0x12345678;
    write_and_verify(client, "DWT50", DATA_TYPE_DWORD, &dwtTestValue, "0x12345678");
    read_and_display(client, "DWT50", DATA_TYPE_DWORD, "Double Word Timer");
    
    // Test DWC (Double Word Counter)
    uint32_t dwcTestValue = 0x87654321;
    write_and_verify(client, "DWC200", DATA_TYPE_DWORD, &dwcTestValue, "0x87654321");
    read_and_display(client, "DWC200", DATA_TYPE_DWORD, "Double Word Counter");
    
    // Test DRT (Double Retentive Timer)
    uint32_t drtTestValue = 0x55556666;
    write_and_verify(client, "DRT100", DATA_TYPE_DWORD, &drtTestValue, "0x55556666");
    read_and_display(client, "DRT100", DATA_TYPE_DWORD, "Double Retentive Timer");
    
    // Test DRC (Double Retentive Counter)
    uint32_t drcTestValue = 0x77778888;
    write_and_verify(client, "DRC100", DATA_TYPE_DWORD, &drcTestValue, "0x77778888");
    read_and_display(client, "DRC100", DATA_TYPE_DWORD, "Double Retentive Counter");
    
    // ========== SECTION 5: Float Tests (IEEE 754) ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 5: Float Tests (IEEE 754)                            |\n");
    printf("|===============================================================|\n");
    
    // Test float on DD
    float floatTest1 = 123.456f;
    write_and_verify(client, "DD400", DATA_TYPE_FLOAT, &floatTest1, "123.456");
    read_and_display(client, "DD400", DATA_TYPE_FLOAT, "Float");
    
    // Test float on DR
    float floatTest2 = 3.14159f;
    write_and_verify(client, "DR500", DATA_TYPE_FLOAT, &floatTest2, "3.14159");
    read_and_display(client, "DR500", DATA_TYPE_FLOAT, "Float");
    
    // Test negative float
    float floatTest3 = -987.654f;
    write_and_verify(client, "DD500", DATA_TYPE_FLOAT, &floatTest3, "-987.654");
    read_and_display(client, "DD500", DATA_TYPE_FLOAT, "Negative Float");
    
    // Test small float
    float floatTest4 = 0.000123f;
    write_and_verify(client, "DD600", DATA_TYPE_FLOAT, &floatTest4, "0.000123");
    read_and_display(client, "DD600", DATA_TYPE_FLOAT, "Small Float");
    
    // Test float on DWS
    float floatTest5 = 99.999f;
    write_and_verify(client, "DWS300", DATA_TYPE_FLOAT, &floatTest5, "99.999");
    read_and_display(client, "DWS300", DATA_TYPE_FLOAT, "Float on DWS");
    
    // ========== SECTION 6: String Address Operations ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 6: String Address Operations                         |\n");
    printf("|===============================================================|\n");
    
    // Test plc_client_read_string
    uint32_t strValue;
    printf("\n  Reading D100 using plc_client_read_string... ");
    if (plc_client_read_string(client, "D100", &strValue) == 0) {
        printf("D100 = %u\n", strValue);
        successfulOperations++;
    } else {
        printf("Failed: %s\n", plc_client_get_last_error_string(client));
        failedOperations++;
    }
    totalOperations++;
    
    // Test plc_client_write_string
    printf("  Writing D250 = 9999 using plc_client_write_string... ");
    if (plc_client_write_string(client, "D250", 9999) == 0) {
        printf("Written\n");
        successfulOperations++;
    } else {
        printf("Failed: %s\n", plc_client_get_last_error_string(client));
        failedOperations++;
    }
    totalOperations++;
    
    // ========== SECTION 7: Bulk Operations ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 7: Bulk Operations                                   |\n");
    printf("|===============================================================|\n");
    
    // Test plc_client_read_multiple_string
    const char* addresses[] = {"D100", "D200", "WS100", "DD300"};
    uint32_t bulkValues[4];
    printf("\n  Reading multiple addresses: D100, D200, WS100, DD300...\n");
    if (plc_client_read_multiple_string(client, addresses, 4, bulkValues) == 0) {
        printf("   D100 = %u\n", bulkValues[0]);
        printf("   D200 = %u\n", bulkValues[1]);
        printf("   WS100 = %u\n", bulkValues[2]);
        printf("   DD300 = %u\n", bulkValues[3]);
        successfulOperations += 4;
    } else {
        printf("   Bulk read failed: %s\n", plc_client_get_last_error_string(client));
        failedOperations += 4;
    }
    totalOperations += 4;
    
    // Test plc_client_write_multiple_string
    const char* writeAddresses[] = {"D260", "D261", "D262"};
    uint32_t writeValues[] = {111, 222, 333};
    printf("\n  Writing multiple addresses: D260=111, D261=222, D262=333...\n");
    if (plc_client_write_multiple_string(client, writeAddresses, writeValues, 3) == 0) {
        printf("  Bulk write successful\n");
        successfulOperations += 3;
    } else {
        printf("  Bulk write failed: %s\n", plc_client_get_last_error_string(client));
        failedOperations += 3;
    }
    totalOperations += 3;
    
    // ========== SECTION 8: Discrete Operations ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 8: Discrete Operations                               |\n");
    printf("|===============================================================|\n");
    
    // Read discrete
    uint8_t bitValue;
    printf("\n  Reading Y10... ");
    if (plc_client_read_discrete_single(client, 0x59, 10, &bitValue) == 0) {
        printf("Y10 = %d (%s)\n", bitValue, bitValue ? "ON" : "OFF");
        successfulOperations++;
    } else {
        printf("Failed: %s\n", plc_client_get_last_error_string(client));
        failedOperations++;
    }
    totalOperations++;
    
    // Write discrete
    printf("  Writing Y10 = ON... ");
    if (plc_client_write_discrete_single(client, 0x59, 10, 1) == 0) {
        printf("Written\n");
        successfulOperations++;
    } else {
        printf("Failed: %s\n", plc_client_get_last_error_string(client));
        failedOperations++;
    }
    totalOperations++;
    
    // Batch read discrete
    uint8_t batchValues[8];
    printf("  Reading Y0-Y7 batch... ");
    if (plc_client_read_discrete_batch(client, 0x59, 0, 8, batchValues) == 0) {
        printf("Y0-Y7: ");
        for (int i = 0; i < 8; i++) printf("%d", batchValues[i]);
        printf("\n");
        successfulOperations++;
    } else {
        printf("Failed: %s\n", plc_client_get_last_error_string(client));
        failedOperations++;
    }
    totalOperations++;
    
    // ========== SECTION 9: System Status ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 9: System Status                                     |\n");
    printf("|===============================================================|\n");
    
    PlcSystemStatus status;
    if (plc_client_get_system_status(client, &status) == 0) {
        printf("\n");
        printf("  |-------------------------------------------------------|\n");
        printf("  |                    PLC SYSTEM STATUS                  |\n");
        printf("  |-------------------------------------------------------|\n");
        printf("  |  RUN:           %-10s                            |\n", status.isRunning ? "RUNNING" : "STOPPED");
        printf("  |  Battery Low:   %-10s                            |\n", status.batteryLow ? "WARNING" : "OK");
        printf("  |  Checksum Err:  %-10s                            |\n", status.checksumError ? "ERROR" : "OK");
        printf("  |  SD Card:       %-10s                            |\n", status.memoryCardPresent ? "Present" : "None");
        printf("  |  WDT Timeout:   %-10s                            |\n", status.watchdogTimeout ? "TIMEOUT" : "OK");
        printf("  |  ID Set:        %-10s                            |\n", status.idSet ? "Set" : "Not Set");
        printf("  |  Emergency Stop:%-10s                            |\n", status.emergencyStop ? "ACTIVE" : "Normal");
        printf("  |-------------------------------------------------------|\n");
        successfulOperations++;
    } else {
        printf("Failed to get system status: %s\n", plc_client_get_last_error_string(client));
        failedOperations++;
    }
    totalOperations++;
    
    // ========== SECTION 10: Enable Status ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 10: Enable Status                                    |\n");
    printf("|===============================================================|\n");
    
    uint8_t enabled[8];
    if (plc_client_read_enable_status(client, 0x59, 0, 8, enabled) == 0) {
        printf("\n  Enable Status for Y0-Y7:\n");
        for (int i = 0; i < 8; i++) {
            printf("    Y%d: %s\n", i, enabled[i] ? "ENABLED" : "DISABLED");
        }
        successfulOperations++;
    } else {
        printf("Failed to read enable status: %s\n", plc_client_get_last_error_string(client));
        failedOperations++;
    }
    totalOperations++;
    
    // ========== SECTION 11: Loopback Test ==========
    printf("\n|===============================================================|\n");
    printf("|  SECTION 11: Loopback Test                                    |\n");
    printf("|===============================================================|\n");
    
    const char* testMessage = "Hello M-PLC SDK! Testing all device types...";
    uint8_t response[256];
    size_t responseLen;
    
    printf("\n  Sending: %s\n", testMessage);
    if (plc_client_loopback_test(client, (const uint8_t*)testMessage, strlen(testMessage), response, &responseLen) == 0) {
        printf("  Received: %.*s\n", (int)responseLen, response);
        if (responseLen == strlen(testMessage) && memcmp(testMessage, response, responseLen) == 0) {
            printf("  Loopback PASSED!\n");
            successfulOperations++;
        } else {
            printf("Loopback FAILED (Data mismatch)\n");
            failedOperations++;
        }
    } else {
        printf("Loopback FAILED: %s\n", plc_client_get_last_error_string(client));
        failedOperations++;
    }
    totalOperations++;
    
    // ========== FINAL SUMMARY ==========
    printf("\n|===============================================================|\n");
    printf("|                         TEST SUMMARY                           |\n");
    printf("|===============================================================|\n");
    printf("|  Total Operations: %-48d |\n", totalOperations);
    printf("|  Successful:       %-48d |\n", successfulOperations);
    printf("|  Failed:           %-48d |\n", failedOperations);
    printf("|  Success Rate:     %-48.1f%% |\n", (float)successfulOperations / totalOperations * 100);
    printf("|===============================================================|\n");
    printf("|  Supported Device Types:                                       |\n");
    printf("|    • Bit devices: X, Y, M, S, T, C                             |\n");
    printf("|    • 16-bit: D, R, F, WX, WY, WM, WS, WT, WC, RT, RC           |\n");
    printf("|    • 32-bit: DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC|\n");
    printf("|    • Float: IEEE 754 on all 32-bit devices                     |\n");
    printf("|===============================================================|\n");
    
    if (failedOperations == 0) {
        printf("\n ALL TESTS PASSED! SDK is fully functional with hardware!\n");
    } else {
        printf("\n SOME TESTS FAILED. Please check the output above for details.\n");
    }
    
    // Disconnect and cleanup
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    printf("\nTest completed. Press Enter to exit...");
    getchar();
    
    return 0;
}