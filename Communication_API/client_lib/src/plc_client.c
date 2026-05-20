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

// Helper function for debug printing
static void debug_print_frame(const char* title, const uint8_t* data, int len) {
    printf("%s (%d bytes): ", title, len);
    for (int i = 0; i < len; i++) {
        printf("%02X ", data[i]);
    }
    printf("\n");
}

// ==================== Transport Layer Abstraction ====================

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

// Legacy connect function (for backward compatibility)
int plc_client_connect(PlcClient* client, const ConnectionParams* params) {
    if (!client || !params) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    // Convert legacy params to extended params
    client->params.type = CONNECTION_ETHERNET;
    client->params.timeoutMs = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId = params->stationId;
    
    // Allocate and copy IP address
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

// Extended connect function (for COM port support)
int plc_client_connect_ex(PlcClient* client, const ExtendedConnectionParams* params) {
    if (!client || !params) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    // Save parameters
    client->params.type = params->type;
    client->params.timeoutMs = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId = params->stationId;
    
    int result = -1;
    
    if (params->type == CONNECTION_ETHERNET) {
        client->isSerial = 0;
        // Allocate and copy IP address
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
        // Copy serial parameters
        memcpy(&client->params.connection.serial, &params->connection.serial, sizeof(SerialParams));
        
        // Open serial port
        result = serial_open(&client->serial, 
                             params->connection.serial.portName,
                             params->connection.serial.baudRate);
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
        
        // Free allocated IP address string
        if (!client->isSerial && client->params.type == CONNECTION_ETHERNET && 
            client->params.connection.ethernet.ipAddress) {
            free(client->params.connection.ethernet.ipAddress);
            client->params.connection.ethernet.ipAddress = NULL;
        }
        LeaveCriticalSection(&client->mutex);
    }
}

static void notify_error(PlcClient* client, int errorCode, const char* message) {
    if (client && client->errorCallback) {
        client->errorCallback(errorCode, message, client->callbackUserData);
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

// ==================== Register Operations ====================

int plc_client_read_register(PlcClient* client, uint16_t address, uint16_t* value) {
    if (!client || !value) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t payload[4];
    payload[0] = 0x01;
    payload[1] = 0x44;
    payload[2] = (address >> 8) & 0xFF;
    payload[3] = address & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_REGISTER, 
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
    
    if (dataLen >= 2) {
        *value = (data[0] << 8) | data[1];
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_write_register(PlcClient* client, uint16_t address, uint16_t value) {
    if (!client) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t payload[6];
    payload[0] = 0x01;
    payload[1] = 0x44;
    payload[2] = (address >> 8) & 0xFF;
    payload[3] = address & 0xFF;
    payload[4] = (value >> 8) & 0xFF;
    payload[5] = value & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_WRITE_REGISTER, 
                                      payload, 6, &frame);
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

// Batch operations
int plc_client_read_registers(PlcClient* client, uint16_t startAddress,
                               uint16_t count, uint16_t* values) {
    if (!client || !values || count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t payload[4];
    payload[0] = (uint8_t)count;
    payload[1] = 0x44;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_REGISTER, 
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
    
    for (int i = 0; i < count && (i * 2 + 1) < dataLen; i++) {
        values[i] = (data[i * 2] << 8) | data[i * 2 + 1];
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

int plc_client_write_registers(PlcClient* client, uint16_t startAddress,
                                uint16_t count, const uint16_t* values) {
    if (!client || !values || count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t payloadLen = 4 + (count * 2);
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    payload[0] = (uint8_t)count;
    payload[1] = 0x44;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;
    
    for (int i = 0; i < count; i++) {
        payload[4 + i * 2] = (values[i] >> 8) & 0xFF;
        payload[4 + i * 2 + 1] = values[i] & 0xFF;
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

// Single point discrete
int plc_client_read_discrete_single(PlcClient* client, uint8_t deviceType,
                                     uint16_t address, uint8_t* value) {
    return plc_client_read_discrete_batch(client, deviceType, address, 1, value);
}

int plc_client_write_discrete_single(PlcClient* client, uint8_t deviceType,
                                      uint16_t address, uint8_t value) {
    return plc_client_write_discrete_batch(client, deviceType, address, 1, &value);
}

// Batch discrete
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

// Random Mixed Access
static int get_device_data_size(uint16_t deviceType, uint8_t isBit) {
    if (isBit) return 1;
    
    // 32-bit devices (4 bytes)
    switch (deviceType) {
        case 0x4444:   // DD
        case 0x4452:   // DR
        case 0x4446:   // DF
        case 0x445758: // DWX
        case 0x445759: // DWY
        case 0x44574D: // DWM
        case 0x445753: // DWS
        case 0x445754: // DWT
        case 0x445743: // DWC
        case 0x445254: // DRT
        case 0x445243: // DRC
            return 4;
        
        // 16-bit devices (2 bytes)
        case 0x44:   // D
        case 0x52:   // R
        case 0x46:   // F
        case 0x5758: // WX
        case 0x5759: // WY
        case 0x574D: // WM
        case 0x5753: // WS
        case 0x5754: // WT
        case 0x5743: // WC
            return 2;
        
        default:
            return 2;  // Default to 16-bit
    }
}

int plc_client_random_read(PlcClient* client, const RandomReadItem* items, 
                           uint16_t count, RandomReadResult* results) {
    if (!client || !items || !results || count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t payloadLen = 1;
    for (int i = 0; i < count; i++) {
        if (items[i].isBit) {
            payloadLen += 1 + 2;
        } else {
            payloadLen += 1 + 2;
        }
    }
    
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t pos = 0;
    payload[pos++] = (uint8_t)count;
    
    for (int i = 0; i < count; i++) {
        payload[pos++] = items[i].deviceType & 0xFF;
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
                results[i].value = (data[dataPos] << 8) | data[dataPos + 1];
            } else if (dataSize == 4) {
                results[i].value = (data[dataPos] << 24) | (data[dataPos + 1] << 16) |
                                   (data[dataPos + 2] << 8) | data[dataPos + 3];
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

int plc_client_random_write(PlcClient* client, const RandomWriteItem* items, 
                            uint16_t count) {
    if (!client || !items || count == 0 || count > 32) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t payloadLen = 1;
    for (int i = 0; i < count; i++) {
        if (items[i].isBit) {
            payloadLen += 1 + 2 + 1;
        } else {
            int dataSize = get_device_data_size(items[i].deviceType, items[i].isBit);
            payloadLen += 1 + 2 + dataSize;
        }
    }
    
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t pos = 0;
    payload[pos++] = (uint8_t)count;
    
    for (int i = 0; i < count; i++) {
        payload[pos++] = items[i].deviceType & 0xFF;
        payload[pos++] = (items[i].address >> 8) & 0xFF;
        payload[pos++] = items[i].address & 0xFF;
        
        if (items[i].isBit) {
            payload[pos++] = items[i].value ? 0x01 : 0x00;
        } else {
            int dataSize = get_device_data_size(items[i].deviceType, items[i].isBit);
            if (dataSize == 2) {
                payload[pos++] = (items[i].value >> 8) & 0xFF;
                payload[pos++] = items[i].value & 0xFF;
            } else if (dataSize == 4) {
                payload[pos++] = (items[i].value >> 24) & 0xFF;
                payload[pos++] = (items[i].value >> 16) & 0xFF;
                payload[pos++] = (items[i].value >> 8) & 0xFF;
                payload[pos++] = items[i].value & 0xFF;
            }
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

// PLC Control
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
        status->isRunning = (status1 >> 0) & 0x01;
        status->batteryLow = (status1 >> 1) & 0x01;
        status->checksumError = (status1 >> 2) & 0x01;
        status->memoryCardPresent = (status1 >> 3) & 0x01;
        status->watchdogTimeout = (status1 >> 4) & 0x01;
        status->idSet = (status1 >> 5) & 0x01;
        status->emergencyStop = (status1 >> 6) & 0x01;
        status->reserved = (status1 >> 7) & 0x01;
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

// Enable Status and Loopback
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

// String address operations
int plc_client_read_string(PlcClient* client, const char* address, uint32_t* value) {
    if (!client || !address || !value) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    ParsedAddress parsed;
    if (parse_plc_address(address, &parsed) != 0 || !parsed.isValid) {
        client->lastError = -1;
        strcpy(client->errorString, parsed.errorMsg);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (parsed.isBitDevice) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)parsed.deviceType,
                                                   parsed.address, &bitValue);
        if (result == 0) {
            *value = bitValue;
        }
    } else {
        uint16_t regValue;
        result = plc_client_read_register(client, parsed.address, &regValue);
        if (result == 0) {
            *value = regValue;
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
    
    ParsedAddress parsed;
    if (parse_plc_address(address, &parsed) != 0 || !parsed.isValid) {
        client->lastError = -1;
        strcpy(client->errorString, parsed.errorMsg);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (parsed.isBitDevice) {
        if (value > 1) {
            client->lastError = -1;
            strcpy(client->errorString, "Bit device value must be 0 or 1");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        result = plc_client_write_discrete_single(client, (uint8_t)parsed.deviceType,
                                                    parsed.address, (uint8_t)value);
    } else {
        if (value > 0xFFFF) {
            client->lastError = -1;
            strcpy(client->errorString, "Register value exceeds 65535");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        result = plc_client_write_register(client, parsed.address, (uint16_t)value);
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

// ==================== Typed Read/Write Functions ====================

// Helper to parse address string (UPDATED with all device types - FIXED TYPES)
static int parse_plc_address_string(const char* address, uint16_t* deviceType, uint16_t* addr, int* isBit) {
    if (!address) return -1;
    
    size_t len = strlen(address);
    if (len < 2) return -1;
    
    char first = address[0];
    char second = (len > 1) ? address[1] : 0;
    char third = (len > 2) ? address[2] : 0;
    
    // ==================== 3-character prefixes (highest priority) ====================
    
    // Check for DWX, DWY, DWM, DWS, DWT, DWC (32-bit double word)
    if (first == 'D' && second == 'W') {
        *isBit = 0;
        if (third == 'X') {
            *deviceType = 0x445758;  // DEVICE_TYPE_DWX
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        } else if (third == 'Y') {
            *deviceType = 0x445759;  // DEVICE_TYPE_DWY
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        } else if (third == 'M') {
            *deviceType = 0x44574D;  // DEVICE_TYPE_DWM
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        } else if (third == 'S') {
            *deviceType = 0x445753;  // DEVICE_TYPE_DWS
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        } else if (third == 'T') {
            *deviceType = 0x445754;  // DEVICE_TYPE_DWT
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        } else if (third == 'C') {
            *deviceType = 0x445743;  // DEVICE_TYPE_DWC
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        }
        return -1;
    }
    
    // Check for DRT, DRC (double retentive timer/counter)
    if (first == 'D' && second == 'R') {
        *isBit = 0;
        if (third == 'T') {
            *deviceType = 0x445254;  // DEVICE_TYPE_DRT
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        } else if (third == 'C') {
            *deviceType = 0x445243;  // DEVICE_TYPE_DRC
            *addr = (uint16_t)atoi(address + 3);
            return 0;
        }
        // DR itself (32-bit) is handled below (2-character case)
    }
    
    // ==================== 2-character prefixes ====================
    
    // Check for DD, DR, DF (32-bit registers)
    if (first == 'D' && (second == 'D' || second == 'R' || second == 'F')) {
        *isBit = 0;
        if (second == 'D') *deviceType = 0x4444;  // DEVICE_TYPE_DD
        else if (second == 'R') *deviceType = 0x4452;  // DEVICE_TYPE_DR
        else *deviceType = 0x4446;  // DEVICE_TYPE_DF
        *addr = (uint16_t)atoi(address + 2);
        return 0;
    }
    
    // Check for WS, WT, WC (16-bit word devices)
    if (first == 'W') {
        *isBit = 0;
        if (second == 'S') {
            *deviceType = 0x5753;  // DEVICE_TYPE_WS
            *addr = (uint16_t)atoi(address + 2);
            return 0;
        } else if (second == 'T') {
            *deviceType = 0x5754;  // DEVICE_TYPE_WT
            *addr = (uint16_t)atoi(address + 2);
            return 0;
        } else if (second == 'C') {
            *deviceType = 0x5743;  // DEVICE_TYPE_WC
            *addr = (uint16_t)atoi(address + 2);
            return 0;
        } else if (second == 'X') {
            *deviceType = 0x5758;  // DEVICE_TYPE_WX
            *addr = (uint16_t)atoi(address + 2);
            return 0;
        } else if (second == 'Y') {
            *deviceType = 0x5759;  // DEVICE_TYPE_WY
            *addr = (uint16_t)atoi(address + 2);
            return 0;
        } else if (second == 'M') {
            *deviceType = 0x574D;  // DEVICE_TYPE_WM
            *addr = (uint16_t)atoi(address + 2);
            return 0;
        }
        return -1;
    }
    
    // ==================== 1-character prefixes ====================
    
    // Bit devices
    switch (first) {
        case 'X': *deviceType = 0x58; *isBit = 1; break;
        case 'Y': *deviceType = 0x59; *isBit = 1; break;
        case 'M': *deviceType = 0x4D; *isBit = 1; break;
        case 'S': *deviceType = 0x53; *isBit = 1; break;
        case 'T': *deviceType = 0x54; *isBit = 1; break;
        case 'C': *deviceType = 0x43; *isBit = 1; break;
        // 16-bit registers
        case 'D': *deviceType = 0x44; *isBit = 0; break;
        case 'R': *deviceType = 0x52; *isBit = 0; break;
        case 'F': *deviceType = 0x46; *isBit = 0; break;
        default: return -1;
    }
    
    *addr = (uint16_t)atoi(address + 1);
    return 0;
}

// Helper to convert raw data to typed value
static void raw_to_typed(const uint8_t* data, DataType type, void* outValue) {
    switch (type) {
        case DATA_TYPE_BIT:
            *(uint8_t*)outValue = data[0];
            break;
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
            *(uint32_t*)outValue = ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) |
                                    ((uint32_t)data[2] << 8) | data[3];
            break;
        case DATA_TYPE_DINT:
            *(int32_t*)outValue = (int32_t)(((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) |
                                             ((uint32_t)data[2] << 8) | data[3]);
            break;
        case DATA_TYPE_FLOAT: {
            uint32_t temp = ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) |
                            ((uint32_t)data[2] << 8) | data[3];
            memcpy(outValue, &temp, sizeof(float));
            break;
        }
        default:
            break;
    }
}

// Helper to convert typed value to raw data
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
        case DATA_TYPE_DINT: {
            uint32_t v = *(uint32_t*)value;
            outData[0] = (v >> 24) & 0xFF;
            outData[1] = (v >> 16) & 0xFF;
            outData[2] = (v >> 8) & 0xFF;
            outData[3] = v & 0xFF;
            break;
        }
        case DATA_TYPE_FLOAT: {
            float f = *(float*)value;
            uint32_t temp;
            memcpy(&temp, &f, sizeof(float));
            outData[0] = (temp >> 24) & 0xFF;
            outData[1] = (temp >> 16) & 0xFF;
            outData[2] = (temp >> 8) & 0xFF;
            outData[3] = temp & 0xFF;
            break;
        }
        default:
            break;
    }
}

int plc_client_read_typed(PlcClient* client, const char* address, 
                          DataType type, void* outValue) {
    if (!client || !address || !outValue) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint16_t deviceType;
    uint16_t addr;
    int isBit;
    
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (isBit) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, deviceType, addr, &bitValue);
        if (result == 0) {
            if (type == DATA_TYPE_BIT || type == DATA_TYPE_AUTO) {
                *(uint8_t*)outValue = bitValue;
            } else {
                *(uint16_t*)outValue = bitValue;
            }
        }
    } else {
        // Check if 32-bit device
        if (deviceType == 0x4444 || deviceType == 0x4452 || deviceType == 0x4446 ||
            deviceType == 0x5758 || deviceType == 0x5759 || deviceType == 0x574D) {
            // 32-bit read
            uint16_t highReg, lowReg;
            result = plc_client_read_register(client, addr, &highReg);
            if (result == 0) {
                result = plc_client_read_register(client, addr + 1, &lowReg);
                if (result == 0) {
                    uint8_t data[4];
                    data[0] = (highReg >> 8) & 0xFF;
                    data[1] = highReg & 0xFF;
                    data[2] = (lowReg >> 8) & 0xFF;
                    data[3] = lowReg & 0xFF;
                    raw_to_typed(data, type, outValue);
                }
            }
        } else {
            // 16-bit read
            uint16_t regValue;
            result = plc_client_read_register(client, addr, &regValue);
            if (result == 0) {
                uint8_t data[2];
                data[0] = (regValue >> 8) & 0xFF;
                data[1] = regValue & 0xFF;
                raw_to_typed(data, type, outValue);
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
    
    uint16_t deviceType;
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
        result = plc_client_write_discrete_single(client, deviceType, addr, bitValue);
    } else {
        // Check if 32-bit device
        if (deviceType == 0x4444 || deviceType == 0x4452 || deviceType == 0x4446 ||
            deviceType == 0x5758 || deviceType == 0x5759 || deviceType == 0x574D) {
            // 32-bit write
            uint8_t data[4];
            typed_to_raw(value, type, data);
            
            uint16_t highReg = (data[0] << 8) | data[1];
            uint16_t lowReg = (data[2] << 8) | data[3];
            
            result = plc_client_write_register(client, addr, highReg);
            if (result == 0) {
                result = plc_client_write_register(client, addr + 1, lowReg);
            }
        } else {
            // 16-bit write
            uint8_t data[2];
            typed_to_raw(value, type, data);
            uint16_t regValue = (data[0] << 8) | data[1];
            result = plc_client_write_register(client, addr, regValue);
        }
    }
    
    LeaveCriticalSection(&client->mutex);
    return result;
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