#include <stdio.h>
#include <windows.h>
#include "plc_client.h"

void print_menu() {
    printf("\n");
    printf("---------------------------------------------------\n");
    printf("|           Enable/Disable Control Menu           │\n");
    printf("|-------------------------------------------------|\n");
    printf("│  1. Read Enable Status (Y0-Y7)                  │\n");
    printf("|  2. Read Actual Output Status (Y0-Y7)           |\n");
    printf("|  3. ENABLE Y0                                   |\n");
    printf("|  4. DISABLE Y0                                  |\n");
    printf("|  5. SET Y0 ON (Write 1)                         |\n");
    printf("|  6. SET Y0 OFF (Write 0)                        |\n");
    printf("|  7. ENABLE ALL Y0-Y7                            |\n");
    printf("|  8. DISABLE ALL Y0-Y7                           |\n");
    printf("|  9. Toggle Y0 (SET/RESET)                       |\n");
    printf("|  0. Exit                                        |\n");
    printf("---------------------------------------------------\n");
    printf("Enter choice: ");
}

void read_enable_status(PlcClient* client) {
    uint8_t enabled[8];
    printf("\n--- Reading Enable Status (Y0-Y7) ---\n");
    if (plc_client_read_enable_status(client, 0x59, 0, 8, enabled) == 0) {
        for (int i = 0; i < 8; i++) {
            printf("  Y%d: %s\n", i, enabled[i] ? "ENABLED" : "DISABLED");
        }
    } else {
        printf("Failed: %s\n", plc_client_get_last_error_string(client));
    }
}

void read_output_status(PlcClient* client) {
    uint8_t values[8];
    printf("\n--- Reading Output Status (Y0-Y7) ---\n");
    if (plc_client_read_discrete_batch(client, 0x59, 0, 8, values) == 0) {
        printf("  Y0-Y7: ");
        for (int i = 0; i < 8; i++) {
            printf("%d", values[i]);
        }
        printf("\n");
    } else {
        printf("Failed: %s\n", plc_client_get_last_error_string(client));
    }
}

int main() {
    printf("========================================\n");
    printf("  Enable/Disable Interactive Tester\n");
    printf("========================================\n");
    
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }
    
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    printf("Connecting to %s:%d...\n", params.ipAddress, params.port);
    
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    
    printf("Connected to PLC!\n");
    printf("\nNow you can control enable/disable status in real-time.\n");
    printf("Watch the PLC output LEDs to see the effect!\n");
    
    int choice;
    do {
        print_menu();
        scanf("%d", &choice);
        
        switch(choice) {
            case 1:
                read_enable_status(client);
                break;
                
            case 2:
                read_output_status(client);
                break;
                
            case 3:
                printf("\nEnabling Y0...\n");
                if (plc_client_control_discrete(client, 0x59, 0, DISCRETE_ENABLE) == 0) {
                    printf(" Y0 ENABLED\n");
                } else {
                    printf(" Failed: %s\n", plc_client_get_last_error_string(client));
                }
                break;
                
            case 4:
                printf("\nDisabling Y0...\n");
                if (plc_client_control_discrete(client, 0x59, 0, DISCRETE_DISABLE) == 0) {
                    printf(" Y0 DISABLED\n");
                } else {
                    printf(" Failed: %s\n", plc_client_get_last_error_string(client));
                }
                break;
                
            case 5:
                printf("\nSetting Y0 = ON...\n");
                if (plc_client_write_discrete_single(client, 0x59, 0, 1) == 0) {
                    printf(" Y0 = ON\n");
                } else {
                    printf(" Failed: %s\n", plc_client_get_last_error_string(client));
                }
                break;
                
            case 6:
                printf("\nSetting Y0 = OFF...\n");
                if (plc_client_write_discrete_single(client, 0x59, 0, 0) == 0) {
                    printf(" Y0 = OFF\n");
                } else {
                    printf(" Failed: %s\n", plc_client_get_last_error_string(client));
                }
                break;
                
            case 7:
                printf("\nEnabling ALL Y0-Y7...\n");
                for (int i = 0; i < 8; i++) {
                    plc_client_control_discrete(client, 0x59, i, DISCRETE_ENABLE);
                    Sleep(50);
                }
                printf(" All Y0-Y7 ENABLED\n");
                break;
                
            case 8:
                printf("\nDisabling ALL Y0-Y7...\n");
                for (int i = 0; i < 8; i++) {
                    plc_client_control_discrete(client, 0x59, i, DISCRETE_DISABLE);
                    Sleep(50);
                }
                printf(" All Y0-Y7 DISABLED\n");
                break;
                
            case 9:
                printf("\nToggling Y0...\n");
                if (plc_client_control_discrete(client, 0x59, 0, DISCRETE_SET) == 0) {
                    printf("Y0 SET (toggled)\n");
                } else {
                    printf("Failed: %s\n", plc_client_get_last_error_string(client));
                }
                break;
                
            case 0:
                printf("\nExiting...\n");
                break;
                
            default:
                printf("\nInvalid choice. Please try again.\n");
        }
        
        if (choice != 0) {
            printf("\nPress Enter to continue...");
            getchar();
            getchar(); // Clear input buffer
        }
        
    } while (choice != 0);
    
    plc_client_disconnect(client);
    plc_client_destroy(client);
    
    return 0;
}