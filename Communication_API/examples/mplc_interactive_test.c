#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "plc_client.h"

// Global client handle
PlcClient* g_client = NULL;
int g_connected = 0;
int g_connection_type = 0; // 0=Ethernet, 1=Serial

// ==================== Utility Functions ====================

void clear_screen() {
    system("cls");
}

void print_header(const char* title) {
    printf("\n");
    printf("|==============================================================|\n");
    printf("|  %-60s  |\n", title);
    printf("|==============================================================|\n");
}

void print_status() {
    if (g_connected && plc_client_is_connected(g_client)) {
        if (g_connection_type == 0) {
            printf("\nSTATUS: Connected to PLC via Ethernet\n");
        } else {
            printf("\nSTATUS: Connected to PLC via Serial\n");
        }
    } else {
        printf("\nSTATUS: Not connected\n");
    }
}

void wait_for_enter() {
    printf("\nPress Enter to continue...");
    getchar();
    getchar(); // Clear buffer
}

// ==================== Connection Management ====================

int connect_to_plc_ethernet() {
    printf("\n--- Ethernet Connection ---\n");
    
    char ip[50];
    int port;
    
    printf("Enter PLC IP address [192.168.2.4]: ");
    fgets(ip, sizeof(ip), stdin);
    ip[strcspn(ip, "\n")] = 0;
    if (strlen(ip) == 0) strcpy(ip, "192.168.2.4");
    
    printf("Enter PLC port [501]: ");
    char portStr[10];
    fgets(portStr, sizeof(portStr), stdin);
    if (strlen(portStr) <= 1) {
        port = 501;
    } else {
        port = atoi(portStr);
    }
    
    ConnectionParams params;
    params.ipAddress = ip;
    params.port = port;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("\nConnecting to %s:%d...\n", ip, port);
    
    if (plc_client_connect(g_client, &params) == 0) {
        g_connected = 1;
        g_connection_type = 0;
        printf("Connected successfully via Ethernet!\n");
        return 1;
    } else {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(g_client));
        return 0;
    }
}

int connect_to_plc_serial() {
    printf("\n--- Serial Connection ---\n");
    
    char portName[16];
    int baudRate;
    char baudStr[10];
    char dataBitsStr[10];
    char stopBitsStr[10];
    char parityStr[10];
    int dataBits, stopBits;
    char parity;
    
    printf("Enter COM port [COM1]: ");
    fgets(portName, sizeof(portName), stdin);
    portName[strcspn(portName, "\n")] = 0;
    if (strlen(portName) == 0) strcpy(portName, "COM1");
    
    printf("Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ");
    fgets(baudStr, sizeof(baudStr), stdin);
    if (strlen(baudStr) <= 1) {
        baudRate = 9600;
    } else {
        baudRate = atoi(baudStr);
    }
    
    printf("Enter data bits (7 or 8) [8]: ");
    fgets(dataBitsStr, sizeof(dataBitsStr), stdin);
    if (strlen(dataBitsStr) <= 1) {
        dataBits = 8;
    } else {
        dataBits = atoi(dataBitsStr);
    }
    
    printf("Enter stop bits (1 or 2) [1]: ");
    fgets(stopBitsStr, sizeof(stopBitsStr), stdin);
    if (strlen(stopBitsStr) <= 1) {
        stopBits = 1;
    } else {
        stopBits = atoi(stopBitsStr);
    }
    
    printf("Enter parity (N=None, E=Even, O=Odd) [N]: ");
    fgets(parityStr, sizeof(parityStr), stdin);
    parityStr[strcspn(parityStr, "\n")] = 0;
    if (strlen(parityStr) <= 1) {
        parity = 'N';
    } else {
        parity = toupper(parityStr[0]);
    }
    
    ExtendedConnectionParams params;
    params.type = CONNECTION_SERIAL;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    strcpy(params.connection.serial.portName, portName);
    params.connection.serial.baudRate = baudRate;
    params.connection.serial.dataBits = dataBits;
    params.connection.serial.stopBits = stopBits;
    params.connection.serial.parity = parity;
    
    printf("\nConnecting to %s at %d baud (%d data bits, %d stop bits, %c parity)...\n", 
           portName, baudRate, dataBits, stopBits, parity);
    
    if (plc_client_connect_ex(g_client, &params) == 0) {
        g_connected = 1;
        g_connection_type = 1;
        printf("Connected successfully via Serial!\n");
        return 1;
    } else {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(g_client));
        return 0;
    }
}

int connect_to_plc() {
    if (g_connected) {
        printf("Already connected!\n");
        return 1;
    }
    
    g_client = plc_client_create();
    if (!g_client) {
        printf("Failed to create client\n");
        return 0;
    }
    
    printf("\nConnection Type:\n");
    printf("  1. Ethernet (TCP/IP)\n");
    printf("  2. Serial (COM port)\n");
    printf("Choose (1-2): ");
    
    int choice;
    scanf("%d", &choice);
    getchar();
    
    int result = 0;
    if (choice == 1) {
        result = connect_to_plc_ethernet();
    } else if (choice == 2) {
        result = connect_to_plc_serial();
    } else {
        printf("Invalid choice!\n");
        plc_client_destroy(g_client);
        g_client = NULL;
        return 0;
    }
    
    if (!result) {
        plc_client_destroy(g_client);
        g_client = NULL;
    }
    
    return result;
}

void disconnect_from_plc() {
    if (g_connected && g_client) {
        plc_client_disconnect(g_client);
        plc_client_destroy(g_client);
        g_client = NULL;
        g_connected = 0;
        printf("Disconnected\n");
    } else {
        printf("Not connected\n");
    }
}

// ==================== 16-bit Register Operations ====================

void test_read_register_16() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("READ 16-BIT REGISTER (D)");
    
    uint16_t address;
    printf("\nEnter D address (0-9999): ");
    scanf("%hu", &address);
    getchar();
    
    uint16_t value;
    if (plc_client_read_register(g_client, address, &value) == 0) {
        printf("\nD%d = %d (0x%04X)\n", address, value, value);
    } else {
        printf("Read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_write_register_16() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("WRITE 16-BIT REGISTER (D)");
    
    uint16_t address, value;
    printf("\nEnter D address (0-9999): ");
    scanf("%hu", &address);
    printf("Enter value (0-65535): ");
    scanf("%hu", &value);
    getchar();
    
    if (plc_client_write_register(g_client, address, value) == 0) {
        printf("\nD%d = %hu written\n", address, value);
        
        // Verify
        uint16_t readBack;
        Sleep(100);
        if (plc_client_read_register(g_client, address, &readBack) == 0) {
            if (readBack == value) {
                printf("Verification: Read back %hu - MATCH!\n", readBack);
            } else {
                printf("Verification: Wrote %hu, Read %hu - MISMATCH!\n", value, readBack);
            }
        }
    } else {
        printf(" Write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_batch_read_16() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("BATCH READ 16-BIT REGISTERS");
    
    uint16_t start, count;
    printf("\nEnter start address: ");
    scanf("%hu", &start);
    printf("Enter number of registers (1-64): ");
    scanf("%hu", &count);
    getchar();
    
    if (count > 64) count = 64;
    
    uint16_t* values = (uint16_t*)malloc(count * sizeof(uint16_t));
    if (plc_client_read_registers(g_client, start, count, values) == 0) {
        printf("\n Read %d registers from D%d:\n", count, start);
        printf("  ");
        for (int i = 0; i < count; i++) {
            printf("D%d=%d ", start + i, values[i]);
            if ((i + 1) % 5 == 0) printf("\n  ");
        }
        printf("\n");
    } else {
        printf("Batch read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(values);
    wait_for_enter();
}

void test_batch_write_16() {
    if (!g_connected) {
        printf(" Not connected to PLC\n");
        return;
    }
    
    print_header("BATCH WRITE 16-BIT REGISTERS");
    
    uint16_t start, count;
    printf("\nEnter start address: ");
    scanf("%hu", &start);
    printf("Enter number of registers (1-64): ");
    scanf("%hu", &count);
    getchar();
    
    if (count > 64) count = 64;
    
    uint16_t* values = (uint16_t*)malloc(count * sizeof(uint16_t));
    printf("\nEnter %d values:\n", count);
    for (int i = 0; i < count; i++) {
        printf("  D%d: ", start + i);
        scanf("%hu", &values[i]);
    }
    getchar();
    
    if (plc_client_write_registers(g_client, start, count, values) == 0) {
        printf("\nBatch write successful\n");
        
        Sleep(100);
        uint16_t* readBack = (uint16_t*)malloc(count * sizeof(uint16_t));
        if (plc_client_read_registers(g_client, start, count, readBack) == 0) {
            int allMatch = 1;
            for (int i = 0; i < count; i++) {
                if (readBack[i] != values[i]) allMatch = 0;
            }
            if (allMatch) {
                printf("Verification PASSED! All values match.\n");
            } else {
                printf("Verification FAILED! Values don't match.\n");
            }
            free(readBack);
        }
    } else {
        printf("Batch write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(values);
    wait_for_enter();
}

// ==================== 32-bit Register Operations ====================

void test_read_register_32() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("READ 32-BIT REGISTER (DD)");
    
    uint16_t address;
    printf("\nEnter DD address (0-9999): ");
    scanf("%hu", &address);
    getchar();
    
    uint32_t value;
    char addrStr[20];
    sprintf(addrStr, "DD%d", address);
    
    if (plc_client_read_typed(g_client, addrStr, DATA_TYPE_DWORD, &value) == 0) {
        printf("\n%s = %u (0x%08X)\n", addrStr, value, value);
    } else {
        printf("Read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_write_register_32() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("WRITE 32-BIT REGISTER (DD)");
    
    uint16_t address;
    uint32_t value;
    printf("\nEnter DD address (0-9999): ");
    scanf("%hu", &address);
    printf("Enter value (0-4294967295): ");
    scanf("%u", &value);
    getchar();
    
    char addrStr[20];
    sprintf(addrStr, "DD%d", address);
    
    if (plc_client_write_typed(g_client, addrStr, DATA_TYPE_DWORD, &value) == 0) {
        printf("\n%s = %u written\n", addrStr, value);
        
        uint32_t readBack;
        Sleep(100);
        if (plc_client_read_typed(g_client, addrStr, DATA_TYPE_DWORD, &readBack) == 0) {
            if (readBack == value) {
                printf(" Verification: Read back %u - MATCH!\n", readBack);
            } else {
                printf("Verification: Wrote %u, Read %u - MISMATCH!\n", value, readBack);
            }
        }
    } else {
        printf("Write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

// ==================== Float Operations ====================

void test_read_float() {
    if (!g_connected) {
        printf(" Not connected to PLC\n");
        return;
    }
    
    print_header("READ FLOAT (DD address as IEEE 754)");
    
    uint16_t address;
    printf("\nEnter DD address (0-9999): ");
    scanf("%hu", &address);
    getchar();
    
    float value;
    char addrStr[20];
    sprintf(addrStr, "DD%d", address);
    
    if (plc_client_read_typed(g_client, addrStr, DATA_TYPE_FLOAT, &value) == 0) {
        printf("\n %s = %.6f\n", addrStr, value);
    } else {
        printf("Read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_write_float() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("WRITE FLOAT (DD address as IEEE 754)");
    
    uint16_t address;
    float value;
    printf("\nEnter DD address (0-9999): ");
    scanf("%hu", &address);
    printf("Enter float value: ");
    scanf("%f", &value);
    getchar();
    
    char addrStr[20];
    sprintf(addrStr, "DD%d", address);
    
    if (plc_client_write_typed(g_client, addrStr, DATA_TYPE_FLOAT, &value) == 0) {
        printf("\n%s = %.6f written\n", addrStr, value);
        
        float readBack;
        Sleep(100);
        if (plc_client_read_typed(g_client, addrStr, DATA_TYPE_FLOAT, &readBack) == 0) {
            if (readBack == value) {
                printf("Verification: Read back %.6f - MATCH!\n", readBack);
            } else {
                printf("Verification: Wrote %.6f, Read %.6f - MISMATCH!\n", value, readBack);
            }
        }
    } else {
        printf("Write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

// ==================== Discrete Operations ====================

void test_read_discrete() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("READ DISCRETE (Single Point)");
    
    printf("\nDevice Types:\n");
    printf("  1. X (Input)      - 0x58\n");
    printf("  2. Y (Output)     - 0x59\n");
    printf("  3. M (Internal)   - 0x4D\n");
    printf("  4. S (Step)       - 0x53\n");
    printf("  5. T (Timer)      - 0x54\n");
    printf("  6. C (Counter)    - 0x43\n");
    
    int deviceChoice;
    uint8_t deviceType;
    uint16_t address;
    
    printf("\nSelect device type (1-6): ");
    scanf("%d", &deviceChoice);
    printf("Enter address: ");
    scanf("%hu", &address);
    getchar();
    
    switch(deviceChoice) {
        case 1: deviceType = 0x58; break;
        case 2: deviceType = 0x59; break;
        case 3: deviceType = 0x4D; break;
        case 4: deviceType = 0x53; break;
        case 5: deviceType = 0x54; break;
        case 6: deviceType = 0x43; break;
        default: printf("Invalid choice\n"); return;
    }
    
    uint8_t value;
    if (plc_client_read_discrete_single(g_client, deviceType, address, &value) == 0) {
        printf("\nValue = %d (%s)\n", value, value ? "ON" : "OFF");
    } else {
        printf("Read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_write_discrete() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("WRITE DISCRETE (Single Point)");
    
    printf("\nDevice Types:\n");
    printf("  1. Y (Output)     - 0x59\n");
    printf("  2. M (Internal)   - 0x4D\n");
    
    int deviceChoice;
    uint8_t deviceType;
    uint16_t address;
    int value;
    
    printf("\nSelect device type (1-2): ");
    scanf("%d", &deviceChoice);
    printf("Enter address: ");
    scanf("%hu", &address);
    printf("Enter value (0=OFF, 1=ON): ");
    scanf("%d", &value);
    getchar();
    
    switch(deviceChoice) {
        case 1: deviceType = 0x59; break;
        case 2: deviceType = 0x4D; break;
        default: printf("Invalid choice\n"); return;
    }
    
    if (plc_client_write_discrete_single(g_client, deviceType, address, value) == 0) {
        printf("\nWritten successfully\n");
        
        Sleep(100);
        uint8_t readBack;
        if (plc_client_read_discrete_single(g_client, deviceType, address, &readBack) == 0) {
            if (readBack == value) {
                printf("Verification PASSED! Read back %d\n", readBack);
            } else {
                printf("Verification FAILED! Wrote %d, Read %d\n", value, readBack);
            }
        }
    } else {
        printf("Write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_batch_discrete() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("BATCH DISCRETE OPERATIONS (Y0-Y7)");
    
    printf("\n1. Read Y0-Y7\n");
    printf("2. Write pattern to Y0-Y7\n");
    printf("Choose (1-2): ");
    
    int choice;
    scanf("%d", &choice);
    getchar();
    
    uint8_t values[8];
    
    if (choice == 1) {
        if (plc_client_read_discrete_batch(g_client, 0x59, 0, 8, values) == 0) {
            printf("\nY0-Y7: ");
            for (int i = 0; i < 8; i++) {
                printf("%d", values[i]);
            }
            printf("\n");
        } else {
            printf("Read failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    } else if (choice == 2) {
        printf("\nEnter 8-bit pattern (e.g., 10101010): ");
        char pattern[9];
        fgets(pattern, sizeof(pattern), stdin);
        pattern[strcspn(pattern, "\n")] = 0;
        
        for (int i = 0; i < 8 && i < (int)strlen(pattern); i++) {
            values[i] = (pattern[i] == '1') ? 1 : 0;
        }
        
        if (plc_client_write_discrete_batch(g_client, 0x59, 0, 8, values) == 0) {
            printf("\nPattern written to Y0-Y7\n");
            
            Sleep(100);
            uint8_t readBack[8];
            if (plc_client_read_discrete_batch(g_client, 0x59, 0, 8, readBack) == 0) {
                printf("Read back: ");
                int allMatch = 1;
                for (int i = 0; i < 8; i++) {
                    printf("%d", readBack[i]);
                    if (readBack[i] != values[i]) allMatch = 0;
                }
                printf("\n");
                if (allMatch) {
                    printf("Verification PASSED!\n");
                } else {
                    printf("Verification FAILED!\n");
                }
            }
        } else {
            printf(" Write failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    }
    
    wait_for_enter();
}

// ==================== Enable/Disable Status ====================

void test_enable_status() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("ENABLE/DISABLE STATUS (Y0-Y7)");
    
    uint8_t enabled[8];
    if (plc_client_read_enable_status(g_client, 0x59, 0, 8, enabled) == 0) {
        printf("\nCurrent Enable Status:\n");
        for (int i = 0; i < 8; i++) {
            printf("  Y%d: %s\n", i, enabled[i] ? "ENABLED" : "DISABLED");
        }
    } else {
        printf("Read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    printf("\nOptions:\n");
    printf("  1. ENABLE Y0\n");
    printf("  2. DISABLE Y0\n");
    printf("  3. SET Y0 ON (Write 1)\n");
    printf("  4. SET Y0 OFF (Write 0)\n");
    printf("  5. ENABLE ALL Y0-Y7\n");
    printf("  6. DISABLE ALL Y0-Y7\n");
    printf("  0. Back\n");
    printf("\nChoose: ");
    
    int choice;
    scanf("%d", &choice);
    getchar();
    
    switch(choice) {
        case 1:
            if (plc_client_control_discrete(g_client, 0x59, 0, DISCRETE_ENABLE) == 0) {
                printf("\nY0 ENABLED\n");
            } else {
                printf("Failed: %s\n", plc_client_get_last_error_string(g_client));
            }
            break;
        case 2:
            if (plc_client_control_discrete(g_client, 0x59, 0, DISCRETE_DISABLE) == 0) {
                printf("\nY0 DISABLED\n");
            } else {
                printf("Failed: %s\n", plc_client_get_last_error_string(g_client));
            }
            break;
        case 3:
            if (plc_client_write_discrete_single(g_client, 0x59, 0, 1) == 0) {
                printf("\nY0 = ON\n");
            } else {
                printf("Failed: %s\n", plc_client_get_last_error_string(g_client));
            }
            break;
        case 4:
            if (plc_client_write_discrete_single(g_client, 0x59, 0, 0) == 0) {
                printf("\n Y0 = OFF\n");
            } else {
                printf("Failed: %s\n", plc_client_get_last_error_string(g_client));
            }
            break;
        case 5:
            for (int i = 0; i < 8; i++) {
                plc_client_control_discrete(g_client, 0x59, i, DISCRETE_ENABLE);
                Sleep(50);
            }
            printf("\nAll Y0-Y7 ENABLED\n");
            break;
        case 6:
            for (int i = 0; i < 8; i++) {
                plc_client_control_discrete(g_client, 0x59, i, DISCRETE_DISABLE);
                Sleep(50);
            }
            printf("\nAll Y0-Y7 DISABLED\n");
            break;
        default:
            return;
    }
    
    wait_for_enter();
}

// ==================== PLC Control ====================

void test_system_status() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("PLC SYSTEM STATUS");
    
    PlcSystemStatus status;
    if (plc_client_get_system_status(g_client, &status) == 0) {
        printf("\n");
        printf("  |-----------------------------------------|\n");
        printf("  |  PLC Status                             |\n");
        printf("  |-----------------------------------------|\n");
        printf("  |  RUN:           %-10s                |\n", status.isRunning ? "RUNNING" : "STOPPED");
        printf("  |  Battery Low:   %-10s                |\n", status.batteryLow ? "WARNING" : "OK");
        printf("  |  Checksum Err:  %-10s                |\n", status.checksumError ? "ERROR" : "OK");
        printf("  |  SD Card:       %-10s                |\n", status.memoryCardPresent ? "Present" : "None");
        printf("  |  WDT Timeout:   %-10s                |\n", status.watchdogTimeout ? "TIMEOUT" : "OK");
        printf("  |  ID Set:        %-10s                |\n", status.idSet ? "Set" : "Not Set");
        printf("  |  Emergency Stop:%-10s                |\n", status.emergencyStop ? "ACTIVE" : "Normal");
        printf("  |-----------------------------------------|\n");
    } else {
        printf("Failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_run_stop() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("RUN/STOP CONTROL (USE WITH CAUTION!)");
    
    printf("\nWARNING: This will affect PLC execution!\n");
    printf("   Press 1 to STOP PLC, 2 to RUN PLC, 0 to cancel: ");
    
    int choice;
    scanf("%d", &choice);
    getchar();
    
    if (choice == 1) {
        if (plc_client_set_run_stop(g_client, 0) == 0) {
            printf("\nPLC STOPPED\n");
        } else {
            printf(" Failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    } else if (choice == 2) {
        if (plc_client_set_run_stop(g_client, 1) == 0) {
            printf("\n PLC RUNNING\n");
        } else {
            printf("Failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    }
    
    wait_for_enter();
}

void test_single_discrete_control() {
    if (!g_connected) {
        printf(" Not connected to PLC\n");
        return;
    }
    
    print_header("SINGLE DISCRETE CONTROL (CMD 42H)");
    
    printf("\nActions:\n");
    printf("  1. DISABLE - Force OFF\n");
    printf("  2. ENABLE  - Force ON\n");
    printf("  3. SET     - Set (toggle)\n");
    printf("  4. RESET   - Reset\n");
    printf("\nChoose action (1-4): ");
    
    int actionChoice;
    uint8_t action;
    scanf("%d", &actionChoice);
    
    switch(actionChoice) {
        case 1: action = DISCRETE_DISABLE; break;
        case 2: action = DISCRETE_ENABLE; break;
        case 3: action = DISCRETE_SET; break;
        case 4: action = DISCRETE_RESET; break;
        default: printf("Invalid\n"); return;
    }
    
    uint16_t address;
    printf("Enter Y address (0-255): ");
    scanf("%hu", &address);
    getchar();
    
    if (plc_client_control_discrete(g_client, 0x59, address, action) == 0) {
        printf("\nCommand sent to Y%d\n", address);
    } else {
        printf(" Failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

// ==================== Random Mixed Access ====================

void test_random_read() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("RANDOM MIXED READ (CMD 48H)");
    
    int count;
    printf("\nNumber of items to read (1-10): ");
    scanf("%d", &count);
    getchar();
    
    if (count > 10) count = 10;
    
    RandomReadItem* items = (RandomReadItem*)malloc(count * sizeof(RandomReadItem));
    RandomReadResult* results = (RandomReadResult*)malloc(count * sizeof(RandomReadResult));
    
    for (int i = 0; i < count; i++) {
        printf("\nItem %d:\n", i + 1);
        printf("  Type (1=16-bit/D, 2=Bit/M, 3=Bit/Y, 4=32-bit/DD): ");
        int type;
        scanf("%d", &type);
        printf("  Address: ");
        scanf("%hu", &items[i].address);
        
        if (type == 1) {
            items[i].deviceType = 0x44;
            items[i].isBit = 0;
        } else if (type == 2) {
            items[i].deviceType = 0x4D;
            items[i].isBit = 1;
        } else if (type == 3) {
            items[i].deviceType = 0x59;
            items[i].isBit = 1;
        } else {
            items[i].deviceType = 0x4444;
            items[i].isBit = 0;
        }
        getchar();
    }
    
    printf("\nReading...\n");
    if (plc_client_random_read(g_client, items, count, results) == 0) {
        printf("\nResults:\n");
        for (int i = 0; i < count; i++) {
            if (items[i].isBit) {
                const char* deviceName = (items[i].deviceType == 0x4D) ? "M" : "Y";
                printf("  Item %d: %s%d = %u (%s)\n", i + 1, deviceName, 
                       items[i].address, results[i].value, 
                       results[i].value ? "ON" : "OFF");
            } else if (items[i].deviceType == 0x4444) {
                printf("  Item %d: DD%d = %u (0x%08X)\n", i + 1, 
                       items[i].address, results[i].value, results[i].value);
            } else {
                printf("  Item %d: D%d = %u (0x%04X)\n", i + 1, 
                       items[i].address, results[i].value, results[i].value);
            }
        }
    } else {
        printf("Random read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(items);
    free(results);
    wait_for_enter();
}

void test_random_write() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("RANDOM MIXED WRITE (CMD 49H)");
    
    int count;
    printf("\nNumber of items to write (1-5): ");
    scanf("%d", &count);
    getchar();
    
    if (count > 5) count = 5;
    
    RandomWriteItem* items = (RandomWriteItem*)malloc(count * sizeof(RandomWriteItem));
    
    for (int i = 0; i < count; i++) {
        printf("\nItem %d:\n", i + 1);
        printf("  Type (1=16-bit/D, 2=Bit/M, 3=Bit/Y, 4=32-bit/DD): ");
        int type;
        scanf("%d", &type);
        printf("  Address: ");
        scanf("%hu", &items[i].address);
        
        if (type == 1) {
            items[i].deviceType = 0x44;
            items[i].isBit = 0;
            printf("  Value (0-65535): ");
            scanf("%u", &items[i].value);
        } else if (type == 2) {
            items[i].deviceType = 0x4D;
            items[i].isBit = 1;
            printf("  Value (0=OFF, 1=ON): ");
            scanf("%u", &items[i].value);
        } else if (type == 3) {
            items[i].deviceType = 0x59;
            items[i].isBit = 1;
            printf("  Value (0=OFF, 1=ON): ");
            scanf("%u", &items[i].value);
        } else {
            items[i].deviceType = 0x4444;
            items[i].isBit = 0;
            printf("  Value (0-4294967295): ");
            scanf("%u", &items[i].value);
        }
        getchar();
    }
    
    printf("\nWriting...\n");
    if (plc_client_random_write(g_client, items, count) == 0) {
        printf("Random write successful!\n");
        
        printf("\nVerify writes? (y/n): ");
        char verify;
        scanf("%c", &verify);
        getchar();
        
        if (verify == 'y' || verify == 'Y') {
            printf("\nReading back...\n");
            RandomReadItem* readItems = (RandomReadItem*)malloc(count * sizeof(RandomReadItem));
            RandomReadResult* readResults = (RandomReadResult*)malloc(count * sizeof(RandomReadResult));
            
            for (int i = 0; i < count; i++) {
                readItems[i].deviceType = items[i].deviceType;
                readItems[i].address = items[i].address;
                readItems[i].isBit = items[i].isBit;
            }
            
            if (plc_client_random_read(g_client, readItems, count, readResults) == 0) {
                int allMatch = 1;
                for (int i = 0; i < count; i++) {
                    if (readResults[i].value != items[i].value) {
                        allMatch = 0;
                        printf("  Item %d: Expected %u, Got %u - MISMATCH!\n", 
                               i + 1, items[i].value, readResults[i].value);
                    }
                }
                if (allMatch) {
                    printf("All values verified!\n");
                }
            } else {
                printf("Verification read failed\n");
            }
            free(readItems);
            free(readResults);
        }
    } else {
        printf("Random write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(items);
    wait_for_enter();
}

// ==================== Diagnostics ====================

void test_loopback() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("LOOPBACK TEST (CMD 4EH)");
    
    printf("\nEnter test message (max 256 chars): ");
    char message[257];
    fgets(message, sizeof(message), stdin);
    message[strcspn(message, "\n")] = 0;
    
    if (strlen(message) == 0) {
        strcpy(message, "Hello M-PLC!");
    }
    
    uint8_t* sendData = (uint8_t*)message;
    size_t dataLen = strlen(message);
    uint8_t response[256];
    size_t responseLen;
    
    printf("\nSending: %s\n", message);
    
    if (plc_client_loopback_test(g_client, sendData, dataLen, response, &responseLen) == 0) {
        printf("Received: %.*s\n", (int)responseLen, response);
        if (responseLen == dataLen && memcmp(sendData, response, dataLen) == 0) {
            printf("Loopback PASSED! Data matches.\n");
        } else {
            printf("Loopback FAILED! Data mismatch.\n");
        }
    } else {
        printf("Loopback failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

// ==================== Main Menu ====================

void print_main_menu() {
    clear_screen();
    printf("\n");
    printf("|============================================================================|\n");
    printf("|                    M-PLC SDK - COMPLETE INTERACTIVE TEST                   |\n");
    printf("|============================================================================|\n");
    printf("|                                                                            |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |                         CONNECTION                                  |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |  1. Connect to PLC (Ethernet/Serial)                                |   |\n");
    printf("|  |  2. Disconnect from PLC                                             |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|                                                                            |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |                      16-BIT REGISTER OPERATIONS                     |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |  3. Read 16-bit Register (D)                                        |   |\n");
    printf("|  |  4. Write 16-bit Register (D)                                       |   |\n");
    printf("|  |  5. Batch Read 16-bit Registers                                     |   |\n");
    printf("|  |  6. Batch Write 16-bit Registers                                    |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|                                                                            |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |                      32-BIT REGISTER OPERATIONS                     |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |  7. Read 32-bit Register (DD)                                       |   |\n");
    printf("|  |  8. Write 32-bit Register (DD)                                      |   |\n");
    printf("|  |  9. Read Float (DD as IEEE 754)                                     |   |\n");
    printf("|  | 10. Write Float (DD as IEEE 754)                                    |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|                                                                            |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |                     DISCRETE OPERATIONS                             |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  | 11. Read Discrete (Single Point)                                    |   |\n");
    printf("|  | 12. Write Discrete (Single Point)                                   |   |\n");
    printf("|  | 13. Batch Discrete (Y0-Y7)                                          |   |\n");
    printf("|  | 14. Enable/Disable Status (Y0-Y7)                                   |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|                                                                            |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |                         PLC CONTROL                                 |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  | 15. Get System Status                                               |   |\n");
    printf("|  | 16. RUN/STOP Control (CAUTION)                                      |   |\n");
    printf("|  | 17. Single Discrete Control (SET/RESET/ENABLE/DISABLE)              |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|                                                                            |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |                      RANDOM MIXED ACCESS                            |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  | 18. Random Mixed Read (CMD 48H)                                     |   |\n");
    printf("|  | 19. Random Mixed Write (CMD 49H)                                    |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|                                                                            |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  |                         DIAGNOSTICS                                 |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|  | 20. Loopback Test (CMD 4EH)                                         |   |\n");
    printf("|  |---------------------------------------------------------------------|   |\n");
    printf("|                                                                            |\n");
    printf("|   0. Exit                                                                  |\n");
    printf("|                                                                            |\n");
    printf("|============================================================================|\n");
    print_status();
    printf("\nEnter choice: ");
}

int main() {
    int choice;
    
    do {
        print_main_menu();
        scanf("%d", &choice);
        getchar();
        
        switch(choice) {
            case 1: connect_to_plc(); break;
            case 2: disconnect_from_plc(); break;
            case 3: test_read_register_16(); break;
            case 4: test_write_register_16(); break;
            case 5: test_batch_read_16(); break;
            case 6: test_batch_write_16(); break;
            case 7: test_read_register_32(); break;
            case 8: test_write_register_32(); break;
            case 9: test_read_float(); break;
            case 10: test_write_float(); break;
            case 11: test_read_discrete(); break;
            case 12: test_write_discrete(); break;
            case 13: test_batch_discrete(); break;
            case 14: test_enable_status(); break;
            case 15: test_system_status(); break;
            case 16: test_run_stop(); break;
            case 17: test_single_discrete_control(); break;
            case 18: test_random_read(); break;
            case 19: test_random_write(); break;
            case 20: test_loopback(); break;
            case 0: 
                printf("\nExiting...\n");
                if (g_connected) {
                    disconnect_from_plc();
                }
                break;
            default:
                printf("\nInvalid choice!\n");
                wait_for_enter();
        }
    } while (choice != 0);
    
    return 0;
}