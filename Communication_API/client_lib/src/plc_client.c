#include "plc_client.h"
#include "tcp_transport.h"
#include "address_parser.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

struct PlcClient {
    TcpConnection conn;
    ConnectionParams params;
    int lastError;
    char errorString[256];
    int isConnected;
    CRITICAL_SECTION mutex;  // Windows critical thread safety

    // Callbacks
    ConnectionCallback connectionCallback;
    ErrorCallback errorCallback;
    void* callbackUserData;
};

// helper function
static void debug_print_frame(const char* title, const uint8_t* data, int len) {
    printf("%s (%d bytes): ", title, len);
    for (int i = 0; i < len; i++) {
        printf("%02X ", data[i]);
    }
    printf("\n");
}

PlcClient* plc_client_create(void) {
    PlcClient* client = (PlcClient*)calloc(1, sizeof(PlcClient));
    if (client) {
        InitializeCriticalSection(&client->mutex);
        client->conn.sock = INVALID_SOCKET_VAL;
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
    
    memcpy(&client->params, params, sizeof(ConnectionParams));
    if (params->ipAddress) {
        client->params.ipAddress = strdup(params->ipAddress);
    }
    
    int result = tcp_connect(&client->conn, params->ipAddress, 
                              params->port, params->timeoutMs);
    if (result == 0) {
        client->isConnected = 1;
        client->lastError = 0;
        
        // Call connection callback
        if (client->connectionCallback) {
            client->connectionCallback(1, "Connected successfully", 
                                        client->callbackUserData);
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }
    
    client->lastError = -1;
    strcpy(client->errorString, "Connection failed");
    
    // Call connection callback with error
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
        tcp_disconnect(&client->conn);
        client->isConnected = 0;
        
        if (client->connectionCallback) {
            client->connectionCallback(0, "Disconnected", 
                                        client->callbackUserData);
        }
        
        if (client->params.ipAddress) {
            free(client->params.ipAddress);
            client->params.ipAddress = NULL;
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
    int result = client->isConnected && tcp_is_connected(&client->conn);
    LeaveCriticalSection(&client->mutex);
    return result;
}

int plc_client_read_register(PlcClient* client, uint16_t address, uint16_t* value) {
    if (!client || !value) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Build payload: NUM(1) + TYPE(1) + ADDR(2)
    // For register read: CMD 46H
    uint8_t payload[4];
    payload[0] = 0x01;  // Read 1 register
    payload[1] = 0x44;  // Device code for D register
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
    
    // Send frame
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[1024];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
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
    
    // Extract value (2 bytes per register)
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
    
    // Build payload: NUM(1) + TYPE(1) + ADDR(2) + DATA(2)
    uint8_t payload[6];
    payload[0] = 0x01;  // Write 1 register
    payload[1] = 0x44;  // Device code for D register
    payload[2] = (address >> 8) & 0xFF;
    payload[3] = address & 0xFF;
    payload[4] = (value >> 8) & 0xFF;
    payload[5] = value & 0xFF;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_WRITE_REGISTER, 
                                      payload, 6, &frame);

    debug_print_frame("DEBUG: Sending frame", frame, frameLen);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Send frame
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[256];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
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

int plc_client_read_registers(PlcClient* client, uint16_t startAddress,
                               uint16_t count, uint16_t* values) {
    if (!client || !values || count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Build payload: NUM(1) + TYPE(1) + ADDR(2)
    uint8_t payload[4];
    payload[0] = (uint8_t)count;
    payload[1] = 0x44;  // Device code for D register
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
    
    // Send frame
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[4096];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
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
    
    // Extract values (2 bytes each)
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
    
    // Build payload: NUM(1) + TYPE(1) + ADDR(2) + DATA(2*count)
    size_t payloadLen = 4 + (count * 2);
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    payload[0] = (uint8_t)count;
    payload[1] = 0x44;  // Device code for D register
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
    debug_print_frame("DEBUG: Sending frame", frame, frameLen);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Send frame
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[256];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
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

// Single point discrete read (1 point only)
int plc_client_read_discrete_single(PlcClient* client, uint8_t deviceType,
                                     uint16_t address, uint8_t* value) {
    return plc_client_read_discrete_batch(client, deviceType, address, 1, value);
}

// Single point discrete write (1 point only)
int plc_client_write_discrete_single(PlcClient* client, uint8_t deviceType,
                                      uint16_t address, uint8_t value) {
    return plc_client_write_discrete_batch(client, deviceType, address, 1, &value);
}

// ==================== Discrete Operations Implementation ====================
int plc_client_read_discrete_batch(PlcClient* client, uint8_t deviceType,
                                    uint16_t startAddress, uint16_t count,
                                    uint8_t* values) {
    // Parameter validation
    if (!client || !values) {
        return -1;
    }
    if (count == 0 || count > 256) {
        return -1;
    }
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Build payload: NUM(1) + TYPE(1) + ADDR(2)
    // According to Fatek manual CMD 44H format
    uint8_t payload[4];
    payload[0] = (uint8_t)count;           // Number of points
    payload[1] = deviceType;               // Device type (X,Y,M,S,T,C)
    payload[2] = (startAddress >> 8) & 0xFF;  // Address high byte
    payload[3] = startAddress & 0xFF;          // Address low byte
    
    // Build query frame
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_DISCRETE, 
                                      payload, 4, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Send frame to PLC
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[1024];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Check for PLC error
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Copy status values (1 byte per point)
    // Each byte is 0x00=OFF, 0x01=ON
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
    // Parameter validation
    if (!client || !values) {
        return -1;
    }
    if (count == 0 || count > 256) {
        return -1;
    }
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Build payload: NUM(1) + TYPE(1) + ADDR(2) + DATA(count)
    // According to Fatek manual CMD 45H format
    size_t payloadLen = 4 + count;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    payload[0] = (uint8_t)count;           // Number of points
    payload[1] = deviceType;               // Device type (X,Y,M,S,T,C)
    payload[2] = (startAddress >> 8) & 0xFF;  // Address high byte
    payload[3] = startAddress & 0xFF;          // Address low byte
    memcpy(payload + 4, values, count);    // Status values (0x00 or 0x01)
    
    // Build query frame
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_WRITE_DISCRETE, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Send frame to PLC
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[256];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Check for PLC error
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

// ==================== Random Mixed Access Implementation ====================

// Helper: Get data size for device type
static int get_device_data_size(uint8_t deviceType, uint8_t isBit) {
    if (isBit) return 1;  // Bit devices: 1 byte
    
    // Register devices: check if 32-bit
    switch (deviceType) {
        case 0x44:  // D (16-bit)
        case 0x52:  // R (16-bit)
        case 0x46:  // F (16-bit)
        case 0x57: // WX (16-bit)
        case 0x5759: // WY (16-bit)
        case 0x574D: // WM (16-bit)
            return 2;
        case 0x4444: // DD (32-bit)
        case 0x4452: // DR (32-bit)
        case 0x4446: // DF (32-bit)
            return 4;
        default:
            return 2;  // Default to 16-bit
    }
}

int plc_client_random_read(PlcClient* client, const RandomReadItem* items, 
                           uint16_t count, RandomReadResult* results) {
    if (!client || !items || !results) return -1;
    if (count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Format: NUM(1) + for each item: TYPE(x) + ADDR(2)
    size_t payloadLen = 1;  // +1 for NUM byte
    int* typeByteCount = (int*)malloc(count * sizeof(int));
    if (!typeByteCount) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    for (int i = 0; i < count; i++) {
        if (items[i].isBit) {
            typeByteCount[i] = 1;  // Bit devices: 1 byte type code
            payloadLen += 1 + 2;   // TYPE(1) + ADDR(2)
        } else {
            uint32_t deviceType = items[i].deviceType;
            if ((deviceType & 0xFF0000) != 0 && ((deviceType >> 16) & 0xFF) == 0x44) {
                typeByteCount[i] = 3;  // 3-byte device code
                payloadLen += 3 + 2;   // TYPE(3) + ADDR(2)
            } else if ((deviceType & 0xFF00) != 0) {
                typeByteCount[i] = 2;  // 2-byte device code (WX, WY, etc.)
                payloadLen += 2 + 2;   // TYPE(2) + ADDR(2)
            } else {
                typeByteCount[i] = 1;  // 1-byte device code
                payloadLen += 1 + 2;   // TYPE(1) + ADDR(2)
            }
        }
    }
    
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        free(typeByteCount);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t pos = 0;
    payload[pos++] = (uint8_t)count; 
    
    for (int i = 0; i < count; i++) {
        uint32_t deviceType = items[i].deviceType;
        
        if (items[i].isBit) {
            // Bit device: 1-byte type code
            payload[pos++] = deviceType & 0xFF;
        } else {
            // Register device: handle 1, 2, or 3 byte type codes
            if (typeByteCount[i] == 3) {
                // 3-byte code: high, middle, low
                payload[pos++] = (deviceType >> 16) & 0xFF;
                payload[pos++] = (deviceType >> 8) & 0xFF;
                payload[pos++] = deviceType & 0xFF;
            } else if (typeByteCount[i] == 2) {
                // 2-byte code: high, low
                payload[pos++] = (deviceType >> 8) & 0xFF;
                payload[pos++] = deviceType & 0xFF;
            } else {
                // 1-byte code
                payload[pos++] = deviceType & 0xFF;
            }
        }
        // Address (2 bytes)
        payload[pos++] = (items[i].address >> 8) & 0xFF;
        payload[pos++] = items[i].address & 0xFF;
    }
    
    debug_print_frame("DEBUG: Random Read payload", payload, payloadLen);
    
    // Build query frame
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_RANDOM_READ, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        free(typeByteCount);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    debug_print_frame("DEBUG: Random Read frame", frame, frameLen);
    
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        free(typeByteCount);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[4096];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        free(typeByteCount);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    debug_print_frame("DEBUG: Random Read response", response, received);
    
    // Parse response
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        free(typeByteCount);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        free(typeByteCount);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse results from response data
    size_t dataPos = 0;
    for (int i = 0; i < count && dataPos < dataLen; i++) {
        int dataSize = 1;  // Default 1 byte for bits
        
        if (!items[i].isBit) {
            uint32_t deviceType = items[i].deviceType;
            if (deviceType == 0x4444 || deviceType == 0x4452 || deviceType == 0x4446) {
                dataSize = 4;  // 32-bit registers
            } else if ((deviceType & 0xFF0000) != 0 && ((deviceType >> 16) & 0xFF) == 0x44) {
                dataSize = 4;  // 3-byte type codes (DWM, etc.) are 32-bit
            } else {
                dataSize = 2;  // 16-bit registers
            }
        }
        
        if (dataPos + dataSize <= dataLen) {
            results[i].success = 1;
            results[i].errorCode = 0;
            
            if (items[i].isBit) {
                results[i].value = data[dataPos];
            } else if (dataSize == 2) {
                results[i].value = (data[dataPos] << 8) | data[dataPos + 1];
            } else if (dataSize == 4) {
                results[i].value = ((uint32_t)data[dataPos] << 24) | 
                                   ((uint32_t)data[dataPos + 1] << 16) |
                                   ((uint32_t)data[dataPos + 2] << 8) | 
                                   data[dataPos + 3];
            }
            dataPos += dataSize;
        } else {
            results[i].success = 0;
            results[i].errorCode = 0xFF;
            results[i].value = 0;
        }
    }
    
    if (data) free(data);
    free(typeByteCount);
    LeaveCriticalSection(&client->mutex);
    return 0;
}
int plc_client_random_write(PlcClient* client, const RandomWriteItem* items, 
                            uint16_t count) {
    if (!client || !items) return -1;
    if (count == 0 || count > 32) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Format: NUM(1) + for each item: TYPE(x) + ADDR(2) + DATA(y)
    size_t payloadLen = 1;  
    
    for (int i = 0; i < count; i++) {
        if (items[i].isBit) {
            payloadLen += 1 + 2 + 1;  // TYPE(1) + ADDR(2) + DATA(1)
        } else {
            uint32_t deviceType = items[i].deviceType;
            int dataSize = 2;  
            int typeBytes = 1;
            
            // Determine data size and type byte count
            if (deviceType == 0x4444 || deviceType == 0x4452 || deviceType == 0x4446) {
                dataSize = 4;
                typeBytes = 1;
            } else if ((deviceType & 0xFF0000) != 0 && ((deviceType >> 16) & 0xFF) == 0x44) {
                dataSize = 4;
                typeBytes = 3;
            } else if ((deviceType & 0xFF00) != 0) {
                dataSize = 2;
                typeBytes = 2;
            } else {
                dataSize = 2;
                typeBytes = 1;
            }
            
            payloadLen += typeBytes + 2 + dataSize;
        }
    }
    
    // Build payload with NUM byte first
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    size_t pos = 0;
    payload[pos++] = (uint8_t)count; 
    
    for (int i = 0; i < count; i++) {
        uint32_t deviceType = items[i].deviceType;
        
        if (items[i].isBit) {
            // Bit device: 1-byte type code
            payload[pos++] = deviceType & 0xFF;
            // Address (2 bytes)
            payload[pos++] = (items[i].address >> 8) & 0xFF;
            payload[pos++] = items[i].address & 0xFF;
            payload[pos++] = items[i].value ? 0x01 : 0x00;
        } else {
            int dataSize = 2;
            int typeBytes = 1;
            
            if (deviceType == 0x4444 || deviceType == 0x4452 || deviceType == 0x4446) {
                dataSize = 4;
                typeBytes = 1;
            } else if ((deviceType & 0xFF0000) != 0 && ((deviceType >> 16) & 0xFF) == 0x44) {
                dataSize = 4;
                typeBytes = 3;
            } else if ((deviceType & 0xFF00) != 0) {
                dataSize = 2;
                typeBytes = 2;
            } else {
                dataSize = 2;
                typeBytes = 1;
            }
            
            if (typeBytes == 3) {
                payload[pos++] = (deviceType >> 16) & 0xFF;
                payload[pos++] = (deviceType >> 8) & 0xFF;
                payload[pos++] = deviceType & 0xFF;
            } else if (typeBytes == 2) {
                payload[pos++] = (deviceType >> 8) & 0xFF;
                payload[pos++] = deviceType & 0xFF;
            } else {
                payload[pos++] = deviceType & 0xFF;
            }
            
            // Address (2 bytes)
            payload[pos++] = (items[i].address >> 8) & 0xFF;
            payload[pos++] = items[i].address & 0xFF;
            
            // Data
            if (dataSize == 2) {
                payload[pos++] = (items[i].value >> 8) & 0xFF;
                payload[pos++] = items[i].value & 0xFF;
            } else {  // dataSize == 4
                payload[pos++] = (items[i].value >> 24) & 0xFF;
                payload[pos++] = (items[i].value >> 16) & 0xFF;
                payload[pos++] = (items[i].value >> 8) & 0xFF;
                payload[pos++] = items[i].value & 0xFF;
            }
        }
    }
    
    debug_print_frame("DEBUG: Random Write payload", payload, payloadLen);
    
    // Build query frame
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_RANDOM_WRITE, 
                                      payload, payloadLen, &frame);
    free(payload);
    
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    debug_print_frame("DEBUG: Random Write frame", frame, frameLen);
    
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[256];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    debug_print_frame("DEBUG: Random Write response", response, received);
    
    // Parse response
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
// ==================== PLC Control Functions Implementation ====================

int plc_client_get_system_status(PlcClient* client, PlcSystemStatus* status) {
    if (!client || !status) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // CMD 40H has no additional data in payload
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_SYSTEM_STATUS, 
                                      NULL, 0, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Send frame
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[256];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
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
    
    // Parse status bytes (3 bytes according to Fatek manual)
    if (dataLen >= 3) {
        uint8_t status1 = data[0];  // PLC Status 1
        uint8_t status2 = data[1];  // PLC Status 2 (reserved)
        uint8_t status3 = data[2];  // PLC Status 3 (reserved)
        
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
    
    // Build payload: CTRL(1) - 0x00=STOP, 0x01=RUN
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
    
    // Send frame
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[256];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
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
                                 uint16_t address, DiscreteControlAction action) {
    if (!client) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Build payload: CTRL(1) + TYPE(1) + ADDR(2)
    uint8_t payload[4];
    payload[0] = (uint8_t)action;      // Control action (0x01-0x04)
    payload[1] = deviceType;            // Device type (X,Y,M,S,T,C)
    payload[2] = (address >> 8) & 0xFF; // Address high byte
    payload[3] = address & 0xFF;        // Address low byte
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_SINGLE_DISCRETE, 
                                      payload, 4, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Send frame
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[256];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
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

// ====================Type Conversion=====================================
// Helper: Convert 2 registers (4 bytes) to float
static float bytes_to_float(uint8_t* bytes) {
    uint32_t temp = (bytes[0] << 24) | (bytes[1] << 16) | 
                    (bytes[2] << 8) | bytes[3];
    float result;
    memcpy(&result, &temp, sizeof(float));
    return result;
}

// Helper: Convert float to 4 bytes
static void float_to_bytes(float value, uint8_t* bytes) {
    uint32_t temp;
    memcpy(&temp, &value, sizeof(float));
    bytes[0] = (temp >> 24) & 0xFF;
    bytes[1] = (temp >> 16) & 0xFF;
    bytes[2] = (temp >> 8) & 0xFF;
    bytes[3] = temp & 0xFF;
}

int plc_client_read_typed(PlcClient* client, const char* address,
                          DataType type, void* outValue) {
    if (!client || !address || !outValue) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    // First, read raw 16-bit value(s)
    ParsedAddress parsed;
    if (parse_plc_address(address, &parsed) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (type == DATA_TYPE_AUTO) {
        // Auto-detect based on device type
        if (parsed.isBitDevice) {
            type = DATA_TYPE_BIT;
        } else {
            type = DATA_TYPE_WORD;  // Default for registers
        }
    }
    
    int result = -1;
    
    if (type == DATA_TYPE_BIT) {
        // Bit device read
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)parsed.deviceType,
                                                   parsed.address, &bitValue);
        if (result == 0) {
            *(uint8_t*)outValue = bitValue;
        }
        LeaveCriticalSection(&client->mutex);
        return result;
    }
    
    // Register read for all other types
    if (type == DATA_TYPE_WORD || type == DATA_TYPE_INT) {
        uint16_t value;
        result = plc_client_read_register(client, parsed.address, &value);
        if (result == 0) {
            if (type == DATA_TYPE_WORD) {
                *(uint16_t*)outValue = value;
            } else { // DATA_TYPE_INT - signed
                *(int16_t*)outValue = (int16_t)value;
            }
        }
        LeaveCriticalSection(&client->mutex);
        return result;
    }
    
    // 32-bit types: read 2 consecutive registers
    if (type == DATA_TYPE_DWORD || type == DATA_TYPE_DINT || type == DATA_TYPE_FLOAT) {
        uint16_t highReg, lowReg;
        result = plc_client_read_register(client, parsed.address, &highReg);
        if (result != 0) {
            LeaveCriticalSection(&client->mutex);
            return result;
        }
        result = plc_client_read_register(client, parsed.address + 1, &lowReg);
        if (result != 0) {
            LeaveCriticalSection(&client->mutex);
            return result;
        }
        
        uint8_t bytes[4];
        bytes[0] = (highReg >> 8) & 0xFF;
        bytes[1] = highReg & 0xFF;
        bytes[2] = (lowReg >> 8) & 0xFF;
        bytes[3] = lowReg & 0xFF;
        
        if (type == DATA_TYPE_DWORD) {
            uint32_t res = (bytes[0] << 24) | (bytes[1] << 16) |
                           (bytes[2] << 8) | bytes[3];
            *(uint32_t*)outValue = res;
        } else if (type == DATA_TYPE_DINT) {
            uint32_t temp = (bytes[0] << 24) | (bytes[1] << 16) |
                            (bytes[2] << 8) | bytes[3];
            *(int32_t*)outValue = (int32_t)temp;
        } else { // DATA_TYPE_FLOAT
            *(float*)outValue = bytes_to_float(bytes);
        }
        LeaveCriticalSection(&client->mutex);
        return 0;
    }
    
    LeaveCriticalSection(&client->mutex);
    return -1; // Unsupported type
}

// ==================== Read Enable Status Implementation (CMD 43H) ====================

int plc_client_read_enable_status(PlcClient* client, uint8_t deviceType,
                                   uint16_t startAddress, uint16_t count,
                                   uint8_t* enabled) {
    // Parameter validation
    if (!client || !enabled) return -1;
    if (count == 0 || count > 256) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Build payload: NUM(1) + TYPE(1) + ADDR(2)
    // According to Fatek manual CMD 43H format
    uint8_t payload[4];
    payload[0] = (uint8_t)count;                // Number of points
    payload[1] = deviceType;                    // Device type (X,Y,M,S,T,C)
    payload[2] = (startAddress >> 8) & 0xFF;    // Address high byte
    payload[3] = startAddress & 0xFF;           // Address low byte
    
    // Build query frame
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_READ_ENABLE, 
                                      payload, 4, &frame);
    if (frameLen < 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Send frame to PLC
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    // Receive response
    uint8_t response[1024];
    size_t received = 0;
    if (tcp_receive(&client->conn, response, sizeof(response), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse response
    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    
    if (fatek_parse_response(response, received, &stationId, &command, 
                              &error, &data, &dataLen) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Check for PLC error
    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Copy enable status values (1 byte per point)
    // 0x00 = ENABLE, 0x01 = DISABLE (per Fatek manual)
    for (int i = 0; i < count && i < (int)dataLen; i++) {
        // Convert: 0x00=ENABLE -> 1, 0x01=DISABLE -> 0
        enabled[i] = (data[i] == 0x00) ? 1 : 0;
    }
    
    if (data) free(data);
    LeaveCriticalSection(&client->mutex);
    return 0;
}

// ==================== Loopback Test Implementation (CMD 4EH) ====================

int plc_client_loopback_test(PlcClient* client, const uint8_t* testData,
                              size_t dataLen, uint8_t* response, size_t* responseLen) {
    if (!client || !testData || !response || !responseLen) return -1;
    if (dataLen == 0 || dataLen > 256) return -1;
    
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
    
    debug_print_frame("DEBUG: Loopback frame", frame, frameLen);
    
    if (tcp_send(&client->conn, frame, frameLen) != frameLen) {
        free(frame);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    free(frame);
    
    uint8_t recvBuffer[512];
    size_t received = 0;
    if (tcp_receive(&client->conn, recvBuffer, sizeof(recvBuffer), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    debug_print_frame("DEBUG: Loopback response", recvBuffer, received);
    if (received >= 6) {
        // Verify response header
        if (recvBuffer[0] != FATEK_RESPONSE_HEADER || recvBuffer[1] != FATEK_PROTOCOL_ID) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        
        uint16_t respPayloadLen = (recvBuffer[2] << 8) | recvBuffer[3];    
        size_t dataOffset = 4 + 2;  
        
        if (received > dataOffset && respPayloadLen > 0) {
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

int plc_client_read_string(PlcClient* client, const char* address, uint32_t* value) {
    if (!client || !address || !value) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    // Parse the address
    ParsedAddress parsed;
    if (parse_plc_address(address, &parsed) != 0 || !parsed.isValid) {
        client->lastError = -1;
        strcpy(client->errorString, parsed.errorMsg);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    // Route to appropriate read function
    if (parsed.isBitDevice) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)parsed.deviceType,
                                                   parsed.address, &bitValue);
        if (result == 0) {
            *value = bitValue;
        }
    } else {
        uint16_t regValue;
        // For 16-bit registers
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
    
    // Parse the address
    ParsedAddress parsed;
    if (parse_plc_address(address, &parsed) != 0 || !parsed.isValid) {
        client->lastError = -1;
        strcpy(client->errorString, parsed.errorMsg);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    // Route to appropriate write function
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
    if (!client || !addresses || !values || count <= 0) return -1;
    if (count > 64) return -1;  // Limit batch size
    
    EnterCriticalSection(&client->mutex);
    
    // For now, implement as sequential reads
    // In production, optimize with CMD 48H (Random Read)
    for (int i = 0; i < count; i++) {
        // Need to release mutex for each call to avoid deadlock
        // But we're already holding it, so the inner functions will re-enter
        // This is fine because CRITICAL_SECTION allows re-entrancy from same thread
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
    if (!client || !addresses || !values || count <= 0) return -1;
    if (count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    // For now, implement as sequential writes
    // In production, optimize with CMD 49H (Random Write)
    for (int i = 0; i < count; i++) {
        if (plc_client_write_string(client, addresses[i], values[i]) != 0) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
    }
    
    LeaveCriticalSection(&client->mutex);
    return 0;
}

// ==================== Connection and Error Callback Implementation ====================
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

// =========================================================================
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
        client->conn.timeoutMs = timeoutMs;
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