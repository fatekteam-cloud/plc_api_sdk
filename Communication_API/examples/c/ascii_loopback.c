#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plc_client.h"

static void usage(const char* prog) {
    printf("Usage:\n");
    printf("  %s eth <ip> <port> <station> <string>\n", prog);
    printf("  %s serial <COMx> <baud> <databits> <stopbits> <parity> <station> <string>\n",
           prog);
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
    const char*  testStr   = "ABCDEFG";

    if (strcmp(argv[1], "eth") == 0) {
        useSerial = 0;
        if (argc > 2) ip       = argv[2];
        if (argc > 3) port     = atoi(argv[3]);
        if (argc > 4) station  = atoi(argv[4]);
        if (argc > 5) testStr  = argv[5];
    } else if (strcmp(argv[1], "serial") == 0) {
        useSerial = 1;
        if (argc > 2) comPort  = argv[2];
        if (argc > 3) baud     = atoi(argv[3]);
        if (argc > 4) dataBits = atoi(argv[4]);
        if (argc > 5) stopBits = atoi(argv[5]);
        if (argc > 6 && argv[6][0]) parity = argv[6][0];
        if (argc > 7) station  = atoi(argv[7]);
        if (argc > 8) testStr  = argv[8];
    } else { usage(argv[0]); return 1; }

    size_t testLen = strlen(testStr);
    if (testLen == 0 || testLen > 256) {
        fprintf(stderr, "Test string length must be 1..256\n");
        return 1;
    }

    printf("==========================================================\n");
    printf("  FATEK ASCII Protocol - Loopback Test (C)\n");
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
    printf("  Send:      \"%s\" (%zu bytes)\n", testStr, testLen);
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

    uint8_t echoBuf[512] = {0};
    size_t  echoLen = 0;

    int rc = plc_client_loopback_test(client,
                                       (const uint8_t*)testStr, testLen,
                                       echoBuf, &echoLen);
    if (rc != 0) {
        fprintf(stderr, "  Loopback FAILED: %s\n",
                plc_client_get_last_error_string(client));
        plc_client_disconnect(client);
        plc_client_destroy(client);
        return 1;
    }

    echoBuf[echoLen] = '\0';

    printf("  Echo:      \"%s\" (%zu bytes)\n", (char*)echoBuf, echoLen);
    int match = (echoLen == testLen) &&
                (memcmp(echoBuf, testStr, testLen) == 0);
    printf("  Verify:    %s\n", match ? "OK (echo matches)" : "MISMATCH");

    plc_client_disconnect(client);
    plc_client_destroy(client);
    printf("==========================================================\n");
    return match ? 0 : 1;
}