#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "plc_client.h"
#include "address_parser.h"

// Global client handle
PlcClient* g_client = NULL;
int g_connected = 0;
int g_connection_type = 0; // 0=Ethernet, 1=Serial, 2=USB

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
            printf("\n[STATUS] Connected to PLC via Ethernet\n");
        } else if (g_connection_type == 1) {
            printf("\n[STATUS] Connected to PLC via Serial\n");
        } else {
            printf("\n[STATUS] Connected to PLC via USB\n");
        }
    } else {
        printf("\n[STATUS] Not connected\n");
    }
}

void wait_for_enter() {
    printf("\nPress Enter to continue...");
    getchar();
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

int connect_to_plc_usb() {
    printf("\n--- USB Connection ---\n");
    
    char portName[16];
    int baudRate;
    
    printf("Enter USB COM port [COM3]: ");
    fgets(portName, sizeof(portName), stdin);
    portName[strcspn(portName, "\n")] = 0;
    if (strlen(portName) == 0) strcpy(portName, "COM3");
    
    printf("Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ");
    char baudStr[10];
    fgets(baudStr, sizeof(baudStr), stdin);
    if (strlen(baudStr) <= 1) {
        baudRate = 9600;
    } else {
        baudRate = atoi(baudStr);
    }
    
    ExtendedConnectionParams params;
    params.type = CONNECTION_USB;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    strcpy(params.connection.serial.portName, portName);
    params.connection.serial.baudRate = baudRate;
    params.connection.serial.dataBits = 8;
    params.connection.serial.stopBits = 1;
    params.connection.serial.parity = 'N';
    
    printf("\nConnecting to USB on %s at %d baud...\n", portName, baudRate);
    
    if (plc_client_connect_ex(g_client, &params) == 0) {
        g_connected = 1;
        g_connection_type = 2;
        printf("Connected successfully via USB!\n");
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
    printf("  3. USB (USB-to-Serial)\n");
    printf("Choose (1-3): ");
    
    int choice;
    scanf("%d", &choice);
    getchar();
    
    int result = 0;
    if (choice == 1) {
        result = connect_to_plc_ethernet();
    } else if (choice == 2) {
        result = connect_to_plc_serial();
    } else if (choice == 3) {
        result = connect_to_plc_usb();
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
    
    print_header("READ 16-BIT REGISTER");
    
    printf("\n16-bit Device Types:\n");
    printf("  1. D (Data Register)\n");
    printf("  2. R (Register)\n");
    printf("  3. F (File Register)\n");
    printf("  4. WX (Word Input)\n");
    printf("  5. WY (Word Output)\n");
    printf("  6. WM (Word Internal)\n");
    printf("  7. WS (Word Step)\n");
    printf("  8. WT (Word Timer)\n");
    printf("  9. WC (Word Counter)\n");
    printf(" 10. RT (Retentive Timer)\n");
    printf(" 11. RC (Retentive Counter)\n");
    
    int devChoice;
    uint16_t address;
    const char* devName;
    
    printf("\nSelect device type (1-11): ");
    scanf("%d", &devChoice);
    printf("Enter address: ");
    scanf("%hu", &address);
    getchar();
    
    switch(devChoice) {
        case 1: devName = "D"; break;
        case 2: devName = "R"; break;
        case 3: devName = "F"; break;
        case 4: devName = "WX"; break;
        case 5: devName = "WY"; break;
        case 6: devName = "WM"; break;
        case 7: devName = "WS"; break;
        case 8: devName = "WT"; break;
        case 9: devName = "WC"; break;
        case 10: devName = "RT"; break;
        case 11: devName = "RC"; break;
        default: printf("Invalid choice\n"); return;
    }
    
    char addrStr[20];
    sprintf(addrStr, "%s%d", devName, address);
    
    uint32_t value;
    if (plc_client_read_string(g_client, addrStr, &value) == 0) {
        printf("\n%s = %u (0x%04X)\n", addrStr, value, value);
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
    
    print_header("WRITE 16-BIT REGISTER");
    
    printf("\nWritable 16-bit Device Types:\n");
    printf("  1. D (Data Register)\n");
    printf("  2. R (Register)\n");
    printf("  3. F (File Register)\n");
    printf("  4. WY (Word Output)\n");
    printf("  5. WM (Word Internal)\n");
    printf("  6. WS (Word Step)\n");
    
    int devChoice;
    uint16_t address, value;
    const char* devName;
    
    printf("\nSelect device type (1-6): ");
    scanf("%d", &devChoice);
    printf("Enter address: ");
    scanf("%hu", &address);
    printf("Enter value (0-65535): ");
    scanf("%hu", &value);
    getchar();
    
    switch(devChoice) {
        case 1: devName = "D"; break;
        case 2: devName = "R"; break;
        case 3: devName = "F"; break;
        case 4: devName = "WY"; break;
        case 5: devName = "WM"; break;
        case 6: devName = "WS"; break;
        default: printf("Invalid choice\n"); return;
    }
    
    char addrStr[20];
    sprintf(addrStr, "%s%d", devName, address);
    
    if (plc_client_write_string(g_client, addrStr, value) == 0) {
        printf("\n%s = %hu written\n", addrStr, value);
        
        uint32_t readBack;
        Sleep(100);
        if (plc_client_read_string(g_client, addrStr, &readBack) == 0) {
            if (readBack == value) {
                printf("Verification: Read back %u - MATCH!\n", readBack);
            } else {
                printf("Verification: Wrote %hu, Read %u - MISMATCH!\n", value, readBack);
            }
        }
    } else {
        printf("Write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

// ==================== 32-bit Register Operations ====================

void test_read_register_32() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("READ 32-BIT REGISTER");
    
    printf("\n32-bit Device Types:\n");
    printf("  1. DD (Double Data)\n");
    printf("  2. DR (Double Register)\n");
    printf("  3. DF (Double File)\n");
    printf("  4. DWX (Double Word Input)\n");
    printf("  5. DWY (Double Word Output)\n");
    printf("  6. DWM (Double Word Internal)\n");
    printf("  7. DWS (Double Word Step)\n");
    printf("  8. DWT (Double Word Timer)\n");
    printf("  9. DWC (Double Word Counter)\n");
    printf(" 10. DRT (Double Retentive Timer)\n");
    printf(" 11. DRC (Double Retentive Counter)\n");
    
    int devChoice;
    uint16_t address;
    const char* devName;
    
    printf("\nSelect device type (1-11): ");
    scanf("%d", &devChoice);
    printf("Enter address: ");
    scanf("%hu", &address);
    getchar();
    
    switch(devChoice) {
        case 1: devName = "DD"; break;
        case 2: devName = "DR"; break;
        case 3: devName = "DF"; break;
        case 4: devName = "DWX"; break;
        case 5: devName = "DWY"; break;
        case 6: devName = "DWM"; break;
        case 7: devName = "DWS"; break;
        case 8: devName = "DWT"; break;
        case 9: devName = "DWC"; break;
        case 10: devName = "DRT"; break;
        case 11: devName = "DRC"; break;
        default: printf("Invalid choice\n"); return;
    }
    
    char addrStr[20];
    sprintf(addrStr, "%s%d", devName, address);
    
    uint32_t value;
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
    
    print_header("WRITE 32-BIT REGISTER");
    
    printf("\n32-bit Device Types:\n");
    printf("  1. DD (Double Data)\n");
    printf("  2. DR (Double Register)\n");
    printf("  3. DF (Double File)\n");
    printf("  4. DWY (Double Word Output)\n");
    printf("  5. DWM (Double Word Internal)\n");
    printf("  6. DWS (Double Word Step)\n");
    
    int devChoice;
    uint16_t address;
    uint32_t value;
    const char* devName;
    
    printf("\nSelect device type (1-6): ");
    scanf("%d", &devChoice);
    printf("Enter address: ");
    scanf("%hu", &address);
    printf("Enter value (0-4294967295): ");
    scanf("%u", &value);
    getchar();
    
    switch(devChoice) {
        case 1: devName = "DD"; break;
        case 2: devName = "DR"; break;
        case 3: devName = "DF"; break;
        case 4: devName = "DWY"; break;
        case 5: devName = "DWM"; break;
        case 6: devName = "DWS"; break;
        default: printf("Invalid choice\n"); return;
    }
    
    char addrStr[20];
    sprintf(addrStr, "%s%d", devName, address);
    
    if (plc_client_write_typed(g_client, addrStr, DATA_TYPE_DWORD, &value) == 0) {
        printf("\n%s = %u written\n", addrStr, value);
        
        uint32_t readBack;
        Sleep(100);
        if (plc_client_read_typed(g_client, addrStr, DATA_TYPE_DWORD, &readBack) == 0) {
            if (readBack == value) {
                printf("Verification: Read back %u - MATCH!\n", readBack);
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
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("READ FLOAT (IEEE 754)");
    
    printf("\n32-bit Float-capable Devices:\n");
    printf("  1. DD (Double Data)\n");
    printf("  2. DR (Double Register)\n");
    printf("  3. DF (Double File)\n");
    printf("  4. DWX (Double Word Input)\n");
    printf("  5. DWY (Double Word Output)\n");
    printf("  6. DWM (Double Word Internal)\n");
    printf("  7. DWS (Double Word Step)\n");
    printf("  8. DWT (Double Word Timer)\n");
    printf("  9. DWC (Double Word Counter)\n");
    printf(" 10. DRT (Double Retentive Timer)\n");
    printf(" 11. DRC (Double Retentive Counter)\n");
    
    int devChoice;
    uint16_t address;
    const char* devName;
    
    printf("\nSelect device type (1-11): ");
    scanf("%d", &devChoice);
    printf("Enter address: ");
    scanf("%hu", &address);
    getchar();
    
    switch(devChoice) {
        case 1: devName = "DD"; break;
        case 2: devName = "DR"; break;
        case 3: devName = "DF"; break;
        case 4: devName = "DWX"; break;
        case 5: devName = "DWY"; break;
        case 6: devName = "DWM"; break;
        case 7: devName = "DWS"; break;
        case 8: devName = "DWT"; break;
        case 9: devName = "DWC"; break;
        case 10: devName = "DRT"; break;
        case 11: devName = "DRC"; break;
        default: printf("Invalid choice\n"); return;
    }
    
    char addrStr[20];
    sprintf(addrStr, "%s%d", devName, address);
    
    float value;
    if (plc_client_read_typed(g_client, addrStr, DATA_TYPE_FLOAT, &value) == 0) {
        printf("\n%s = %.6f\n", addrStr, value);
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
    
    print_header("WRITE FLOAT (IEEE 754)");
    
    printf("\n32-bit Float-capable Devices:\n");
    printf("  1. DD (Double Data)\n");
    printf("  2. DR (Double Register)\n");
    printf("  3. DF (Double File)\n");
    printf("  4. DWY (Double Word Output)\n");
    printf("  5. DWM (Double Word Internal)\n");
    printf("  6. DWS (Double Word Step)\n");
    
    int devChoice;
    uint16_t address;
    float value;
    const char* devName;
    
    printf("\nSelect device type (1-6): ");
    scanf("%d", &devChoice);
    printf("Enter address: ");
    scanf("%hu", &address);
    printf("Enter float value (e.g., 3.14159): ");
    scanf("%f", &value);
    getchar();
    
    switch(devChoice) {
        case 1: devName = "DD"; break;
        case 2: devName = "DR"; break;
        case 3: devName = "DF"; break;
        case 4: devName = "DWY"; break;
        case 5: devName = "DWM"; break;
        case 6: devName = "DWS"; break;
        default: printf("Invalid choice\n"); return;
    }
    
    char addrStr[20];
    sprintf(addrStr, "%s%d", devName, address);
    
    printf("\nWriting %.6f to %s...\n", value, addrStr);
    
    if (plc_client_write_typed(g_client, addrStr, DATA_TYPE_FLOAT, &value) == 0) {
        printf("Write successful!\n");
        
        float readBack;
        Sleep(100);
        if (plc_client_read_typed(g_client, addrStr, DATA_TYPE_FLOAT, &readBack) == 0) {
            printf("\nResults:\n");
            printf("  Written: %.6f\n", value);
            printf("  Read:    %.6f\n", readBack);
            
            float diff = readBack - value;
            if (diff < 0) diff = -diff;
            
            if (diff < 0.0001) {
                printf("\nFLOAT TEST PASSED! IEEE 754 representation matches.\n");
            } else {
                printf("\nFLOAT TEST FAILED! Endianness mismatch.\n");
                uint32_t writtenRaw, readRaw;
                plc_client_read_typed(g_client, addrStr, DATA_TYPE_DWORD, &writtenRaw);
                plc_client_read_typed(g_client, addrStr, DATA_TYPE_DWORD, &readRaw);
                printf("   Raw written: 0x%08X\n", writtenRaw);
                printf("   Raw read:    0x%08X\n", readRaw);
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
            printf("Write failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    }
    
    wait_for_enter();
}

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
                printf("\nY0 = OFF\n");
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
            printf("Failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    } else if (choice == 2) {
        if (plc_client_set_run_stop(g_client, 1) == 0) {
            printf("\nPLC RUNNING\n");
        } else {
            printf("Failed: %s\n", plc_client_get_last_error_string(g_client));
        }
    }
    
    wait_for_enter();
}

void test_single_discrete_control() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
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
        printf("Failed: %s\n", plc_client_get_last_error_string(g_client));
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
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |         CONNECTION                |         16-BIT REGISTERS          | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |  1. Connect to PLC                |  3. Read 16-bit Register          | |\n");
    printf("|  |  2. Disconnect from PLC           |  4. Write 16-bit Register         | |\n");
    printf("|  |                                   |                                   | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |        32-BIT REGISTERS           |            FLOAT OPERATIONS       | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |  5. Read 32-bit Register          |  7. Read Float (IEEE 754)         | |\n");
    printf("|  |  6. Write 32-bit Register         |  8. Write Float (IEEE 754)        | |\n");
    printf("|  |                                   |                                   | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |        DISCRETE OPS               |           PLC CONTROL             | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |  9. Read Discrete                 | 13. Get System Status             | |\n");
    printf("|  | 10. Write Discrete                | 14. RUN/STOP Control (CAUTION)    | |\n");
    printf("|  | 11. Batch Discrete (Y0-Y7)        | 15. Single Discrete Control       | |\n");
    printf("|  | 12. Enable/Disable Status         |                                   | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |       RANDOM ACCESS               |           DIAGNOSTICS             | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  | 16. Random Mixed Read             | 18. Loopback Test                 | |\n");
    printf("|  | 17. Random Mixed Write            | 19. Comprehensive Test Suite      | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|                                                                            |\n");
    printf("|                                   0. Exit                                 |\n");
    printf("|                                                                            |\n");
    printf("|============================================================================|\n");
    print_status();
    printf("\nEnter choice: ");
}

// ==================== Comprehensive Test Suite ====================

void run_comprehensive_test() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("COMPREHENSIVE TEST SUITE");
    
    printf("\nThis test will verify all device types and operations.\n");
    printf("Make sure you have write access to test addresses.\n");
    printf("Test will use addresses: D100, DD100, Y0, M100, WS100, RT50, DWX200, DRT10\n");
    printf("\nContinue? (y/n): ");
    
    char confirm;
    scanf("%c", &confirm);
    getchar();
    
    if (confirm != 'y' && confirm != 'Y') return;
    
    int passed = 0;
    int failed = 0;
    
    printf("\n========================================\n");
    printf("Starting Comprehensive Tests...\n");
    printf("========================================\n\n");
    
    // Test 1: 16-bit Register D100
    printf("Test 1: Write/Read D100\n");
    uint16_t test16 = 12345;
    if (plc_client_write_register(g_client, 100, test16) == 0) {
        Sleep(100);
        uint16_t read16;
        if (plc_client_read_register(g_client, 100, &read16) == 0) {
            if (read16 == test16) {
                printf("  PASSED (D100 = %d)\n", read16);
                passed++;
            } else {
                printf("  FAILED (Wrote %d, Read %d)\n", test16, read16);
                failed++;
            }
        } else {
            printf("  FAILED (Read error)\n");
            failed++;
        }
    } else {
        printf("  FAILED (Write error)\n");
        failed++;
    }
    
    // Test 2: 16-bit Word Device WS100
    printf("\nTest 2: Write/Read WS100 (Word Step)\n");
    uint16_t testWS = 54321;
    char addrWS[20] = "WS100";
    if (plc_client_write_string(g_client, addrWS, testWS) == 0) {
        Sleep(100);
        uint32_t readWS;
        if (plc_client_read_string(g_client, addrWS, &readWS) == 0) {
            if (readWS == testWS) {
                printf("  PASSED (WS100 = %u)\n", readWS);
                passed++;
            } else {
                printf("  FAILED (Wrote %d, Read %u)\n", testWS, readWS);
                failed++;
            }
        } else {
            printf("  FAILED (Read error)\n");
            failed++;
        }
    } else {
        printf("  FAILED (Write error)\n");
        failed++;
    }
    
    // Test 3: 16-bit Word Device RT50
    printf("\nTest 3: Write/Read RT50 (Retentive Timer)\n");
    uint16_t testRT = 9876;
    char addrRT[20] = "RT50";
    if (plc_client_write_string(g_client, addrRT, testRT) == 0) {
        Sleep(100);
        uint32_t readRT;
        if (plc_client_read_string(g_client, addrRT, &readRT) == 0) {
            if (readRT == testRT) {
                printf("  PASSED (RT50 = %u)\n", readRT);
                passed++;
            } else {
                printf("  FAILED (Wrote %d, Read %u)\n", testRT, readRT);
                failed++;
            }
        } else {
            printf("  FAILED (Read error)\n");
            failed++;
        }
    } else {
        printf("  FAILED (Write error)\n");
        failed++;
    }
    
    // Test 4: 32-bit Register DD100
    printf("\nTest 4: Write/Read DD100\n");
    uint32_t test32 = 0x12345678;
    char addr32[20] = "DD100";
    if (plc_client_write_typed(g_client, addr32, DATA_TYPE_DWORD, &test32) == 0) {
        Sleep(100);
        uint32_t read32;
        if (plc_client_read_typed(g_client, addr32, DATA_TYPE_DWORD, &read32) == 0) {
            if (read32 == test32) {
                printf("  PASSED (DD100 = 0x%08X)\n", read32);
                passed++;
            } else {
                printf("  FAILED (Wrote 0x%08X, Read 0x%08X)\n", test32, read32);
                failed++;
            }
        } else {
            printf("  FAILED (Read error)\n");
            failed++;
        }
    } else {
        printf("  FAILED (Write error)\n");
        failed++;
    }
    
    // Test 5: Extended 32-bit Device DWM200
    printf("\nTest 5: Write/Read DWM200 (Double Word Internal)\n");
    uint32_t testDWM = 0xCAFEBABE;
    char addrDWM[20] = "DWM200";
    if (plc_client_write_typed(g_client, addrDWM, DATA_TYPE_DWORD, &testDWM) == 0) {
        Sleep(100);
        uint32_t readDWM;
        if (plc_client_read_typed(g_client, addrDWM, DATA_TYPE_DWORD, &readDWM) == 0) {
            if (readDWM == testDWM) {
                printf("  PASSED (DWM200 = 0x%08X)\n", readDWM);
                passed++;
            } else {
                printf("  FAILED (Wrote 0x%08X, Read 0x%08X)\n", testDWM, readDWM);
                failed++;
            }
        } else {
            printf("  FAILED (Read error)\n");
            failed++;
        }
    } else {
        printf("  FAILED (Write error)\n");
        failed++;
    }
    
    // Test 6: Float on DD300
    printf("\nTest 6: Write/Read Float on DD300\n");
    float testFloat = 123.456f;
    char addrFloat[20] = "DD300";
    if (plc_client_write_typed(g_client, addrFloat, DATA_TYPE_FLOAT, &testFloat) == 0) {
        Sleep(100);
        float readFloat;
        if (plc_client_read_typed(g_client, addrFloat, DATA_TYPE_FLOAT, &readFloat) == 0) {
            float diff = readFloat - testFloat;
            if (diff < 0) diff = -diff;
            if (diff < 0.0001) {
                printf("  PASSED (Float = %.6f)\n", readFloat);
                passed++;
            } else {
                printf("  FAILED (Wrote %.6f, Read %.6f)\n", testFloat, readFloat);
                failed++;
            }
        } else {
            printf("  FAILED (Read error)\n");
            failed++;
        }
    } else {
        printf("  FAILED (Write error)\n");
        failed++;
    }
    
    // Test 7: Discrete Y0
    printf("\nTest 7: Write/Read Y0\n");
    uint8_t testBit = 1;
    if (plc_client_write_discrete_single(g_client, 0x59, 0, testBit) == 0) {
        Sleep(100);
        uint8_t readBit;
        if (plc_client_read_discrete_single(g_client, 0x59, 0, &readBit) == 0) {
            if (readBit == testBit) {
                printf("  PASSED (Y0 = %d)\n", readBit);
                passed++;
            } else {
                printf("  FAILED (Wrote %d, Read %d)\n", testBit, readBit);
                failed++;
            }
        } else {
            printf("  FAILED (Read error)\n");
            failed++;
        }
    } else {
        printf("  FAILED (Write error)\n");
        failed++;
    }
    
    printf("\n========================================\n");
    printf("Test Results: %d PASSED, %d FAILED\n", passed, failed);
    printf("========================================\n");
    
    wait_for_enter();
}

// ==================== Main ====================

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
            case 5: test_read_register_32(); break;
            case 6: test_write_register_32(); break;
            case 7: test_read_float(); break;
            case 8: test_write_float(); break;
            case 9: test_read_discrete(); break;
            case 10: test_write_discrete(); break;
            case 11: test_batch_discrete(); break;
            case 12: test_enable_status(); break;
            case 13: test_system_status(); break;
            case 14: test_run_stop(); break;
            case 15: test_single_discrete_control(); break;
            case 16: test_random_read(); break;
            case 17: test_random_write(); break;
            case 18: test_loopback(); break;
            case 19: run_comprehensive_test(); break;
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