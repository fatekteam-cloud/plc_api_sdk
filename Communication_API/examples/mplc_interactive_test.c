#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "plc_client.h"

// Global client handle
PlcClient* g_client = NULL;
int g_connected = 0;

// ==================== Utility Functions ====================

void clear_screen() {
    system("cls");
}

void print_header(const char* title) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║  %-60s  ║\n", title);
    printf("╚════════════════════════════════════════════════════════════════════╝\n");
}

void print_status() {
    if (g_connected && plc_client_is_connected(g_client)) {
        printf("\n✅ STATUS: Connected to 192.168.2.4:501\n");
    } else {
        printf("\n❌ STATUS: Not connected\n");
    }
}

void wait_for_enter() {
    printf("\nPress Enter to continue...");
    getchar();
    getchar(); // Clear buffer
}

// ==================== Connection Management ====================

int connect_to_plc() {
    if (g_connected) {
        printf("Already connected!\n");
        return 1;
    }
    
    g_client = plc_client_create();
    if (!g_client) {
        printf("❌ Failed to create client\n");
        return 0;
    }
    
    ConnectionParams params;
    char ip[50];
    int port;
    
    printf("\nEnter PLC IP address [192.168.2.4]: ");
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
    
    params.ipAddress = ip;
    params.port = port;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("\nConnecting to %s:%d...\n", ip, port);
    
    if (plc_client_connect(g_client, &params) == 0) {
        g_connected = 1;
        printf("✅ Connected successfully!\n");
        return 1;
    } else {
        printf("❌ Connection failed: %s\n", plc_client_get_last_error_string(g_client));
        plc_client_destroy(g_client);
        g_client = NULL;
        return 0;
    }
}

void disconnect_from_plc() {
    if (g_connected && g_client) {
        plc_client_disconnect(g_client);
        plc_client_destroy(g_client);
        g_client = NULL;
        g_connected = 0;
        printf("✅ Disconnected\n");
    } else {
        printf("Not connected\n");
    }
}

// ==================== Register Operations ====================

void test_read_register() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
        return;
    }
    
    print_header("READ REGISTER (D100-D199)");
    
    uint16_t address;
    printf("\nEnter register address (100-199): ");
    scanf("%d", &address);
    getchar(); // Clear buffer
    
    uint16_t value;
    if (plc_client_read_register(g_client, address, &value) == 0) {
        printf("\n✅ D%d = %d (0x%04X)\n", address, value, value);
    } else {
        printf("❌ Read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_write_register() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
        return;
    }
    
    print_header("WRITE REGISTER (D200-D299)");
    
    uint16_t address, value;
    printf("\nEnter register address (200-299): ");
    scanf("%d", &address);
    printf("Enter value to write (0-65535): ");
    scanf("%d", &value);
    getchar(); // Clear buffer
    
    if (plc_client_write_register(g_client, address, value) == 0) {
        printf("\n✅ D%d = %d written\n", address, value);
        
        // Verify by reading back
        uint16_t readBack;
        Sleep(100);
        if (plc_client_read_register(g_client, address, &readBack) == 0) {
            if (readBack == value) {
                printf("✅ Verification: Read back %d - MATCH!\n", readBack);
            } else {
                printf("⚠️ Verification: Wrote %d, Read %d - MISMATCH!\n", value, readBack);
            }
        }
    } else {
        printf("❌ Write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_batch_read() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
        return;
    }
    
    print_header("BATCH READ REGISTERS");
    
    uint16_t start, count;
    printf("\nEnter start address: ");
    scanf("%d", &start);
    printf("Enter number of registers to read (1-64): ");
    scanf("%d", &count);
    getchar();
    
    if (count > 64) count = 64;
    
    uint16_t* values = (uint16_t*)malloc(count * sizeof(uint16_t));
    if (plc_client_read_registers(g_client, start, count, values) == 0) {
        printf("\n✅ Read %d registers from D%d:\n", count, start);
        printf("  ");
        for (int i = 0; i < count; i++) {
            printf("D%d=%d ", start + i, values[i]);
            if ((i + 1) % 5 == 0) printf("\n  ");
        }
        printf("\n");
    } else {
        printf("❌ Batch read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(values);
    wait_for_enter();
}

void test_batch_write() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
        return;
    }
    
    print_header("BATCH WRITE REGISTERS");
    
    uint16_t start, count;
    printf("\nEnter start address: ");
    scanf("%d", &start);
    printf("Enter number of registers to write (1-64): ");
    scanf("%d", &count);
    getchar();
    
    if (count > 64) count = 64;
    
    uint16_t* values = (uint16_t*)malloc(count * sizeof(uint16_t));
    printf("\nEnter %d values:\n", count);
    for (int i = 0; i < count; i++) {
        printf("  D%d: ", start + i);
        scanf("%d", &values[i]);
    }
    getchar();
    
    if (plc_client_write_registers(g_client, start, count, values) == 0) {
        printf("\n✅ Batch write successful\n");
        
        // Verify
        Sleep(100);
        uint16_t* readBack = (uint16_t*)malloc(count * sizeof(uint16_t));
        if (plc_client_read_registers(g_client, start, count, readBack) == 0) {
            int allMatch = 1;
            for (int i = 0; i < count; i++) {
                if (readBack[i] != values[i]) allMatch = 0;
            }
            if (allMatch) {
                printf("✅ Verification PASSED! All values match.\n");
            } else {
                printf("❌ Verification FAILED! Values don't match.\n");
            }
            free(readBack);
        }
    } else {
        printf("❌ Batch write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(values);
    wait_for_enter();
}

// ==================== Discrete Operations ====================

void test_read_discrete() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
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
    scanf("%d", &address);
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
        printf("\n✅ Value = %d (%s)\n", value, value ? "ON" : "OFF");
    } else {
        printf("❌ Read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_write_discrete() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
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
    scanf("%d", &address);
    printf("Enter value (0=OFF, 1=ON): ");
    scanf("%d", &value);
    getchar();
    
    switch(deviceChoice) {
        case 1: deviceType = 0x59; break;
        case 2: deviceType = 0x4D; break;
        default: printf("Invalid choice\n"); return;
    }
    
    if (plc_client_write_discrete_single(g_client, deviceType, address, value) == 0) {
        printf("\n✅ Written successfully\n");
        
        // Verify
        Sleep(100);
        uint8_t readBack;
        if (plc_client_read_discrete_single(g_client, deviceType, address, &readBack) == 0) {
            if (readBack == value) {
                printf("✅ Verification PASSED! Read back %d\n", readBack);
            } else {
                printf("❌ Verification FAILED! Wrote %d, Read %d\n", value, readBack);
            }
        }
    } else {
        printf("❌ Write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_batch_discrete() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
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
            printf("\n✅ Y0-Y7: ");
            for (int i = 0; i < 8; i++) {
                printf("%d", values[i]);
            }
            printf("\n");
        } else {
            printf("❌ Read failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    } else if (choice == 2) {
        printf("\nEnter 8-bit pattern (e.g., 10101010): ");
        char pattern[9];
        fgets(pattern, sizeof(pattern), stdin);
        pattern[strcspn(pattern, "\n")] = 0;
        
        for (int i = 0; i < 8 && i < strlen(pattern); i++) {
            values[i] = (pattern[i] == '1') ? 1 : 0;
        }
        
        if (plc_client_write_discrete_batch(g_client, 0x59, 0, 8, values) == 0) {
            printf("\n✅ Pattern written to Y0-Y7\n");
            
            // Verify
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
                    printf("✅ Verification PASSED!\n");
                } else {
                    printf("❌ Verification FAILED!\n");
                }
            }
        } else {
            printf("❌ Write failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    }
    
    wait_for_enter();
}

// ==================== Enable/Disable Status ====================

void test_enable_status() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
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
        printf("❌ Read failed: %s\n", plc_client_get_last_error_string(g_client));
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
                printf("\n✅ Y0 ENABLED\n");
            } else {
                printf("❌ Failed: %s\n", plc_client_get_last_error_string(g_client));
            }
            break;
        case 2:
            if (plc_client_control_discrete(g_client, 0x59, 0, DISCRETE_DISABLE) == 0) {
                printf("\n✅ Y0 DISABLED\n");
            } else {
                printf("❌ Failed: %s\n", plc_client_get_last_error_string(g_client));
            }
            break;
        case 3:
            if (plc_client_write_discrete_single(g_client, 0x59, 0, 1) == 0) {
                printf("\n✅ Y0 = ON\n");
            } else {
                printf("❌ Failed: %s\n", plc_client_get_last_error_string(g_client));
            }
            break;
        case 4:
            if (plc_client_write_discrete_single(g_client, 0x59, 0, 0) == 0) {
                printf("\n✅ Y0 = OFF\n");
            } else {
                printf("❌ Failed: %s\n", plc_client_get_last_error_string(g_client));
            }
            break;
        case 5:
            for (int i = 0; i < 8; i++) {
                plc_client_control_discrete(g_client, 0x59, i, DISCRETE_ENABLE);
                Sleep(50);
            }
            printf("\n✅ All Y0-Y7 ENABLED\n");
            break;
        case 6:
            for (int i = 0; i < 8; i++) {
                plc_client_control_discrete(g_client, 0x59, i, DISCRETE_DISABLE);
                Sleep(50);
            }
            printf("\n✅ All Y0-Y7 DISABLED\n");
            break;
        default:
            return;
    }
    
    wait_for_enter();
}

// ==================== PLC Control ====================

void test_system_status() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
        return;
    }
    
    print_header("PLC SYSTEM STATUS");
    
    PlcSystemStatus status;
    if (plc_client_get_system_status(g_client, &status) == 0) {
        printf("\n");
        printf("  ┌─────────────────────────────────────────┐\n");
        printf("  │  PLC Status                            │\n");
        printf("  ├─────────────────────────────────────────┤\n");
        printf("  │  RUN:           %-10s                │\n", status.isRunning ? "RUNNING" : "STOPPED");
        printf("  │  Battery Low:   %-10s                │\n", status.batteryLow ? "WARNING" : "OK");
        printf("  │  Checksum Err:  %-10s                │\n", status.checksumError ? "ERROR" : "OK");
        printf("  │  SD Card:       %-10s                │\n", status.memoryCardPresent ? "Present" : "None");
        printf("  │  WDT Timeout:   %-10s                │\n", status.watchdogTimeout ? "TIMEOUT" : "OK");
        printf("  │  ID Set:        %-10s                │\n", status.idSet ? "Set" : "Not Set");
        printf("  │  Emergency Stop:%-10s                │\n", status.emergencyStop ? "ACTIVE" : "Normal");
        printf("  └─────────────────────────────────────────┘\n");
    } else {
        printf("❌ Failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

void test_run_stop() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
        return;
    }
    
    print_header("RUN/STOP CONTROL (USE WITH CAUTION!)");
    
    printf("\n⚠️  WARNING: This will affect PLC execution!\n");
    printf("   Press 1 to STOP PLC, 2 to RUN PLC, 0 to cancel: ");
    
    int choice;
    scanf("%d", &choice);
    getchar();
    
    if (choice == 1) {
        if (plc_client_set_run_stop(g_client, 0) == 0) {
            printf("\n✅ PLC STOPPED\n");
        } else {
            printf("❌ Failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    } else if (choice == 2) {
        if (plc_client_set_run_stop(g_client, 1) == 0) {
            printf("\n✅ PLC RUNNING\n");
        } else {
            printf("❌ Failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    }
    
    wait_for_enter();
}

void test_single_discrete_control() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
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
    scanf("%d", &address);
    getchar();
    
    if (plc_client_control_discrete(g_client, 0x59, address, action) == 0) {
        printf("\n✅ Command sent to Y%d\n", address);
    } else {
        printf("❌ Failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

// ==================== Random Mixed Access ====================
void test_random_read() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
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
        printf("  Type (1=Register/D, 2=Bit/M, 3=Bit/Y): ");
        int type;
        scanf("%d", &type);
        printf("  Address: ");
        scanf("%d", &items[i].address);
        
        if (type == 1) {
            items[i].deviceType = 0x44;  // D register
            items[i].isBit = 0;
        } else if (type == 2) {
            items[i].deviceType = 0x4D;  // M bit
            items[i].isBit = 1;
        } else {
            items[i].deviceType = 0x59;  // Y output
            items[i].isBit = 1;
        }
        getchar();
    }
    
    printf("\nReading...\n");
    if (plc_client_random_read(g_client, items, count, results) == 0) {
        printf("\n✅ Results:\n");
        for (int i = 0; i < count; i++) {
            if (items[i].isBit) {
                const char* deviceName = (items[i].deviceType == 0x4D) ? "M" : "Y";
                printf("  Item %d: %s%d = %u (%s)\n", i + 1, deviceName, 
                       items[i].address, results[i].value, 
                       results[i].value ? "ON" : "OFF");
            } else {
                printf("  Item %d: D%d = %u (0x%04X)\n", i + 1, 
                       items[i].address, results[i].value, results[i].value);
            }
        }
    } else {
        printf("❌ Random read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(items);
    free(results);
    wait_for_enter();
}
void test_random_write() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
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
        printf("  Type (1=Register/D, 2=Bit/M, 3=Bit/Y): ");
        int type;
        scanf("%d", &type);
        printf("  Address: ");
        scanf("%d", &items[i].address);
        
        if (type == 1) {
            items[i].deviceType = 0x44;  // D register
            items[i].isBit = 0;
            printf("  Value (0-65535): ");
            scanf("%u", &items[i].value);
        } else if (type == 2) {
            items[i].deviceType = 0x4D;  // M bit
            items[i].isBit = 1;
            printf("  Value (0=OFF, 1=ON): ");
            scanf("%u", &items[i].value);
        } else {
            items[i].deviceType = 0x59;  // Y output
            items[i].isBit = 1;
            printf("  Value (0=OFF, 1=ON): ");
            scanf("%u", &items[i].value);
        }
        getchar();
    }
    
    printf("\nWriting...\n");
    if (plc_client_random_write(g_client, items, count) == 0) {
        printf("✅ Random write successful!\n");
        
        // Optional verification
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
                    printf("✅ All values verified!\n");
                }
            } else {
                printf("❌ Verification read failed\n");
            }
            free(readItems);
            free(readResults);
        }
    } else {
        printf("❌ Random write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(items);
    wait_for_enter();
}
// ==================== Diagnostics ====================

void test_loopback() {
    if (!g_connected) {
        printf("❌ Not connected to PLC\n");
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
        printf("✅ Received: %.*s\n", (int)responseLen, response);
        if (responseLen == dataLen && memcmp(sendData, response, dataLen) == 0) {
            printf("✅ Loopback PASSED! Data matches.\n");
        } else {
            printf("❌ Loopback FAILED! Data mismatch.\n");
        }
    } else {
        printf("❌ Loopback failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

// ==================== Main Menu ====================

void print_main_menu() {
    clear_screen();
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                    M-PLC SDK - COMPLETE INTERACTIVE TEST                   ║\n");
    printf("╠════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║                                                                             ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────┐   ║\n");
    printf("║  │                         CONNECTION                                   │   ║\n");
    printf("║  ├─────────────────────────────────────────────────────────────────────┤   ║\n");
    printf("║  │  1. Connect to PLC                                                   │   ║\n");
    printf("║  │  2. Disconnect from PLC                                              │   ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────┘   ║\n");
    printf("║                                                                             ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────┐   ║\n");
    printf("║  │                      REGISTER OPERATIONS                             │   ║\n");
    printf("║  ├─────────────────────────────────────────────────────────────────────┤   ║\n");
    printf("║  │  3. Read Single Register (D100-D199)                                 │   ║\n");
    printf("║  │  4. Write Single Register (D200-D299)                                │   ║\n");
    printf("║  │  5. Batch Read Registers                                             │   ║\n");
    printf("║  │  6. Batch Write Registers                                            │   ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────┘   ║\n");
    printf("║                                                                             ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────┐   ║\n");
    printf("║  │                     DISCRETE OPERATIONS                              │   ║\n");
    printf("║  ├─────────────────────────────────────────────────────────────────────┤   ║\n");
    printf("║  │  7. Read Discrete (Single Point)                                     │   ║\n");
    printf("║  │  8. Write Discrete (Single Point)                                    │   ║\n");
    printf("║  │  9. Batch Discrete (Y0-Y7)                                           │   ║\n");
    printf("║  │ 10. Enable/Disable Status (Y0-Y7)                                    │   ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────┘   ║\n");
    printf("║                                                                             ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────┐   ║\n");
    printf("║  │                         PLC CONTROL                                  │   ║\n");
    printf("║  ├─────────────────────────────────────────────────────────────────────┤   ║\n");
    printf("║  │ 11. Get System Status                                                │   ║\n");
    printf("║  │ 12. RUN/STOP Control (⚠️ CAUTION)                                    │   ║\n");
    printf("║  │ 13. Single Discrete Control (SET/RESET/ENABLE/DISABLE)               │   ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────┘   ║\n");
    printf("║                                                                             ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────┐   ║\n");
    printf("║  │                      RANDOM MIXED ACCESS                             │   ║\n");
    printf("║  ├─────────────────────────────────────────────────────────────────────┤   ║\n");
    printf("║  │ 14. Random Mixed Read (CMD 48H)                                      │   ║\n");
    printf("║  │ 15. Random Mixed Write (CMD 49H)                                     │   ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────┘   ║\n");
    printf("║                                                                             ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────┐   ║\n");
    printf("║  │                         DIAGNOSTICS                                  │   ║\n");
    printf("║  ├─────────────────────────────────────────────────────────────────────┤   ║\n");
    printf("║  │ 16. Loopback Test (CMD 4EH)                                          │   ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────┘   ║\n");
    printf("║                                                                             ║\n");
    printf("║  0. Exit                                                                     ║\n");
    printf("║                                                                             ║\n");
    printf("╚════════════════════════════════════════════════════════════════════════════╝\n");
    print_status();
    printf("\nEnter choice: ");
}

int main() {
    int choice;
    
    do {
        print_main_menu();
        scanf("%d", &choice);
        getchar(); // Clear buffer
        
        switch(choice) {
            case 1: connect_to_plc(); break;
            case 2: disconnect_from_plc(); break;
            case 3: test_read_register(); break;
            case 4: test_write_register(); break;
            case 5: test_batch_read(); break;
            case 6: test_batch_write(); break;
            case 7: test_read_discrete(); break;
            case 8: test_write_discrete(); break;
            case 9: test_batch_discrete(); break;
            case 10: test_enable_status(); break;
            case 11: test_system_status(); break;
            case 12: test_run_stop(); break;
            case 13: test_single_discrete_control(); break;
            case 14: test_random_read(); break;
            case 15: test_random_write(); break;
            case 16: test_loopback(); break;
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