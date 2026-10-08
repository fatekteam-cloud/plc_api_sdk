#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>
#include "plc_client.h"
#if defined(FATEK_BUILD_BINARY)
#include "address_parser.h"
#endif

// ==================== USB/COM Port Enumeration ====================

typedef struct {
    char portName[16];
    char description[128];
    char manufacturer[64];
    int vid;
    int pid;
} UsbDeviceInfo;

int enumerate_com_ports(UsbDeviceInfo* devices, int maxDevices) {
    int count = 0;
    
    // Scan COM ports 1-32
    for (int i = 1; i <= 32 && count < maxDevices; i++) {
        char portName[16];
        sprintf(portName, "COM%d", i);
        
        // Try to open the port to see if it exists
        HANDLE hCom = CreateFileA(
            portName,
            GENERIC_READ | GENERIC_WRITE,
            0,
            NULL,
            OPEN_EXISTING,
            0,
            NULL
        );
        
        if (hCom != INVALID_HANDLE_VALUE) {
            CloseHandle(hCom);
            
            // Port exists, add it to the list
            strcpy(devices[count].portName, portName);
            
            // Try to get friendly name from registry
            HKEY hKey;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
                char valueName[256];
                char valueData[256];
                DWORD valueNameSize = sizeof(valueName);
                DWORD valueDataSize = sizeof(valueData);
                DWORD type;
                DWORD index = 0;
                int found = 0;
                
                while (RegEnumValueA(hKey, index, valueName, &valueNameSize, NULL, &type, (LPBYTE)valueData, &valueDataSize) == ERROR_SUCCESS) {
                    if (strcmp(valueData, portName) == 0) {
                        // Found the friendly name
                        sprintf(devices[count].description, "%s (%s)", portName, valueName);
                        
                        // Check for Fatek
                        char upperName[256];
                        strcpy(upperName, valueName);
                        for (int j = 0; upperName[j]; j++) upperName[j] = toupper(upperName[j]);
                        
                        if (strstr(upperName, "FATEK") != NULL || 
                            strstr(upperName, "MPLC") != NULL ||
                            strstr(upperName, "USB") != NULL) {
                            strcpy(devices[count].manufacturer, "Fatek MPLC");
                        } else {
                            strcpy(devices[count].manufacturer, "COM Port");
                        }
                        found = 1;
                        count++;
                        break;
                    }
                    index++;
                    valueNameSize = sizeof(valueName);
                    valueDataSize = sizeof(valueData);
                }
                RegCloseKey(hKey);
                
                if (!found) {
                    // No friendly name found
                    sprintf(devices[count].description, "%s (Unknown)", portName);
                    strcpy(devices[count].manufacturer, "COM Port");
                    count++;
                }
            } else {
                // Could not read registry, just use basic info
                sprintf(devices[count].description, "%s (Basic)", portName);
                strcpy(devices[count].manufacturer, "COM Port");
                count++;
            }
        }
    }
    
    return count;
}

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
        const char* transport = "Unknown";
        if (g_connection_type == 0)      transport = "Ethernet";
        else if (g_connection_type == 1) transport = "Serial";
        else                             transport = "USB";

        #if FATEK_HAS_BOTH_PROTOCOLS
            ProtocolType p = plc_client_get_protocol(g_client);
            const char* proto = plc_client_protocol_name(p);
            printf("\n[STATUS] Connected via %s — Protocol: %s\n", transport, proto);
        #else
            printf("\n[STATUS] Connected via %s — Protocol: %s\n",
                transport, FATEK_BUILD_NAME);
        #endif
    } else {
        printf("\n[STATUS] Not connected\n");
    }
}

void wait_for_enter() {
    printf("\nPress Enter to continue...");
    getchar();
}

// ==================== Protocol Selection ====================

/*
 * Ask the user which FATEK protocol to use for this connection.
 *
 * The right answer depends on the PLC series:
 *   - M Series (M1, M2, M3, ...)    → Binary protocol with CRC16
 *   - FBs / FBe Series              → ASCII protocol with LRC
 *
 * The default is chosen based on the connection type:
 *   - Ethernet     → default Binary (M Series is the common Ethernet target)
 *   - Serial / USB → default ASCII  (FBs is the common serial target)
 *
 * Users can override either way.
 */

#if FATEK_HAS_BOTH_PROTOCOLS
static ProtocolType ask_protocol(int connectionType) {
    printf("\n");
    printf("|------------------------------------------------------------------|\n");
    printf("|  Protocol Selection                                              |\n");
    printf("|------------------------------------------------------------------|\n");
    printf("|  The PLC's series determines the correct protocol:               |\n");
    printf("|    M Series (M1, M2, M3, ...) -> Binary                          |\n");
    printf("|    FBs Series / FBe Series    -> ASCII                           |\n");
    printf("|------------------------------------------------------------------|\n");

    int defaultChoice;
    if (connectionType == 0) {
        /* Ethernet */
        printf("|  1. Binary (M Series)   [default]                                |\n");
        printf("|  2. ASCII  (FBs Series)                                          |\n");
        defaultChoice = 1;
    } else {
        /* Serial or USB */
        printf("|  1. ASCII  (FBs Series)  [default]                               |\n");
        printf("|  2. Binary (M Series)                                            |\n");
        defaultChoice = 1;
    }
    printf("|------------------------------------------------------------------|\n");
    printf("Choose (1-2) [%d]: ", defaultChoice);

    char buf[16];
    if (fgets(buf, sizeof(buf), stdin) == NULL) {
        return (connectionType == 0) ? PROTOCOL_BINARY : PROTOCOL_ASCII;
    }
    /* Strip newline */
    buf[strcspn(buf, "\r\n")] = '\0';

    if (buf[0] == '\0') {
        /* User pressed Enter - use default */
        return (connectionType == 0) ? PROTOCOL_BINARY : PROTOCOL_ASCII;
    }

    int choice = atoi(buf);

    if (connectionType == 0) {
        /* Ethernet: 1=Binary, 2=ASCII */
        return (choice == 2) ? PROTOCOL_ASCII : PROTOCOL_BINARY;
    } else {
        /* Serial/USB: 1=ASCII, 2=Binary */
        return (choice == 2) ? PROTOCOL_BINARY : PROTOCOL_ASCII;
    }
}
#endif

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
    
    printf("Enter data bits (7 or 8) [7]: ");
    fgets(dataBitsStr, sizeof(dataBitsStr), stdin);
    if (strlen(dataBitsStr) <= 1) {
        dataBits = 7;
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
        parity = 'E';
    } else {
        parity = toupper(parityStr[0]);
    }
    
    ExtendedConnectionParams params;
    memset(&params, 0, sizeof(params));
    params.type = CONNECTION_SERIAL;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    #if FATEK_HAS_BOTH_PROTOCOLS
    params.protocol = plc_client_get_protocol(g_client);
    #endif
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
    printf("\n--- USB / COM Port Connection ---\n");
    
    char portName[16] = {0};
    
#ifdef _WIN32
    // Get list of available COM ports
    UsbDeviceInfo devices[32];
    int numDevices = enumerate_com_ports(devices, 32);
    
    if (numDevices == 0) {
        printf("No COM ports found.\n");
        printf("  - Make sure USB cable is connected\n");
        printf("  - Make sure device drivers are installed\n");
        printf("\nPress Enter to retry scanning, or 'q' to cancel: ");
        char retry = getchar();
        getchar();
        if (retry == 'q' || retry == 'Q') {
            return 0;
        }
        numDevices = enumerate_com_ports(devices, 32);
        if (numDevices == 0) {
            printf("Still no devices found. Cancelling.\n");
            return 0;
        }
    }
    
    printf("\n|-----------------------------------------------------------------|\n");
    printf("|                      Available COM Ports                        |");
    printf("\n|-----------------------------------------------------------------|\n");
    printf("| #  | Port             | Description                             |\n");
    printf("|----|------------------|-----------------------------------------|\n");
    
    int fatekIndex = -1;
    for (int i = 0; i < numDevices; i++) {
        // Check if it might be a Fatek device
        char upperDesc[256];
        strcpy(upperDesc, devices[i].description);
        for (int j = 0; upperDesc[j]; j++) upperDesc[j] = toupper(upperDesc[j]);
        
        if (strstr(upperDesc, "FATEK") != NULL || 
            strstr(upperDesc, "MPLC") != NULL ||
            strstr(upperDesc, "USB") != NULL ||
            strstr(devices[i].portName, "COM8") != NULL) {
            printf("| %2d | %-16s | %-39s | Fatek MPLC\n", 
                   i + 1, devices[i].portName, devices[i].description);
            if (fatekIndex == -1) fatekIndex = i;
        } else {
            printf("| %2d | %-16s | %-39s |\n", 
                   i + 1, devices[i].portName, devices[i].description);
        }
    }
    printf("|----|------------------|-----------------------------------------|\n");
    printf("|  0 | Cancel           |                                         |\n");
    printf("|----|------------------|-----------------------------------------|\n");
    
    if (fatekIndex != -1) {
        printf("\n Fatek MPLC detected on %s (Option %d)\n", 
               devices[fatekIndex].portName, fatekIndex + 1);
        printf("   Press Enter to auto-select, or enter a different number: ");
        char choiceStr[10];
        fgets(choiceStr, sizeof(choiceStr), stdin);
        choiceStr[strcspn(choiceStr, "\n")] = 0;
        
        int choice;
        if (strlen(choiceStr) == 0) {
            choice = fatekIndex + 1;
        } else {
            choice = atoi(choiceStr);
        }
        
        if (choice <= 0 || choice > numDevices) {
            printf("Cancelled.\n");
            return 0;
        }
        
        int selected = choice - 1;
        strcpy(portName, devices[selected].portName);
        printf("\nSelected: %s - %s\n", portName, devices[selected].description);
    } else {
        printf("\nSelect COM port (1-%d) or 0 to cancel: ", numDevices);
        int choice;
        scanf("%d", &choice);
        getchar();
        
        if (choice <= 0 || choice > numDevices) {
            printf("Cancelled.\n");
            return 0;
        }
        
        int selected = choice - 1;
        strcpy(portName, devices[selected].portName);
        printf("\nSelected: %s - %s\n", portName, devices[selected].description);
    }
#else
    // Linux version
    printf("Enter USB COM port [ttyUSB0]: ");
    fgets(portName, sizeof(portName), stdin);
    portName[strcspn(portName, "\n")] = 0;
    if (strlen(portName) == 0) strcpy(portName, "ttyUSB0");
#endif
    
    int baudRate = 9600;
    char baudStr[10];
    printf("\nEnter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ");
    fgets(baudStr, sizeof(baudStr), stdin);
    if (strlen(baudStr) > 1) {
        baudRate = atoi(baudStr);
    }
    
    /* Serial parameters. FATEK FBs default: 9600, 7 data bits, 1 stop bit,
     * Even parity ('7E1'). Ask the user so it can be overridden for
     * M-series PLCs that commonly use 8N1. */
    int  dataBits = 7;
    int  stopBits = 1;
    char parity   = 'E';
    
    char dataBitsStr[10];
    printf("Enter data bits (7 or 8) [7]: ");
    fgets(dataBitsStr, sizeof(dataBitsStr), stdin);
    if (strlen(dataBitsStr) > 1) {
        dataBits = atoi(dataBitsStr);
    }
    
    char stopBitsStr[10];
    printf("Enter stop bits (1 or 2) [1]: ");
    fgets(stopBitsStr, sizeof(stopBitsStr), stdin);
    if (strlen(stopBitsStr) > 1) {
        stopBits = atoi(stopBitsStr);
    }
    
    char parityStr[10];
    printf("Enter parity (N=None, E=Even, O=Odd) [E]: ");
    fgets(parityStr, sizeof(parityStr), stdin);
    parityStr[strcspn(parityStr, "\r\n")] = '\0';
    if (strlen(parityStr) >= 1) {
        parity = toupper(parityStr[0]);
    }
    
    printf("\nConnecting to %s at %d %d%c%d...\n", portName, baudRate, dataBits, parity, stopBits);
    printf("  Timeout: 3000 ms\n");
    printf("\n");
    
    ExtendedConnectionParams params;
    memset(&params, 0, sizeof(params));
    params.type = CONNECTION_USB;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    #if FATEK_HAS_BOTH_PROTOCOLS
    params.protocol = plc_client_get_protocol(g_client);
    #endif
    strcpy(params.connection.serial.portName, portName);
    params.connection.serial.baudRate = baudRate;
    params.connection.serial.dataBits = dataBits;
    params.connection.serial.stopBits = stopBits;
    params.connection.serial.parity = parity;

    // Try to connect
    int result = plc_client_connect_ex(g_client, &params);
    
    if (result == 0) {
        g_connected = 1;
        g_connection_type = 2;
        printf("Connected successfully via USB!\n");
        return 1;
    } else {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(g_client));
        printf("\nTroubleshooting tips:\n");
        printf("  1. Try a different baud rate (9600, 19200, 38400, 57600, 115200)\n");
        printf("  2. Make sure the USB cable is properly connected\n");
        printf("  3. Check if the USB driver is installed correctly\n");
        printf("  4. Try connecting with the Debug Tool first to verify the connection\n");
        printf("  5. Make sure the PLC is powered on and the USB port is active\n");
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
    if (scanf("%d", &choice) != 1) {
        printf("Invalid input!\n");
        int c; while ((c = getchar()) != '\n' && c != EOF) {}
        plc_client_destroy(g_client);
        g_client = NULL;
        return 0;
    }
    int c; while ((c = getchar()) != '\n' && c != EOF) {}
    
    if (choice < 1 || choice > 3) {
        printf("Invalid choice!\n");
        plc_client_destroy(g_client);
        g_client = NULL;
        return 0;
    }
    
    /* Pick a sensible default protocol based on the connection type:
     *   0 (Ethernet)     -> default Binary (M Series)
     *   1 (Serial/USB)   -> default ASCII  (FBs Series) */
    #if FATEK_HAS_BOTH_PROTOCOLS
        int connTypeForDefault = (choice == 1) ? 0 : 1;

        ProtocolType protocol = ask_protocol(connTypeForDefault);

        if (plc_client_set_protocol(g_client, protocol) != 0) {
            printf("Failed to set protocol.\n");
            plc_client_destroy(g_client);
            g_client = NULL;
            return 0;
        }
        printf("\n  Using protocol: %s\n", plc_client_protocol_name(protocol));
    #else
        printf("\n  Using protocol: %s\n", FATEK_BUILD_NAME);
    #endif
    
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
    printf("  7. WT (Word Timer)\n");
    printf("  8. WC (Word Counter)\n");
    printf("  9. RT (Retentive Timer)\n");
    printf(" 10. RC (Retentive Counter)\n");
    
    int devChoice;
    uint16_t address, value;
    const char* devName;
    
    printf("\nSelect device type (1-10): ");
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
        case 7: devName = "WT"; break;
        case 8: devName = "WC"; break;
        case 9: devName = "RT"; break;
        case 10: devName = "RC"; break;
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
    printf("  7. DWT (Double Word Timer)\n");
    printf("  8. DWC (Double Word Counter)\n");
    printf("  9. DRT (Double Retentive Timer)\n");
    printf(" 10. DRC (Double Retentive Counter)\n");
    
    int devChoice;
    uint16_t address;
    uint32_t value;
    const char* devName;
    
    printf("\nSelect device type (1-10): ");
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
        case 7: devName = "DWT"; break;
        case 8: devName = "DWC"; break;
        case 9: devName = "DRT"; break;
        case 10: devName = "DRC"; break;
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
    printf("  7. DWT (Double Word Timer)\n");
    printf("  8. DWC (Double Word Counter)\n");
    printf("  9. DRT (Double Retentive Timer)\n");
    printf(" 10. DRC (Double Retentive Counter)\n");
    
    int devChoice;
    uint16_t address;
    float value;
    const char* devName;
    
    printf("\nSelect device type (1-10): ");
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
        case 7: devName = "DWT"; break;
        case 8: devName = "DWC"; break;
        case 9: devName = "DRT"; break;
        case 10: devName = "DRC"; break;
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

// ==================== Batch 16-bit Register Operations ====================

void test_batch_read_16() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("BATCH READ 16-BIT REGISTERS");
    
    printf("\n16-bit Device Types:\n");
    printf("  1. D (Data Register)\n");
    printf("  2. R (Register)\n");
    printf("  3. F (File Register)\n");
    printf("  4. WS (Word Step)\n");
    printf("  5. WT (Word Timer)\n");
    printf("  6. WC (Word Counter)\n");
    printf("  7. RT (Retentive Timer)\n");
    printf("  8. RC (Retentive Counter)\n");
    printf("  9. WY (Word Output)\n");
    printf(" 10. WM (Word Internal)\n");
    
    int devChoice;
    uint16_t startAddress, count;
    const char* devName;
    uint32_t deviceType;
    
    printf("\nSelect device type (1-10): ");
    scanf("%d", &devChoice);
    printf("Enter start address: ");
    scanf("%hu", &startAddress);
    printf("Enter count (1-64): ");
    scanf("%hu", &count);
    getchar();
    
    if (count > 64) count = 64;
    
    switch(devChoice) {
        case 1: devName = "D"; deviceType = 0x44; break;
        case 2: devName = "R"; deviceType = 0x52; break;
        case 3: devName = "F"; deviceType = 0x46; break;
        case 4: devName = "WS"; deviceType = 0x5753; break;
        case 5: devName = "WT"; deviceType = 0x5754; break;
        case 6: devName = "WC"; deviceType = 0x5743; break;
        case 7: devName = "RT"; deviceType = 0x5254; break;
        case 8: devName = "RC"; deviceType = 0x5243; break;
        case 9: devName = "WY"; deviceType = 0x5759; break;
        case 10: devName = "WM"; deviceType = 0x574D; break;
        default: printf("Invalid choice\n"); return;
    }
    
    uint16_t* values = (uint16_t*)malloc(count * sizeof(uint16_t));
    if (!values) {
        printf("Memory allocation failed\n");
        return;
    }
    
    printf("\nReading %s%d to %s%d...\n", devName, startAddress, devName, startAddress + count - 1);
    
    if (plc_client_read_registers_ex(g_client, deviceType, startAddress, count, values) == 0) {
        printf("\nResults:\n");
        for (int i = 0; i < count; i++) {
            printf("  %s%d = %u (0x%04X)\n", devName, startAddress + i, values[i], values[i]);
        }
        printf("\nBatch read successful!\n");
    } else {
        printf("Batch read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(values);
    wait_for_enter();
}

void test_batch_write_16() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("BATCH WRITE 16-BIT REGISTERS");
    
    printf("\nWritable 16-bit Device Types:\n");
    printf("  1. D (Data Register)\n");
    printf("  2. R (Register)\n");
    printf("  3. F (File Register)\n");
    printf("  4. WS (Word Step)\n");
    printf("  5. WT (Word Timer)\n");
    printf("  6. WC (Word Counter)\n");
    printf("  7. RT (Retentive Timer)\n");
    printf("  8. RC (Retentive Counter)\n");
    printf("  9. WY (Word Output)\n");
    printf(" 10. WM (Word Internal)\n");
    
    int devChoice;
    uint16_t startAddress, count;
    const char* devName;
    uint32_t deviceType;
    
    printf("\nSelect device type (1-10): ");
    scanf("%d", &devChoice);
    printf("Enter start address: ");
    scanf("%hu", &startAddress);
    printf("Enter count (1-64): ");
    scanf("%hu", &count);
    getchar();
    
    if (count > 64) count = 64;
    
    switch(devChoice) {
        case 1: devName = "D"; deviceType = 0x44; break;
        case 2: devName = "R"; deviceType = 0x52; break;
        case 3: devName = "F"; deviceType = 0x46; break;
        case 4: devName = "WS"; deviceType = 0x5753; break;
        case 5: devName = "WT"; deviceType = 0x5754; break;
        case 6: devName = "WC"; deviceType = 0x5743; break;
        case 7: devName = "RT"; deviceType = 0x5254; break;
        case 8: devName = "RC"; deviceType = 0x5243; break;
        case 9: devName = "WY"; deviceType = 0x5759; break;
        case 10: devName = "WM"; deviceType = 0x574D; break;
        default: printf("Invalid choice\n"); return;
    }
    
    uint16_t* values = (uint16_t*)malloc(count * sizeof(uint16_t));
    if (!values) {
        printf("Memory allocation failed\n");
        return;
    }
    
    printf("\nEnter %d values for %s%d to %s%d:\n", count, devName, startAddress, devName, startAddress + count - 1);
    for (int i = 0; i < count; i++) {
        printf("  %s%d: ", devName, startAddress + i);
        scanf("%hu", &values[i]);
    }
    getchar();
    
    printf("\nWriting to %s%d to %s%d...\n", devName, startAddress, devName, startAddress + count - 1);
    
    if (plc_client_write_registers_ex(g_client, deviceType, startAddress, count, values) == 0) {
        printf("Batch write successful!\n");
        
        // Verify
        Sleep(100);
        uint16_t* readValues = (uint16_t*)malloc(count * sizeof(uint16_t));
        if (readValues && plc_client_read_registers_ex(g_client, deviceType, startAddress, count, readValues) == 0) {
            printf("\nVerification:\n");
            int allMatch = 1;
            for (int i = 0; i < count; i++) {
                printf("  %s%d = %u %s\n", devName, startAddress + i, readValues[i],
                       (readValues[i] == values[i]) ? "OK" : "FAIL");
                if (readValues[i] != values[i]) allMatch = 0;
            }
            if (allMatch) {
                printf("\nALL VALUES MATCH!\n");
            } else {
                printf("\nMISMATCH DETECTED!\n");
            }
            free(readValues);
        }
    } else {
        printf("Batch write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    free(values);
    wait_for_enter();
}

// ==================== Batch 32-bit Register Operations ====================

void test_batch_read_32() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("BATCH READ 32-BIT REGISTERS");
    
    printf("\n32-bit Device Types:\n");
    printf("  1. DD (Double Data)\n");
    printf("  2. DR (Double Register)\n");
    printf("  3. DF (Double File)\n");
    printf("  4. DWM (Double Word Internal)\n");
    printf("  5. DWS (Double Word Step)\n");
    printf("  6. DWT (Double Word Timer)\n");
    printf("  7. DWC (Double Word Counter)\n");
    printf("  8. DRT (Double Retentive Timer)\n");
    printf("  9. DRC (Double Retentive Counter)\n");
    printf(" 10. DWY (Double Word Output)\n");
    
    int devChoice;
    uint16_t startAddress, count;
    const char* devName;
    uint32_t deviceType;
    
    printf("\nSelect device type (1-10): ");
    scanf("%d", &devChoice);
    printf("Enter start address: ");
    scanf("%hu", &startAddress);
    printf("Enter count: ");
    scanf("%hu", &count);
    getchar();
    
    if (count > 16) count = 16;
    
    switch(devChoice) {
        case 1: devName = "DD"; deviceType = 0x4444; break;
        case 2: devName = "DR"; deviceType = 0x4452; break;
        case 3: devName = "DF"; deviceType = 0x4446; break;
        case 4: devName = "DWM"; deviceType = 0x44574D; break;
        case 5: devName = "DWS"; deviceType = 0x445753; break;
        case 6: devName = "DWT"; deviceType = 0x445754; break;
        case 7: devName = "DWC"; deviceType = 0x445743; break;
        case 8: devName = "DRT"; deviceType = 0x445254; break;
        case 9: devName = "DRC"; deviceType = 0x445243; break;
        case 10: devName = "DWY"; deviceType = 0x445759; break;
        default: printf("Invalid choice\n"); return;
    }
    
    printf("\nNOTE: 32-bit registers use 2 consecutive 16-bit registers.\n");
    printf("   Reading addresses will be spaced by 2 to avoid overlap:\n");
    printf("   ");
    for (int i = 0; i < count; i++) {
        printf("%s%d", devName, startAddress + (i * 2));
        if (i < count - 1) printf(", ");
    }
    printf("\n\n");
    
    uint32_t* values = (uint32_t*)malloc(count * sizeof(uint32_t));
    if (!values) {
        printf("Memory allocation failed\n");
        return;
    }
    
    int success = 1;
    for (int i = 0; i < count; i++) {
        uint16_t addr = startAddress + (i * 2);
        if (plc_client_read_register_32(g_client, deviceType, addr, &values[i]) != 0) {
            printf("Failed to read %s%d\n", devName, addr);
            success = 0;
            break;
        }
        Sleep(10);
    }
    
    if (success) {
        printf("\nResults:\n");
        for (int i = 0; i < count; i++) {
            uint16_t addr = startAddress + (i * 2);
            printf("  %s%d = %u (0x%08X)\n", devName, addr, values[i], values[i]);
        }
        printf("\nBatch read successful!\n");
    } else {
        printf("Batch read failed\n");
    }
    
    free(values);
    wait_for_enter();
}

void test_batch_write_32() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("BATCH WRITE 32-BIT REGISTERS");
    
    printf("\nWritable 32-bit Device Types:\n");
    printf("  1. DD (Double Data)\n");
    printf("  2. DR (Double Register)\n");
    printf("  3. DF (Double File)\n");
    printf("  4. DWM (Double Word Internal)\n");
    printf("  5. DWS (Double Word Step)\n");
    printf("  6. DWT (Double Word Timer)\n");
    printf("  7. DWC (Double Word Counter)\n");
    printf("  8. DRT (Double Retentive Timer)\n");
    printf("  9. DRC (Double Retentive Counter)\n");
    printf(" 10. DWY (Double Word Output)\n");
    
    int devChoice;
    uint16_t startAddress, count;
    const char* devName;
    uint32_t deviceType;
    
    printf("\nSelect device type (1-10): ");
    scanf("%d", &devChoice);
    printf("Enter start address: ");
    scanf("%hu", &startAddress);
    printf("Enter count: ");
    scanf("%hu", &count);
    getchar();
    
    if (count > 16) count = 16;
    
    switch(devChoice) {
        case 1: devName = "DD"; deviceType = 0x4444; break;
        case 2: devName = "DR"; deviceType = 0x4452; break;
        case 3: devName = "DF"; deviceType = 0x4446; break;
        case 4: devName = "DWM"; deviceType = 0x44574D; break;
        case 5: devName = "DWS"; deviceType = 0x445753; break;
        case 6: devName = "DWT"; deviceType = 0x445754; break;
        case 7: devName = "DWC"; deviceType = 0x445743; break;
        case 8: devName = "DRT"; deviceType = 0x445254; break;
        case 9: devName = "DRC"; deviceType = 0x445243; break;
        case 10: devName = "DWY"; deviceType = 0x445759; break;
        default: printf("Invalid choice\n"); return;
    }
    
    printf("\nNOTE: 32-bit registers use 2 consecutive 16-bit registers.\n");
    printf("   Writing addresses will be spaced by 2 to avoid overlap:\n");
    printf("   ");
    for (int i = 0; i < count; i++) {
        printf("%s%d", devName, startAddress + (i * 2));
        if (i < count - 1) printf(", ");
    }
    printf("\n\n");
    
    uint32_t* values = (uint32_t*)malloc(count * sizeof(uint32_t));
    if (!values) {
        printf("Memory allocation failed\n");
        return;
    }
    
    printf("Enter %d values for the above addresses:\n", count);
    for (int i = 0; i < count; i++) {
        uint16_t addr = startAddress + (i * 2);
        printf("  %s%d: ", devName, addr);
        scanf("%u", &values[i]);
    }
    getchar();
    
    int success = 1;
    for (int i = 0; i < count; i++) {
        uint16_t addr = startAddress + (i * 2);
        if (plc_client_write_register_32(g_client, deviceType, addr, values[i]) != 0) {
            printf("Failed to write %s%d\n", devName, addr);
            success = 0;
            break;
        }
        Sleep(50);
    }
    
    if (success) {
        printf("Batch write successful!\n");
        
        Sleep(100);
        printf("\nVerification:\n");
        int allMatch = 1;
        for (int i = 0; i < count; i++) {
            uint16_t addr = startAddress + (i * 2);
            uint32_t readBack;
            if (plc_client_read_register_32(g_client, deviceType, addr, &readBack) == 0) {
                if (readBack == values[i]) {
                    printf("  %s%d = %u (0x%08X) OK\n", devName, addr, readBack, readBack);
                } else {
                    printf("  %s%d = %u (0x%08X) FAIL (Expected %u)\n", devName, addr, readBack, readBack, values[i]);
                    allMatch = 0;
                }
            } else {
                printf("  %s%d = FAILED TO READ\n", devName, addr);
                allMatch = 0;
            }
        }
        if (allMatch) {
            printf("\nALL VALUES MATCH!\n");
        } else {
            printf("\nMISMATCH DETECTED!\n");
        }
    } else {
        printf("Batch write failed\n");
    }
    
    free(values);
    wait_for_enter();
}

// ==================== Extended 32-bit Device Test ====================

void test_extended_32_devices() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("EXTENDED 32-BIT DEVICE TEST");
    
    printf("\nTesting all extended 32-bit devices:\n");
    printf("  1. DWX (Double Word Input) - Read Only\n");
    printf("  2. DWY (Double Word Output)\n");
    printf("  3. DWM (Double Word Internal)\n");
    printf("  4. DWS (Double Word Step)\n");
    printf("  5. DWT (Double Word Timer)\n");
    printf("  6. DWC (Double Word Counter)\n");
    printf("  7. DRT (Double Retentive Timer)\n");
    printf("  8. DRC (Double Retentive Counter)\n");
    
    typedef struct {
        const char* name;
        uint32_t type;
        int writable;
    } DeviceTest;
    
    DeviceTest devices[] = {
        {"DWX", 0x445758, 0},
        {"DWY", 0x445759, 1},
        {"DWM", 0x44574D, 1},
        {"DWS", 0x445753, 1},
        {"DWT", 0x445754, 1},
        {"DWC", 0x445743, 1},
        {"DRT", 0x445254, 1},
        {"DRC", 0x445243, 1}
    };
    
    int deviceChoice;
    uint16_t address;
    uint32_t testValue;
    
    printf("\nSelect device type (1-8): ");
    scanf("%d", &deviceChoice);
    printf("Enter address: ");
    scanf("%hu", &address);
    
    if (deviceChoice < 1 || deviceChoice > 8) {
        printf("Invalid choice\n");
        wait_for_enter();
        return;
    }
    
    DeviceTest* dev = &devices[deviceChoice - 1];
    char addrStr[20];
    sprintf(addrStr, "%s%d", dev->name, address);
    
    printf("\n--- Testing %s ---\n", addrStr);
    
    if (dev->writable) {
        printf("Enter test value (0-4294967295): ");
        scanf("%u", &testValue);
        getchar();
        
        printf("Writing %s = %u (0x%08X)...\n", addrStr, testValue, testValue);
        if (plc_client_write_typed(g_client, addrStr, DATA_TYPE_DWORD, &testValue) == 0) {
            printf("Write successful!\n");
        } else {
            printf("Write failed: %s\n", plc_client_get_last_error_string(g_client));
            wait_for_enter();
            return;
        }
        Sleep(100);
    }
    
    uint32_t readValue;
    if (plc_client_read_typed(g_client, addrStr, DATA_TYPE_DWORD, &readValue) == 0) {
        printf("Read %s = %u (0x%08X)\n", addrStr, readValue, readValue);
        if (dev->writable && readValue == testValue) {
            printf("VERIFICATION PASSED!\n");
        } else if (dev->writable && readValue != testValue) {
            printf("VERIFICATION FAILED! Wrote %u, Read %u\n", testValue, readValue);
        } else {
            printf("Read successful (Read-only device)\n");
        }
    } else {
        printf("Read failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

// ==================== RT/RC Device Test ====================

void test_rt_rc_devices() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("RT/RC DEVICE TEST");
    
    printf("\nTesting Retentive Timer (RT) and Retentive Counter (RC):\n");
    printf("  1. RT (Retentive Timer)\n");
    printf("  2. RC (Retentive Counter)\n");
    
    int choice;
    uint16_t address;
    uint16_t testValue;
    const char* devName;
    
    printf("\nSelect device type (1-2): ");
    scanf("%d", &choice);
    printf("Enter address: ");
    scanf("%hu", &address);
    getchar();
    
    if (choice == 1) {
        devName = "RT";
    } else if (choice == 2) {
        devName = "RC";
    } else {
        printf("Invalid choice\n");
        wait_for_enter();
        return;
    }
    
    char addrStr[20];
    sprintf(addrStr, "%s%d", devName, address);
    
    printf("\n--- Testing %s ---\n", addrStr);
    
    uint32_t currentValue;
    if (plc_client_read_string(g_client, addrStr, &currentValue) == 0) {
        printf("Current %s = %u (0x%04X)\n", addrStr, currentValue, currentValue);
    } else {
        printf("Failed to read %s: %s\n", addrStr, plc_client_get_last_error_string(g_client));
        wait_for_enter();
        return;
    }
    
    printf("Enter new value (0-65535): ");
    scanf("%hu", &testValue);
    getchar();
    
    if (plc_client_write_string(g_client, addrStr, testValue) == 0) {
        printf("%s = %hu written\n", addrStr, testValue);
        Sleep(100);
        
        uint32_t readBack;
        if (plc_client_read_string(g_client, addrStr, &readBack) == 0) {
            if (readBack == testValue) {
                printf("VERIFICATION PASSED! Read back %u\n", readBack);
            } else {
                printf("VERIFICATION FAILED! Wrote %hu, Read %u\n", testValue, readBack);
            }
        }
    } else {
        printf("Write failed: %s\n", plc_client_get_last_error_string(g_client));
    }
    
    wait_for_enter();
}

// ==================== String Address Batch Test ====================

void test_string_address_batch() {
    if (!g_connected) {
        printf("Not connected to PLC\n");
        return;
    }
    
    print_header("STRING ADDRESS BATCH OPERATIONS");
    
    printf("\nBatch read using string addresses:\n");
    printf("  D100, WS100, DD500, RT50, DWM200, DR600\n");
    
    const char* addresses[] = {"D100", "WS100", "DD500", "RT50", "DWM200", "DR600"};
    uint32_t values[6];
    
    if (plc_client_read_multiple_string(g_client, addresses, 6, values) == 0) {
        printf("\nResults:\n");
        for (int i = 0; i < 6; i++) {
            printf("  %s = %u", addresses[i], values[i]);
            if (strlen(addresses[i]) >= 2 && 
                ((addresses[i][0] == 'D' && addresses[i][1] == 'D') ||
                 (addresses[i][0] == 'D' && addresses[i][1] == 'R') ||
                 (addresses[i][0] == 'D' && addresses[i][1] == 'W') ||
                 (addresses[i][0] == 'D' && addresses[i][1] == 'M') ||
                 (addresses[i][0] == 'D' && addresses[i][1] == 'S') ||
                 (addresses[i][0] == 'D' && addresses[i][1] == 'T') ||
                 (addresses[i][0] == 'D' && addresses[i][1] == 'C') ||
                 (addresses[i][0] == 'D' && addresses[i][1] == 'F'))) {
                printf(" (0x%08X)", values[i]);
            } else {
                printf(" (0x%04X)", values[i]);
            }
            printf("\n");
        }
        printf("\nBatch read successful!\n");
    } else {
        printf("Batch read failed: %s\n", plc_client_get_last_error_string(g_client));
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
        printf("  Type (1=16-bit/D, 2=Bit/M, 3=Bit/Y, 4=32-bit/DD, 5=16-bit/WS, 6=16-bit/RT): ");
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
        } else if (type == 4) {
            items[i].deviceType = 0x4444;
            items[i].isBit = 0;
        } else if (type == 5) {
            items[i].deviceType = 0x5753;
            items[i].isBit = 0;
        } else if (type == 6) {
            items[i].deviceType = 0x5254;
            items[i].isBit = 0;
        } else {
            items[i].deviceType = 0x44;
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
            } else if (items[i].deviceType == 0x5753) {
                printf("  Item %d: WS%d = %u (0x%04X)\n", i + 1,
                       items[i].address, results[i].value, results[i].value);
            } else if (items[i].deviceType == 0x5254) {
                printf("  Item %d: RT%d = %u (0x%04X)\n", i + 1,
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
        printf("  Type (1=16-bit/D, 2=Bit/M, 3=Bit/Y, 4=32-bit/DD, 5=16-bit/WS, 6=16-bit/RT): ");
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
        } else if (type == 4) {
            items[i].deviceType = 0x4444;
            items[i].isBit = 0;
            printf("  Value (0-4294967295): ");
            scanf("%u", &items[i].value);
        } else if (type == 5) {
            items[i].deviceType = 0x5753;
            items[i].isBit = 0;
            printf("  Value (0-65535): ");
            scanf("%u", &items[i].value);
        } else if (type == 6) {
            items[i].deviceType = 0x5254;
            items[i].isBit = 0;
            printf("  Value (0-65535): ");
            scanf("%u", &items[i].value);
        } else {
            items[i].deviceType = 0x44;
            items[i].isBit = 0;
            items[i].value = 0;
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
    printf("|  |                                   |  5. Batch Read 16-bit             | |\n");
    printf("|  |-----------------------------------|  6. Batch Write 16-bit            | |\n");
    printf("|  |        32-BIT REGISTERS           |                                   | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |  7. Read 32-bit Register          |            FLOAT OPERATIONS       | |\n");
    printf("|  |  8. Write 32-bit Register         |-----------------------------------| |\n");
    printf("|  |  9. Batch Read 32-bit             | 11. Read Float (IEEE 754)         | |\n");
    printf("|  | 10. Batch Write 32-bit            | 12. Write Float (IEEE 754)        | |\n");
    printf("|  |                                   |                                   | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |        DISCRETE OPS               |           PLC CONTROL             | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  | 13. Read Discrete                 | 17. Get System Status             | |\n");
    printf("|  | 14. Write Discrete                | 18. RUN/STOP Control (CAUTION)    | |\n");
    printf("|  | 15. Batch Discrete (Y0-Y7)        | 19. Single Discrete Control       | |\n");
    printf("|  | 16. Enable/Disable Status         |                                   | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  |       RANDOM ACCESS               |           DIAGNOSTICS             | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|  | 20. Random Mixed Read             | 23. Loopback Test                 | |\n");
    printf("|  | 21. Random Mixed Write            | 24. Extended 32-bit Device Test   | |\n");
    printf("|  | 22. String Address Batch          | 25. RT/RC Device Test             | |\n");
    printf("|  |-----------------------------------|-----------------------------------| |\n");
    printf("|                                                                            |\n");
    printf("|                              26. Comprehensive Test Suite                  |\n");
    printf("|                                                                            |\n");
    printf("|                                   0. Exit                                  |\n");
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
    printf("Test will use addresses: D100, DD500, Y0, M100, WS100, RT50, DWM200, DRT10\n");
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
    
    printf("Test 1: Write/Read D100\n");
    uint16_t test16 = 12345;
    if (plc_client_write_register_ex(g_client, 0x44, 100, test16) == 0) {
        Sleep(100);
        uint16_t read16;
        if (plc_client_read_register_ex(g_client, 0x44, 100, &read16) == 0) {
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
    
    printf("\nTest 4: Write/Read DD500\n");
    uint32_t test32 = 0x12345678;
    char addr32[20] = "DD500";
    if (plc_client_write_typed(g_client, addr32, DATA_TYPE_DWORD, &test32) == 0) {
        Sleep(100);
        uint32_t read32;
        if (plc_client_read_typed(g_client, addr32, DATA_TYPE_DWORD, &read32) == 0) {
            if (read32 == test32) {
                printf("  PASSED (DD500 = 0x%08X)\n", read32);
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
    
    printf("\nTest 6: Write/Read Float on DD600\n");
    float testFloat = 123.456f;
    char addrFloat[20] = "DD600";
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
    
    printf("\nTest 8: Batch Read 16-bit D200-D204\n");
    uint16_t batchValues[5];
    if (plc_client_read_registers_ex(g_client, 0x44, 200, 5, batchValues) == 0) {
        printf("  D200-D204: ");
        for (int i = 0; i < 5; i++) {
            printf("%d ", batchValues[i]);
        }
        printf("\n");
        passed++;
    } else {
        printf("  FAILED (Batch read error)\n");
        failed++;
    }
    
    printf("\nTest 9: Batch Write 32-bit DD800-DD802-DD804\n");
    uint32_t write32[3] = {0x11111111, 0x22222222, 0x33333333};
    uint32_t read32back[3];
    int batchPassed = 1;

    for (int i = 0; i < 3; i++) {
        uint16_t addr = 800 + (i * 2);
        char addrStr[20];
        sprintf(addrStr, "DD%d", addr);
        if (plc_client_write_typed(g_client, addrStr, DATA_TYPE_DWORD, &write32[i]) != 0) {
            batchPassed = 0;
            printf("  FAILED (Write error at %s)\n", addrStr);
            break;
        }
    }

    if (batchPassed) {
        Sleep(100);
        for (int i = 0; i < 3; i++) {
            uint16_t addr = 800 + (i * 2);
            char addrStr[20];
            sprintf(addrStr, "DD%d", addr);
            if (plc_client_read_typed(g_client, addrStr, DATA_TYPE_DWORD, &read32back[i]) != 0) {
                batchPassed = 0;
                printf("  FAILED (Read error at %s)\n", addrStr);
                break;
            }
        }
        
        if (batchPassed) {
            int allMatch = 1;
            for (int i = 0; i < 3; i++) {
                uint16_t addr = 800 + (i * 2);
                if (read32back[i] != write32[i]) {
                    allMatch = 0;
                    printf("  DD%d: Expected 0x%08X, Got 0x%08X \n", addr, write32[i], read32back[i]);
                } else {
                    printf("  DD%d = 0x%08X \n", addr, read32back[i]);
                }
            }
            if (allMatch) {
                printf("  PASSED (DD800, DD802, DD804 all match)\n");
                passed++;
            } else {
                printf("  FAILED (Values don't match)\n");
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
        if (scanf("%d", &choice) != 1) {
            int c; while ((c = getchar()) != '\n' && c != EOF) {}
            choice = -1;
        } else {
            int c; while ((c = getchar()) != '\n' && c != EOF) {}
        }
        
        switch(choice) {
            case 1: connect_to_plc(); break;
            case 2: disconnect_from_plc(); break;
            case 3: test_read_register_16(); break;
            case 4: test_write_register_16(); break;
            case 5: test_batch_read_16(); break;
            case 6: test_batch_write_16(); break;
            case 7: test_read_register_32(); break;
            case 8: test_write_register_32(); break;
            case 9: test_batch_read_32(); break;
            case 10: test_batch_write_32(); break;
            case 11: test_read_float(); break;
            case 12: test_write_float(); break;
            case 13: test_read_discrete(); break;
            case 14: test_write_discrete(); break;
            case 15: test_batch_discrete(); break;
            case 16: test_enable_status(); break;
            case 17: test_system_status(); break;
            case 18: test_run_stop(); break;
            case 19: test_single_discrete_control(); break;
            case 20: test_random_read(); break;
            case 21: test_random_write(); break;
            case 22: test_string_address_batch(); break;
            case 23: test_loopback(); break;
            case 24: test_extended_32_devices(); break;
            case 25: test_rt_rc_devices(); break;
            case 26: run_comprehensive_test(); break;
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