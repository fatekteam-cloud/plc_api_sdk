#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "plc_client.h"

static void usage(const char* prog) {
    printf("Usage:\n");
    printf("  %s eth <ip> <port> <station> <start> <count>\n", prog);
    printf("  %s serial <COMx> <baud> <databits> <stopbits> <parity> <station> <start> <count>\n",
           prog);
}

static void print_bits(const char* label, const uint8_t* bits, int n) {
    printf("  %-22s ", label);
    for (int i = 0; i < n; i++) printf("%d", bits[i] ? 1 : 0);
    printf("\n");
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(argv[0]); return 1; }

    int          useSerial = 0;
    const char*  ip        = "192.168.1.100";
    int          port      = 500;
    const char*  comPort   = "COM1";
    int          baud      = 9600;
    int          dataBits  = 7;
    int          stopBits  = 1;
    char         parity    = 'E';
    int          station   = 1;
    const char*  start     = "Y0000";
    int          count     = 8;

    if (strcmp(argv[1], "eth") == 0) {
        useSerial = 0;
        if (argc > 2) ip       = argv[2];
        if (argc > 3) port     = atoi(argv[3]);
        if (argc > 4) station  = atoi(argv[4]);
        if (argc > 5) start    = argv[5];
        if (argc > 6) count    = atoi(argv[6]);
    } else if (strcmp(argv[1], "serial") == 0) {
        useSerial = 1;
        if (argc > 2) comPort  = argv[2];
        if (argc > 3) baud     = atoi(argv[3]);
        if (argc > 4) dataBits = atoi(argv[4]);
        if (argc > 5) stopBits = atoi(argv[5]);
        if (argc > 6 && argv[6][0]) parity = argv[6][0];
        if (argc > 7) station  = atoi(argv[7]);
        if (argc > 8) start    = argv[8];
        if (argc > 9) count    = atoi(argv[9]);
    } else { usage(argv[0]); return 1; }

    if (count <= 0 || count > 256) {
        fprintf(stderr, "Count must be between 1 and 256\n");
        return 1;
    }

    printf("==========================================================\n");
    printf("  FATEK ASCII Protocol - Discrete I/O (C)\n");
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
    printf("  Start:     %s\n", start);
    printf("  Count:     %d\n", count);
    printf("----------------------------------------------------------\n");

    PlcClient* client = plc_client_create();
    if (!client) { fprintf(stderr, "Failed to create PLC client\n"); return 1; }

    #if FATEK_HAS_BOTH_PROTOCOLS
    plc_client_set_protocol(client, PROTOCOL_ASCII);
    printf("  Protocol: %s\n", plc_client_protocol_name(PROTOCOL_ASCII));
    #else
        printf("  Protocol: ASCII (FBs Series)\n");
    #endif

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

    if (plc_client_connect_ex(client, &params) != 0) {
        fprintf(stderr, "Connection failed: %s\n",
                plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    printf("  Connected.\n");
    printf("----------------------------------------------------------\n");

    /* Parse prefix + numeric part from "Y0000" style string. */
    size_t plen = 0;
    while (start[plen] && !isdigit((unsigned char)start[plen])) plen++;

    static char pbuf[8];
    size_t copy = plen < sizeof(pbuf) - 1 ? plen : sizeof(pbuf) - 1;
    memcpy(pbuf, start, copy);
    pbuf[copy] = '\0';

    int addrNum = atoi(start + plen);

    uint8_t deviceType = 0;
    if      (strcmp(pbuf, "X") == 0) deviceType = 0x58;
    else if (strcmp(pbuf, "Y") == 0) deviceType = 0x59;
    else if (strcmp(pbuf, "M") == 0) deviceType = 0x4D;
    else if (strcmp(pbuf, "S") == 0) deviceType = 0x53;
    else if (strcmp(pbuf, "T") == 0) deviceType = 0x54;
    else if (strcmp(pbuf, "C") == 0) deviceType = 0x43;
    else {
        fprintf(stderr, "Unsupported bit device prefix: %s\n", pbuf);
        plc_client_disconnect(client);
        plc_client_destroy(client);
        return 1;
    }

    uint8_t* bits = (uint8_t*)malloc(count);
    if (!bits) { fprintf(stderr, "OOM\n"); plc_client_disconnect(client); plc_client_destroy(client); return 1; }

    int rc = plc_client_read_discrete_batch(client, deviceType,
                                            (uint16_t)addrNum,
                                            (uint16_t)count, bits);
    if (rc != 0) {
        fprintf(stderr, "  Read FAILED: %s\n",
                plc_client_get_last_error_string(client));
        free(bits);
        plc_client_disconnect(client);
        plc_client_destroy(client);
        return 1;
    }
    printf("  Before write:\n");
    print_bits("Current state:", bits, count);

    /* Alternating pattern */
    for (int i = 0; i < count; i++) bits[i] = (uint8_t)(i & 1);
    printf("  Writing alternating pattern (0101...)...\n");
    rc = plc_client_write_discrete_batch(client, deviceType,
                                         (uint16_t)addrNum,
                                         (uint16_t)count, bits);
    if (rc != 0) {
        fprintf(stderr, "  Write FAILED: %s\n",
                plc_client_get_last_error_string(client));
        free(bits);
        plc_client_disconnect(client);
        plc_client_destroy(client);
        return 1;
    }

    uint8_t* verify = (uint8_t*)malloc(count);
    if (!verify) { fprintf(stderr, "OOM\n"); free(bits); plc_client_disconnect(client); plc_client_destroy(client); return 1; }

    rc = plc_client_read_discrete_batch(client, deviceType,
                                        (uint16_t)addrNum,
                                        (uint16_t)count, verify);
    if (rc != 0) {
        fprintf(stderr, "  Read-back FAILED: %s\n",
                plc_client_get_last_error_string(client));
        free(bits); free(verify);
        plc_client_disconnect(client);
        plc_client_destroy(client);
        return 1;
    }

    printf("  After write:\n");
    print_bits("Read-back state:", verify, count);

    int match = (memcmp(bits, verify, count) == 0);
    printf("  Verify: %s\n", match ? "OK" : "MISMATCH");

    free(bits); free(verify);
    plc_client_disconnect(client);
    plc_client_destroy(client);
    printf("==========================================================\n");
    return (rc == 0 && match) ? 0 : 1;
}