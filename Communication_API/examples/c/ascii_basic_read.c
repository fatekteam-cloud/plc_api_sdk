
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plc_client.h"

static void usage(const char* prog) {
    printf("Usage:\n");
    printf("  %s eth <ip> <port> <station> <address>\n", prog);
    printf("  %s serial <COMx> <baud> <databits> <stopbits> <parity> <station> <address>\n",
           prog);
    printf("\n");
    printf("Examples:\n");
    printf("  %s eth 192.168.1.100 500 1 D00000\n", prog);
    printf("  %s serial COM7 9600 7 1 E 1 D00000\n", prog);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        usage(argv[0]);
        return 1;
    }

    int          useSerial = 0;
    const char*  ip        = "192.168.1.100";
    int          port      = 500;
    const char*  comPort   = "COM1";
    int          baud      = 9600;
    int          dataBits  = 7;
    int          stopBits  = 1;
    char         parity    = 'E';
    int          station   = 1;
    const char*  address   = "D00000";

    if (strcmp(argv[1], "eth") == 0) {
        useSerial = 0;
        if (argc > 2) ip        = argv[2];
        if (argc > 3) port      = atoi(argv[3]);
        if (argc > 4) station   = atoi(argv[4]);
        if (argc > 5) address   = argv[5];
    } else if (strcmp(argv[1], "serial") == 0) {
        useSerial = 1;
        if (argc > 2) comPort   = argv[2];
        if (argc > 3) baud      = atoi(argv[3]);
        if (argc > 4) dataBits  = atoi(argv[4]);
        if (argc > 5) stopBits  = atoi(argv[5]);
        if (argc > 6 && argv[6][0]) parity = argv[6][0];
        if (argc > 7) station   = atoi(argv[7]);
        if (argc > 8) address   = argv[8];
    } else {
        usage(argv[0]);
        return 1;
    }

    printf("==========================================================\n");
    printf("  FATEK ASCII Protocol - Basic Read (C)\n");
    printf("==========================================================\n");
    if (useSerial) {
        printf("  Transport: Serial\n");
        printf("  Port:      %s (%d %d%c%d)\n",
               comPort, baud, dataBits, parity, stopBits);
    } else {
        printf("  Transport: Ethernet\n");
        printf("  Target:    %s:%d\n", ip, port);
    }
    printf("  Station:   %d\n", station);
    printf("  Address:   %s\n", address);
    printf("----------------------------------------------------------\n");

    PlcClient* client = plc_client_create();
    if (!client) {
        fprintf(stderr, "Failed to create PLC client\n");
        return 1;
    }
    /* ---- Select ASCII protocol (COMBINED builds only) ---- */
    #if FATEK_HAS_BOTH_PROTOCOLS
        if (plc_client_set_protocol(client, PROTOCOL_ASCII) != 0) {
            fprintf(stderr, "Failed to set ASCII protocol\n");
            plc_client_destroy(client);
            return 1;
        }
        printf("  Protocol: %s\n", plc_client_protocol_name(PROTOCOL_ASCII));
    #else
        printf("  Protocol: ASCII (FBs Series)\n");
    #endif

        /* ---- Build connection parameters ---- */
        ExtendedConnectionParams params;
        memset(&params, 0, sizeof(params));
        params.timeoutMs  = 2000;
        params.retryCount = 3;
        params.stationId  = (uint8_t)station;
    #if FATEK_HAS_BOTH_PROTOCOLS
        params.protocol   = PROTOCOL_ASCII;
    #endif

    if (useSerial) {
        params.type = CONNECTION_SERIAL;
        strncpy(params.connection.serial.portName, comPort, 15);
        params.connection.serial.portName[15] = '\0';
        params.connection.serial.baudRate = baud;
        params.connection.serial.dataBits = dataBits;
        params.connection.serial.stopBits = stopBits;
        params.connection.serial.parity   = parity;
    } else {
        params.type = CONNECTION_ETHERNET;
        params.connection.ethernet.ipAddress = (char*)ip;
        params.connection.ethernet.port      = port;
    }

    /* ---- Connect ---- */
    if (plc_client_connect_ex(client, &params) != 0) {
        fprintf(stderr, "Connection failed: %s\n",
                plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    printf("  Connected.\n");
    printf("----------------------------------------------------------\n");

    /* ---- Read ---- */
    uint32_t value = 0;
    int rc = plc_client_read_string(client, address, &value);
    if (rc == 0) {
        printf("  Read OK: %s = 0x%08X (%u)\n", address, value, value);
    } else {
        printf("  Read FAILED: %s\n",
               plc_client_get_last_error_string(client));
    }

    plc_client_disconnect(client);
    plc_client_destroy(client);
    printf("==========================================================\n");
    return (rc == 0) ? 0 : 1;
}