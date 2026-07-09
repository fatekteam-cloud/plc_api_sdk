#include "plc_client.h"
#include "tcp_transport.h"
#include "serial_transport.h"
#include "address_parser.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

struct PlcClient {
    TcpConnection conn;
    SerialConnection serial;
    ExtendedConnectionParams params;
    int lastError;
    char errorString[256];
    int isConnected;
    int isSerial;
    CRITICAL_SECTION mutex;

    // Callbacks
    ConnectionCallback connectionCallback;
    ErrorCallback errorCallback;
    void* callbackUserData;
};

// ==================== Helper: Get TYPE bytes for any device ====================
// Returns number of TYPE bytes (1, 2, or 3), or -1 on error
static int get_device_type_bytes(uint32_t deviceType, uint8_t* typeBytes) {
    switch (deviceType) {
        // 1-byte types
        case 0x58: case 0x59: case 0x4D: case 0x53: case 0x54: case 0x43:  // X,Y,M,S,T,C
        case 0x44: case 0x52: case 0x46:                                   // D,R,F
            typeBytes[0] = deviceType & 0xFF;
            return 1;
        
        // 2-byte types
        case 0x5758: case 0x5759: case 0x574D:  // WX, WY, WM
        case 0x5753: case 0x5754: case 0x5743:  // WS, WT, WC
        case 0x5254: case 0x5243:              // RT, RC
        case 0x4444: case 0x4452: case 0x4446:  // DD, DR, DF
            typeBytes[0] = (deviceType >> 8) & 0xFF;
            typeBytes[1] = deviceType & 0xFF;
            return 2;
        
        // 3-byte types
        case 0x445758: case 0x445759: case 0x44574D:  // DWX, DWY, DWM
        case 0x445753: case 0x445754: case 0x445743:  // DWS, DWT, DWC
        case 0x445254: case 0x445243:                // DRT, DRC
            typeBytes[0] = (deviceType >> 16) & 0xFF;
            typeBytes[1] = (deviceType >> 8) & 0xFF;
            typeBytes[2] = deviceType & 0xFF;
            return 3;
        
        default:
            return -1;  // Unknown device type
    }
}

// ==================== Helper: Get data size for random access ====================
static int get_device_data_size(uint32_t deviceType, uint8_t isBit) {
    if (isBit) return 1;
    
    switch (deviceType) {
        case 0x4444: case 0x4452: case 0x4446:     // DD, DR, DF
        case 0x445758: case 0x445759: case 0x44574D: // DWX, DWY, DWM
        case 0x445753: case 0x445754: case 0x445743: // DWS, DWT, DWC
        case 0x445254: case 0x445243:               // DRT, DRC
            return 4;
        
        case 0x44: case 0x52: case 0x46:           // D, R, F
        case 0x5758: case 0x5759: case 0x574D:     // WX, WY, WM
        case 0x5753: case 0x5754: case 0x5743:     // WS, WT, WC
        case 0x5254: case 0x5243:                  // RT, RC
            return 2;
        
        default:
            return -1;
    }
}

// ==================== Transport Layer ====================

static int transport_send(PlcClient* client, const uint8_t* data, size_t len) {
    if (client->isSerial) {
        return serial_send(&client->serial, data, len);
    } else {
        return tcp_send(&client->conn, data, len);
    }
}

static int transport_receive(PlcClient* client, uint8_t* buffer, size_t bufferSize, size_t* received) {
    if (client->isSerial) {
        return serial_receive(&client->serial, buffer, bufferSize, received);
    } else {
        return tcp_receive(&client->conn, buffer, bufferSize, received);
    }
}

// ==================== Internal _nolock functions (for re-entrancy) ====================

// FIXED: 32-bit read - LOW word first, HIGH word second (Little-Endian)
static int plc_client_read_register_32_nolock(PlcClient* client, uint32_t deviceType,
                                                uint16_t address, uint32_t* value) {
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        return -1;
    }
    
    size_t payloadLen = 1 + typeLen + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;
    
    payload[0] = 0x02;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_REGISTER, 
                                      payload, payloadLen, &frame);
    free(payload);
    if (frameLen < 0) return -1;
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        return -1;
    }
    free(frame);
    
    uint8_t response[1024];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) return -1;
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) return -1;
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        return -1;
    }
    
    if (dataLen >= 4) {
        // FIXED: LOW word first, HIGH word second (Little-Endian)
        uint16_t lowWord = (data[0] << 8) | data[1];   // First 2 bytes = LOW
        uint16_t highWord = (data[2] << 8) | data[3];  // Next 2 bytes = HIGH
        *value = ((uint32_t)highWord << 16) | lowWord;
    }
    
    if (data) free(data);
    return 0;
}

// FIXED: 32-bit write - LOW word first, HIGH word second (Little-Endian)
static int plc_client_write_register_32_nolock(PlcClient* client, uint32_t deviceType,
                                                 uint16_t address, uint32_t value) {
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        return -1;
    }
    
    uint16_t lowWord = value & 0xFFFF;           // LOW word
    uint16_t highWord = (value >> 16) & 0xFFFF;  // HIGH word
    
    size_t payloadLen = 1 + typeLen + 2 + 4;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;
    
    payload[0] = 0x02;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;
    
    // FIXED: Send LOW word first, then HIGH word (Little-Endian)
    payload[1 + typeLen + 2] = (lowWord >> 8) & 0xFF;
    payload[1 + typeLen + 3] = lowWord & 0xFF;
    payload[1 + typeLen + 4] = (highWord >> 8) & 0xFF;
    payload[1 + typeLen + 5] = highWord & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_WRITE_REGISTER, 
                                      payload, payloadLen, &frame);
    free(payload);
    if (frameLen < 0) return -1;
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        return -1;
    }
    free(frame);
    
    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) return -1;
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) return -1;
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        return -1;
    }
    
    if (data) free(data);
    return 0;
}

static int plc_client_read_register_ex_nolock(PlcClient* client, uint32_t deviceType,
                                               uint16_t address, uint16_t* value) {
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        return -1;
    }
    
    size_t payloadLen = 1 + typeLen + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;
    
    payload[0] = 0x01;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_REGISTER, 
                                      payload, payloadLen, &frame);
    free(payload);
    if (frameLen < 0) return -1;
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        return -1;
    }
    free(frame);
    
    uint8_t response[1024];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) return -1;
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) return -1;
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        return -1;
    }
    
    if (dataLen >= 2) {
        *value = (data[0] << 8) | data[1];
    }
    
    if (data) free(data);
    return 0;
}

static int plc_client_write_register_ex_nolock(PlcClient* client, uint32_t deviceType,
                                                uint16_t address, uint16_t value) {
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        return -1;
    }
    
    size_t payloadLen = 1 + typeLen + 2 + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;
    
    payload[0] = 0x01;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;
    payload[1 + typeLen + 2] = (value >> 8) & 0xFF;
    payload[1 + typeLen + 3] = value & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_WRITE_REGISTER, 
                                      payload, payloadLen, &frame);
    free(payload);
    if (frameLen < 0) return -1;
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        return -1;
    }
    free(frame);
    
    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) return -1;
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) return -1;
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        return -1;
    }
    
    if (data) free(data);
    return 0;
}

// ==================== Client Lifecycle ====================

PlcClient* plc_client_create(void) {
    PlcClient* client = (PlcClient*)calloc(1, sizeof(PlcClient));
    if (client) {
        InitializeCriticalSection(&client->mutex);
        client->conn.sock = INVALID_SOCKET_VAL;
#ifdef _WIN32
        client->serial.handle = INVALID_HANDLE_VALUE;
#else
        client->serial.fd = -1;
#endif
        client->params.type = CONNECTION_ETHERNET;
        client->isSerial = 0;
    }
    return client;
}

void plc_client_destroy(PlcClient* client) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        plc_client_disconnect(client);
        LeaveCriticalSection(&client->mutex);
        DeleteCriticalSection(&client->mutex);
        free(client);
    }
}

int plc_client_connect(PlcClient* client, const ConnectionParams* params) {
    if (!client || !params) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    client->params.type = CONNECTION_ETHERNET;
    client->params.timeoutMs = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId = params->stationId;
    
    if (params->ipAddress) {
        client->params.connection.ethernet.ipAddress = strdup(params->ipAddress);
    }
    client->params.connection.ethernet.port = params->port;
    
    int result = tcp_connect(&client->conn, params->ipAddress, 
                              params->port, params->timeoutMs);
    if (result == 0) {
        client->isConnected = 1;
        client->isSerial = 0;
        client->lastError = 0;
        
        if (client->connectionCallback) {
            client->connectionCallback(1, "Connected successfully", 
                                        client->callbackUserData);
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }
    
    client->lastError = -1;
    strcpy(client->errorString, "Connection failed");
    
    if (client->connectionCallback) {
        client->connectionCallback(0, "Connection failed", 
                                    client->callbackUserData);
    }
    LeaveCriticalSection(&client->mutex);
    return -1;
}

int plc_client_connect_ex(PlcClient* client, const ExtendedConnectionParams* params) {
    if (!client || !params) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    client->params.type = params->type;
    client->params.timeoutMs = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId = params->stationId;
    
    int result = -1;
    
    if (params->type == CONNECTION_ETHERNET) {
        client->isSerial = 0;
        if (params->connection.ethernet.ipAddress) {
            client->params.connection.ethernet.ipAddress = strdup(params->connection.ethernet.ipAddress);
        }
        client->params.connection.ethernet.port = params->connection.ethernet.port;
        
        result = tcp_connect(&client->conn, 
                              params->connection.ethernet.ipAddress, 
                              params->connection.ethernet.port, 
                              params->timeoutMs);
    } 
    else if (params->type == CONNECTION_SERIAL || params->type == CONNECTION_USB) {
        client->isSerial = 1;
        memcpy(&client->params.connection.serial, &params->connection.serial, sizeof(SerialParams));
        
        result = serial_open(&client->serial, 
                     params->connection.serial.portName,
                     params->connection.serial.baudRate,
                     params->connection.serial.dataBits,
                     params->connection.serial.stopBits,
                     params->connection.serial.parity);
    }
    
    if (result == 0) {
        client->isConnected = 1;
        client->lastError = 0;
        
        if (client->connectionCallback) {
            client->connectionCallback(1, "Connected successfully", 
                                        client->callbackUserData);
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }
    
    client->lastError = -1;
    strcpy(client->errorString, "Connection failed");
    
    if (client->connectionCallback) {
        client->connectionCallback(0, "Connection failed", 
                                    client->callbackUserData);
    }
    LeaveCriticalSection(&client->mutex);
    return -1;
}

void plc_client_disconnect(PlcClient* client) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        if (client->isSerial) {
            serial_close(&client->serial);
        } else {
            tcp_disconnect(&client->conn);
        }
        client->isConnected = 0;
        
        if (client->connectionCallback) {
            client->connectionCallback(0, "Disconnected", 
                                        client->callbackUserData);
        }
        
        if (!client->isSerial && client->params.type == CONNECTION_ETHERNET && 
            client->params.connection.ethernet.ipAddress) {
            free(client->params.connection.ethernet.ipAddress);
            client->params.connection.ethernet.ipAddress = NULL;
        }
        LeaveCriticalSection(&client->mutex);
    }
}

int plc_client_is_connected(PlcClient* client) {
    if (!client) return 0;
    EnterCriticalSection(&client->mutex);
    int result;
    if (client->isSerial) {
        result = client->isConnected && serial_is_open(&client->serial);
    } else {
        result = client->isConnected && tcp_is_connected(&client->conn);
    }
    LeaveCriticalSection(&client->mutex);
    return result;
}

// ==================== Extended Register Operations (16-bit) ====================

int plc_client_read_register_ex(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint16_t* value) {
    if (!client || !value) return -1;

    // Guard against 32-bit types
    if (get_device_data_size(deviceType, 0) == 4) {
        client->lastError = -1;
        strcpy(client->errorString, "32-bit device type requires read_register_32");
        return -1;
    }
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = plc_client_read_register_ex_nolock(client, deviceType, address, value);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_register_ex(PlcClient* client, uint32_t deviceType,
                                  uint16_t address, uint16_t value) {
    if (!client) return -1;

    // Guard against 32-bit types
    if (get_device_data_size(deviceType, 0) == 4) {
        client->lastError = -1;
        strcpy(client->errorString, "32-bit device type requires write_register_32");
        return -1;
    }
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = plc_client_write_register_ex_nolock(client, deviceType, address, value);
    LeaveCriticalSection(&client->mutex);
    return result;
}

// ==================== Extended Register Operations (32-bit) ====================

int plc_client_read_register_32(PlcClient* client, uint32_t deviceType,
                                 uint16_t address, uint32_t* value) {
    if (!client || !value) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = plc_client_read_register_32_nolock(client, deviceType, address, value);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_register_32(PlcClient* client, uint32_t deviceType,
                                  uint16_t address, uint32_t value) {
    if (!client) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = plc_client_write_register_32_nolock(client, deviceType, address, value);
    LeaveCriticalSection(&client->mutex);
    return result;
}

// ==================== Batch Register Operations (16-bit) ====================

int plc_client_read_registers_ex(PlcClient* client, uint32_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint16_t* values) {
    if (!client || !values || count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t payloadLen = 1 + typeLen + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    payload[0] = (uint8_t)count;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_REGISTER, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[4096];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    for (int i = 0; i < count && (i * 2 + 1) < (int)dataLen; i++) {
        values[i] = (data[i * 2] << 8) | data[i * 2 + 1];
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_write_registers_ex(PlcClient* client, uint32_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    const uint16_t* values) {
    if (!client || !values || count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t payloadLen = 1 + typeLen + 2 + (count * 2);
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    payload[0] = (uint8_t)count;
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;
    
    for (int i = 0; i < count; i++) {
        payload[1 + typeLen + 2 + i * 2] = (values[i] >> 8) & 0xFF;
        payload[1 + typeLen + 2 + i * 2 + 1] = values[i] & 0xFF;
    }
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_WRITE_REGISTER, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

// ==================== Batch Register Operations (32-bit) - FIXED ====================

// FIXED: 32-bit batch read - LOW register first, HIGH register second
int plc_client_read_registers_32(PlcClient* client, uint32_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint32_t* values) {
    if (!client || !values || count == 0 || count > 32) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // NUM = count * 2 (each 32-bit value occupies 2 consecutive 16-bit registers)
    size_t payloadLen = 1 + typeLen + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    payload[0] = (uint8_t)(count * 2);
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_REGISTER, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[8192];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // FIXED: LOW register first, HIGH register second
    for (int i = 0; i < count && (i * 4 + 3) < (int)dataLen; i++) {
        uint16_t lowReg = (data[i * 4]     << 8) | data[i * 4 + 1];
        uint16_t highReg = (data[i * 4 + 2] << 8) | data[i * 4 + 3];
        values[i] = ((uint32_t)highReg << 16) | lowReg;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

// FIXED: 32-bit batch write - LOW register first, HIGH register second
int plc_client_write_registers_32(PlcClient* client, uint32_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    const uint32_t* values) {
    if (!client || !values || count == 0 || count > 32) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // NUM = count * 2 (each 32-bit value = 2 x 16-bit registers)
    size_t payloadLen = 1 + typeLen + 2 + (count * 4);
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    payload[0] = (uint8_t)(count * 2);
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (startAddress >> 8) & 0xFF;
    payload[1 + typeLen + 1] = startAddress & 0xFF;
    
    for (int i = 0; i < count; i++) {
        uint16_t lowReg = values[i] & 0xFFFF;
        uint16_t highReg = (values[i] >> 16) & 0xFFFF;
        
        // LOW register first (2 bytes, HIGH byte first)
        payload[1 + typeLen + 2 + i * 4]     = (lowReg >> 8) & 0xFF;
        payload[1 + typeLen + 2 + i * 4 + 1] = lowReg & 0xFF;
        
        // HIGH register second (2 bytes, HIGH byte first)
        payload[1 + typeLen + 2 + i * 4 + 2] = (highReg >> 8) & 0xFF;
        payload[1 + typeLen + 2 + i * 4 + 3] = highReg & 0xFF;
    }
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_WRITE_REGISTER, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

// ==================== Legacy Register Operations (D only) ====================

int plc_client_read_register(PlcClient* client, uint16_t address, uint16_t* value) {
    return plc_client_read_register_ex(client, 0x44, address, value);
}

int plc_client_write_register(PlcClient* client, uint16_t address, uint16_t value) {
    return plc_client_write_register_ex(client, 0x44, address, value);
}

int plc_client_read_registers(PlcClient* client, uint16_t startAddress,
                               uint16_t count, uint16_t* values) {
    return plc_client_read_registers_ex(client, 0x44, startAddress, count, values);
}

int plc_client_write_registers(PlcClient* client, uint16_t startAddress,
                                uint16_t count, const uint16_t* values) {
    return plc_client_write_registers_ex(client, 0x44, startAddress, count, values);
}

// ==================== Discrete Operations ====================

int plc_client_read_discrete_single(PlcClient* client, uint8_t deviceType,
                                     uint16_t address, uint8_t* value) {
    return plc_client_read_discrete_batch(client, deviceType, address, 1, value);
}

int plc_client_write_discrete_single(PlcClient* client, uint8_t deviceType,
                                      uint16_t address, uint8_t value) {
    return plc_client_write_discrete_batch(client, deviceType, address, 1, &value);
}

int plc_client_read_discrete_batch(PlcClient* client, uint8_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    uint8_t* values) {
    if (!client || !values || count == 0 || count > 256) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t payload[4];
    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_DISCRETE, 
                                      payload, 4, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[1024];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    for (int i = 0; i < count && i < (int)dataLen; i++) {
        values[i] = data[i];
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_write_discrete_batch(PlcClient* client, uint8_t deviceType,
                                      uint16_t startAddress, uint16_t count,
                                      const uint8_t* values) {
    if (!client || !values || count == 0 || count > 256) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t payloadLen = 4 + count;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;
    memcpy(payload + 4, values, count);
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_WRITE_DISCRETE, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

// ==================== Random Mixed Access - FIXED ====================

// FIXED: Random read - 32-bit uses LOW word first, HIGH word second
int plc_client_random_read(PlcClient* client, const RandomReadItem* items, 
                           uint16_t count, RandomReadResult* results) {
    if (!client || !items || !results || count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Calculate payload size: NUM(1) + sum of (TYPE bytes + ADDR(2)) for each item
    size_t payloadLen = 1;
    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        if (typeLen < 0) {
            client->lastError = -1;
            strcpy(client->errorString, "Unknown device type in random read");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        payloadLen += typeLen + 2;
    }
    
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t pos = 0;
    payload[pos++] = (uint8_t)count;
    
    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        
        memcpy(payload + pos, typeBytes, typeLen);
        pos += typeLen;
        
        payload[pos++] = (items[i].address >> 8) & 0xFF;
        payload[pos++] = items[i].address & 0xFF;
    }
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_RANDOM_READ, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[4096];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t dataPos = 0;
    for (int i = 0; i < count && dataPos < dataLen; i++) {
        int dataSize = get_device_data_size(items[i].deviceType, items[i].isBit);
        
        if (dataPos + dataSize <= dataLen) {
            results[i].success = 1;
            results[i].errorCode = 0;
            
            if (items[i].isBit) {
                results[i].value = data[dataPos];
            } else if (dataSize == 2) {
                // FIXED: 16-bit value - HIGH byte first (big-endian)
                results[i].value = (data[dataPos] << 8) | data[dataPos + 1];
            } else if (dataSize == 4) {
                uint16_t lowWord = (data[dataPos] << 8) | data[dataPos + 1];
                uint16_t highWord = (data[dataPos + 2] << 8) | data[dataPos + 3];
                results[i].value = ((uint32_t)highWord << 16) | lowWord;
            }
            dataPos += dataSize;
        } else {
            results[i].success = 0;
            results[i].errorCode = 0xFF;
            results[i].value = 0;
        }
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}
// FIXED: Random write - 32-bit sends LOW word first, HIGH word second
int plc_client_random_write(PlcClient* client, const RandomWriteItem* items, 
                            uint16_t count) {
    if (!client || !items || count == 0 || count > 32) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Calculate payload size: NUM(1) + sum of (TYPE bytes + ADDR(2) + DATA size) for each item
    size_t payloadLen = 1;
    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        if (typeLen < 0) {
            client->lastError = -1;
            strcpy(client->errorString, "Unknown device type in random write");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        int dataSize = get_device_data_size(items[i].deviceType, items[i].isBit);
        payloadLen += typeLen + 2 + dataSize;
    }
    
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t pos = 0;
    payload[pos++] = (uint8_t)count;
    
    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        int dataSize = get_device_data_size(items[i].deviceType, items[i].isBit);
        
        memcpy(payload + pos, typeBytes, typeLen);
        pos += typeLen;
        
        payload[pos++] = (items[i].address >> 8) & 0xFF;
        payload[pos++] = items[i].address & 0xFF;
        
        if (items[i].isBit) {
            // Bit: 0 or 1
            payload[pos++] = items[i].value ? 0x01 : 0x00;
        } else if (dataSize == 2) {
            // 16-bit: HIGH byte first (big-endian)
            uint16_t val = (uint16_t)items[i].value;
            payload[pos++] = (val >> 8) & 0xFF;
            payload[pos++] = val & 0xFF;
        } else if (dataSize == 4) {
            
            uint16_t lowWord = items[i].value & 0xFFFF;
            uint16_t highWord = (items[i].value >> 16) & 0xFFFF;
            
            // Send LOW word (2 bytes, HIGH byte first)
            payload[pos++] = (lowWord >> 8) & 0xFF;
            payload[pos++] = lowWord & 0xFF;
            
            // Send HIGH word (2 bytes, HIGH byte first)
            payload[pos++] = (highWord >> 8) & 0xFF;
            payload[pos++] = highWord & 0xFF;
        }
    }
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_RANDOM_WRITE, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

// ==================== PLC Control ====================

int plc_client_get_system_status(PlcClient* client, PlcSystemStatus* status) {
    if (!client || !status) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_SYSTEM_STATUS, 
                                      NULL, 0, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (dataLen >= 3) {
        uint8_t status1 = data[0];
        status->isRunning      = (status1 >> 0) & 0x01;
        status->batteryLow     = (status1 >> 1) & 0x01;
        status->checksumError  = (status1 >> 2) & 0x01;
        status->memoryCardPresent = (status1 >> 3) & 0x01;
        status->watchdogTimeout   = (status1 >> 4) & 0x01;
        status->idSet          = (status1 >> 5) & 0x01;
        status->emergencyStop  = (status1 >> 6) & 0x01;
        status->reserved       = (status1 >> 7) & 0x01;
    } else {
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_set_run_stop(PlcClient* client, uint8_t run) {
    if (!client) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t payload[1];
    payload[0] = run ? 0x01 : 0x00;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_RUN_STOP, 
                                      payload, 1, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_control_discrete(PlcClient* client, uint8_t deviceType, 
                                 uint16_t address, uint8_t action) {
    if (!client) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t payload[4];
    payload[0] = action;
    payload[1] = deviceType;
    payload[2] = (address >> 8) & 0xFF;
    payload[3] = address & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_SINGLE_DISCRETE, 
                                      payload, 4, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[256];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

// ==================== Enable Status and Loopback ====================

int plc_client_read_enable_status(PlcClient* client, uint8_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint8_t* enabled) {
    if (!client || !enabled || count == 0 || count > 256) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t payload[4];
    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_ENABLE, 
                                      payload, 4, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t response[1024];
    size_t received = 0;
    if (transport_receive(client, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    for (int i = 0; i < count && i < (int)dataLen; i++) {
        enabled[i] = (data[i] == 0x00) ? 1 : 0;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_loopback_test(PlcClient* client, const uint8_t* testData,
                              size_t dataLen, uint8_t* response, size_t* responseLen) {
    if (!client || !testData || !response || !responseLen || dataLen == 0 || dataLen > 256) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t* payload = (uint8_t*)malloc(dataLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    memcpy(payload, testData, dataLen);
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_LOOPBACK, 
                                      payload, dataLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (transport_send(client, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t recvBuffer[512];
    size_t received = 0;
    if (transport_receive(client, recvBuffer, sizeof(recvBuffer), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (received >= 6) {
        if (recvBuffer[0] != FATEK_RESPONSE_HEADER || recvBuffer[1] != FATEK_PROTOCOL_ID) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        
        uint16_t respPayloadLen = (recvBuffer[2] << 8) | recvBuffer[3];
        size_t dataOffset = 6;
        
        if (received > dataOffset && respPayloadLen >= 2) {
            size_t expectedDataLen = respPayloadLen - 2;
            size_t copyLen = (expectedDataLen < dataLen) ? expectedDataLen : dataLen;
            
            if (dataOffset + copyLen <= received) {
                memcpy(response, recvBuffer + dataOffset, copyLen);
                *responseLen = copyLen;
                
                if (copyLen == dataLen && memcmp(testData, response, copyLen) == 0) {
                    LeaveCriticalSection(&client->mutex);
                    return 0;
                }
            }
        }
    }
    
    LeaveCriticalSection(&client->mutex);
    return -1;
}

// ==================== String Address Operations ====================

static int parse_plc_address_string(const char* address, uint32_t* deviceType, uint16_t* addr, int* isBit) {
    if (!address) return -1;
    
    size_t len = strlen(address);
    if (len < 2) return -1;
    
    char first  = address[0];
    char second = (len > 1) ? address[1] : 0;
    char third  = (len > 2) ? address[2] : 0;
    
    // 3-character prefixes: DWx, DRT, DRC
    if (first == 'D' && second == 'W') {
        *isBit = 0;
        if (third == 'X') { *deviceType = 0x445758; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'Y') { *deviceType = 0x445759; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'M') { *deviceType = 0x44574D; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'S') { *deviceType = 0x445753; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'T') { *deviceType = 0x445754; *addr = (uint16_t)atoi(address + 3); return 0; }
        if (third == 'C') { *deviceType = 0x445743; *addr = (uint16_t)atoi(address + 3); return 0; }
        return -1;
    }
    
    if (first == 'D' && second == 'R' && len >= 3) {
        if (third == 'T') {
            *isBit = 0;
            *deviceType = 0x445254;
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        }
        if (third == 'C') {
            *isBit = 0;
            *deviceType = 0x445243;
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        }
    }
    
    // 2-character prefixes: DD, DR, DF, WX, WY, WM, WS, WT, WC, RT, RC
    if (first == 'D' && (second == 'D' || second == 'R' || second == 'F')) {
        *isBit = 0;
        if (second == 'D') *deviceType = 0x4444;
        else if (second == 'R') *deviceType = 0x4452;
        else *deviceType = 0x4446;
        *addr = (uint16_t)atoi(address + 2);
        return 0;
    }
    
    if (first == 'W') {
        *isBit = 0;
        if (second == 'S') { *deviceType = 0x5753; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'T') { *deviceType = 0x5754; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'C') { *deviceType = 0x5743; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'X') { *deviceType = 0x5758; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'Y') { *deviceType = 0x5759; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'M') { *deviceType = 0x574D; *addr = (uint16_t)atoi(address + 2); return 0; }
        return -1;
    }

    // Handle RT and RC as 2-character prefixes
    if (first == 'R') {
        if (second == 'T') { *isBit = 0; *deviceType = 0x5254; *addr = (uint16_t)atoi(address + 2); return 0; }
        if (second == 'C') { *isBit = 0; *deviceType = 0x5243; *addr = (uint16_t)atoi(address + 2); return 0; }
        *isBit = 0; *deviceType = 0x52; *addr = (uint16_t)atoi(address + 1); return 0;
    }
    
    // 1-character prefixes: X, Y, M, S, T, C, D, F
    switch (first) {
        case 'X': *deviceType = 0x58; *isBit = 1; break;
        case 'Y': *deviceType = 0x59; *isBit = 1; break;
        case 'M': *deviceType = 0x4D; *isBit = 1; break;
        case 'S': *deviceType = 0x53; *isBit = 1; break;
        case 'T': *deviceType = 0x54; *isBit = 1; break;
        case 'C': *deviceType = 0x43; *isBit = 1; break;
        case 'D': *deviceType = 0x44; *isBit = 0; break;
        case 'F': *deviceType = 0x46; *isBit = 0; break;
        default: return -1;
    }
    
    *addr = (uint16_t)atoi(address + 1);
    return 0;
}

// ==================== Helper conversion functions ====================

// FIXED: raw_to_typed uses LOW word first, HIGH word second (Little-Endian) for DWORD/FLOAT
static void raw_to_typed(const uint8_t* data, DataType type, void* outValue) {
    switch (type) {
        case DATA_TYPE_BIT:
        case DATA_TYPE_BYTE:
            *(uint8_t*)outValue = data[0];
            break;
        case DATA_TYPE_WORD:
            *(uint16_t*)outValue = (data[0] << 8) | data[1];
            break;
        case DATA_TYPE_INT:
            *(int16_t*)outValue = (int16_t)((data[0] << 8) | data[1]);
            break;
        case DATA_TYPE_DWORD:
        case DATA_TYPE_DINT:
        case DATA_TYPE_FLOAT: {
            // FIXED: LOW word first, HIGH word second (Little-Endian)
            uint16_t lowWord = (data[0] << 8) | data[1];
            uint16_t highWord = (data[2] << 8) | data[3];
            uint32_t result = ((uint32_t)highWord << 16) | lowWord;
            
            if (type == DATA_TYPE_FLOAT) {
                memcpy(outValue, &result, sizeof(float));
            } else {
                *(uint32_t*)outValue = result;
            }
            break;
        }
        default:
            break;
    }
}

// FIXED: typed_to_raw uses LOW word first, HIGH word second (Little-Endian) for DWORD/FLOAT
static void typed_to_raw(const void* value, DataType type, uint8_t* outData) {
    switch (type) {
        case DATA_TYPE_BIT:
        case DATA_TYPE_BYTE:
            outData[0] = *(uint8_t*)value;
            break;
        case DATA_TYPE_WORD:
        case DATA_TYPE_INT:
            outData[0] = (*(uint16_t*)value >> 8) & 0xFF;
            outData[1] = *(uint16_t*)value & 0xFF;
            break;
        case DATA_TYPE_DWORD:
        case DATA_TYPE_DINT:
        case DATA_TYPE_FLOAT: {
            uint32_t v;
            if (type == DATA_TYPE_FLOAT) {
                memcpy(&v, value, sizeof(float));
            } else {
                v = *(uint32_t*)value;
            }

            // FIXED: LOW word first, HIGH word second (Little-Endian)
            uint16_t lowWord = v & 0xFFFF;
            uint16_t highWord = (v >> 16) & 0xFFFF;
            
            outData[0] = (lowWord >> 8) & 0xFF;
            outData[1] = lowWord & 0xFF;
            outData[2] = (highWord >> 8) & 0xFF;
            outData[3] = highWord & 0xFF;
            break;
        }
        default:
            break;
    }
}

// ==================== Typed Read/Write Functions ====================

int plc_client_read_typed(PlcClient* client, const char* address, 
                          DataType type, void* outValue) {
    if (!client || !address || !outValue) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (isBit) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)deviceType, addr, &bitValue);
        if (result == 0) {
            if (type == DATA_TYPE_BIT || type == DATA_TYPE_AUTO) {
                *(uint8_t*)outValue = bitValue;
            } else {
                *(uint16_t*)outValue = bitValue;
            }
        }
    } else {
        int dataSize = get_device_data_size(deviceType, 0);
        
        if (dataSize == 4) {
            uint32_t value32;
            result = plc_client_read_register_32_nolock(client, deviceType, addr, &value32);
            if (result == 0) {
                if (type == DATA_TYPE_FLOAT) {
                    memcpy(outValue, &value32, sizeof(float));
                } else {
                    *(uint32_t*)outValue = value32;
                }
            }
        } else {
            uint16_t value16;
            result = plc_client_read_register_ex_nolock(client, deviceType, addr, &value16);
            if (result == 0) {
                if (type == DATA_TYPE_DWORD || type == DATA_TYPE_DINT || type == DATA_TYPE_FLOAT) {
                    *(uint32_t*)outValue = value16;
                } else {
                    *(uint16_t*)outValue = value16;
                }
            }
        }
    }
    
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_typed(PlcClient* client, const char* address,
                           DataType type, const void* value) {
    if (!client || !address || !value) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (isBit) {
        uint8_t bitValue = (type == DATA_TYPE_BIT || type == DATA_TYPE_AUTO) ? 
                           *(uint8_t*)value : (*(uint16_t*)value != 0);
        result = plc_client_write_discrete_single(client, (uint8_t)deviceType, addr, bitValue);
    } else {
        int dataSize = get_device_data_size(deviceType, 0);
        
        if (dataSize == 4) {
            uint32_t value32;
            if (type == DATA_TYPE_FLOAT) {
                memcpy(&value32, value, sizeof(float));
            } else {
                value32 = *(uint32_t*)value;
            }
            result = plc_client_write_register_32_nolock(client, deviceType, addr, value32);
        } else {
            uint16_t value16;
            if (type == DATA_TYPE_FLOAT) {
                float f = *(float*)value;
                value16 = (uint16_t)f;
            } else if (type == DATA_TYPE_DWORD || type == DATA_TYPE_DINT) {
                value16 = (uint16_t)(*(uint32_t*)value);
            } else {
                value16 = *(uint16_t*)value;
            }
            result = plc_client_write_register_ex_nolock(client, deviceType, addr, value16);
        }
    }
    
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_string(PlcClient* client, const char* address, uint32_t* value) {
    if (!client || !address || !value) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (isBit) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)deviceType, addr, &bitValue);
        if (result == 0) {
            *value = bitValue;
        }
    } else {
        int dataSize = get_device_data_size(deviceType, 0);
        if (dataSize == 4) {
            result = plc_client_read_register_32_nolock(client, deviceType, addr, value);
        } else {
            uint16_t regValue;
            result = plc_client_read_register_ex_nolock(client, deviceType, addr, &regValue);
            if (result == 0) {
                *value = regValue;
            }
        }
    }
    
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_write_string(PlcClient* client, const char* address, uint32_t value) {
    if (!client || !address) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Invalid address format");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (isBit) {
        if (value > 1) {
            client->lastError = -1;
            strcpy(client->errorString, "Bit device value must be 0 or 1");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        result = plc_client_write_discrete_single(client, (uint8_t)deviceType, addr, (uint8_t)value);
    } else {
        int dataSize = get_device_data_size(deviceType, 0);
        if (dataSize == 4) {
            result = plc_client_write_register_32_nolock(client, deviceType, addr, value);
        } else {
            if (value > 0xFFFF) {
                client->lastError = -1;
                strcpy(client->errorString, "Register value exceeds 65535");
                LeaveCriticalSection(&client->mutex);
                return -1;
            }
            result = plc_client_write_register_ex_nolock(client, deviceType, addr, (uint16_t)value);
        }
    }
    
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_multiple_string(PlcClient* client, const char** addresses,
                                     int count, uint32_t* values) {
    if (!client || !addresses || !values || count <= 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    for (int i = 0; i < count; i++) {
        if (plc_client_read_string(client, addresses[i], &values[i]) != 0) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
    }
    
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_write_multiple_string(PlcClient* client, const char** addresses,
                                      const uint32_t* values, int count) {
    if (!client || !addresses || !values || count <= 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    for (int i = 0; i < count; i++) {
        if (plc_client_write_string(client, addresses[i], values[i]) != 0) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
    }
    
    LeaveCriticalSection(&client->mutex);
    return 0;
}

// ==================== Callbacks and Configuration ====================

void plc_client_set_connection_callback(PlcClient* client,
                                         ConnectionCallback callback,
                                         void* userData) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->connectionCallback = callback;
        client->callbackUserData = userData;
        LeaveCriticalSection(&client->mutex);
    }
}

void plc_client_set_error_callback(PlcClient* client,
                                   ErrorCallback callback,
                                   void* userData) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->errorCallback = callback;
        client->callbackUserData = userData;
        LeaveCriticalSection(&client->mutex);
    }
}

int plc_client_get_last_error(PlcClient* client) {
    if (!client) return -1;
    EnterCriticalSection(&client->mutex);
    int error = client->lastError;
    LeaveCriticalSection(&client->mutex);
    return error;
}

const char* plc_client_get_last_error_string(PlcClient* client) {
    if (!client) return "Invalid client";
    EnterCriticalSection(&client->mutex);
    const char* str = client->errorString;
    LeaveCriticalSection(&client->mutex);
    return str;
}

void plc_client_set_timeout(PlcClient* client, int timeoutMs) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->params.timeoutMs = timeoutMs;
        if (!client->isSerial) {
            client->conn.timeoutMs = timeoutMs;
        }
        LeaveCriticalSection(&client->mutex);
    }
}

void plc_client_set_retry_count(PlcClient* client, int retryCount) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->params.retryCount = retryCount;
        LeaveCriticalSection(&client->mutex);
    }
}