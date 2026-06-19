# fatek_protocol.h - Protocol Frame Builder/Parser

[![Version](https://img.shields.io/badge/version-1.0.4-blue)]()
**File:** `fatek_protocol.h` / `fatek_protocol.c` |  **Module:** [`packet_maker`](packet_maker.md)

## Overview

This module implements the complete Fatek binary protocol frame building and parsing. It handles all 11 command codes (40H through 4EH) used for M-PLC communication.

## 📁 Related Examples
> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
```

| Example | Description |
|---------|-------------|
| `test_protocol.c` | Protocol frame builder/parser validation |
| `test_control.c` | PLC control commands frame building |
| `test_discrete.c` | Discrete operations frame building |
| `test_random.c` | Random mixed access frame building |
| `test_enable_loopback.c` | Enable status and loopback frame building |

## Protocol Constants

```c
#define FATEK_QUERY_HEADER      0x51   // Query frame start
#define FATEK_RESPONSE_HEADER   0x52   // Response frame start
#define FATEK_PROTOCOL_ID       0x10   // Protocol identifier
#define FATEK_TERMINATOR_HIGH   0x55   // End of frame marker
#define FATEK_TERMINATOR_LOW    0xAA   // End of frame marker
```

## Command Codes
```c
typedef enum {
    CMD_SYSTEM_STATUS   = 0x40,   // Read PLC system status
    CMD_RUN_STOP        = 0x41,   // Control RUN/STOP
    CMD_SINGLE_DISCRETE = 0x42,   // Single point control
    CMD_READ_ENABLE     = 0x43,   // Read enable/disable status
    CMD_READ_DISCRETE   = 0x44,   // Read multiple discrete points
    CMD_WRITE_DISCRETE  = 0x45,   // Write multiple discrete points
    CMD_READ_REGISTER   = 0x46,   // Read register values
    CMD_WRITE_REGISTER  = 0x47,   // Write register values
    CMD_RANDOM_READ     = 0x48,   // Mixed random read
    CMD_RANDOM_WRITE    = 0x49,   // Mixed random write
    CMD_LOOPBACK        = 0x4E    // Communication test
} FatekCommand;
```

## Error Codes
```c
typedef enum {
    ERR_NO_ERROR                = 0x00,   // Success
    ERR_ILLEGAL_VALUE           = 0x02,   // Value out of range
    ERR_ILLEGAL_FORMAT          = 0x04,   // Invalid command format
    ERR_CHECKSUM_ERROR          = 0x05,   // Ladder checksum error
    ERR_ID_MISMATCH             = 0x06,   // PLC ID mismatch
    ERR_SYNTAX_ERROR            = 0x07,   // Ladder syntax error
    ERR_FUNCTION_NOT_SUPPORTED  = 0x09,   // Command not supported
    ERR_ILLEGAL_ADDRESS         = 0x0A    // Address out of bounds
} FatekErrorCode;
```
---
## Function Reference
### Frame Building
[`fatek_build_query()`](fatek_protocol.md#fatek_build_query)

```c
int fatek_build_query(uint8_t stationId, uint8_t command, 
                      const uint8_t* data, size_t dataLen,
                      uint8_t** outFrame);
```
| Parameter	    |   Type	        |Description|
|---------------|-------------------|------------|
| stationId	    |   uint8_t	        |PLC station number (1-254, 0 for broadcast)|
| command	    |   uint8_t	        |Command code (see FatekCommand)|
| data	        |   const uint8_t*	|Payload data (NULL if none)|
| dataLen	    |   size_t	        |Length of payload data|
| outFrame	    |   uint8_t**	    |Output pointer for allocated |frame

| Return	|Description|
|-----------|-----------|
| int	    |Frame length on success, -1 on error|

**Note**: **Caller must free `*outFrame` using `free().`*

---
### Frame Parsing
[`fatek_parse_response()`](fatek_protocol.md#fatek_parse_response)

```c
int fatek_parse_response(const uint8_t* frame, size_t frameLen,
                         uint8_t* outStationId, uint8_t* outCommand,
                         uint8_t* outError, uint8_t** outData, 
                         size_t* outDataLen);
```

| Parameter	    |     Type	        |        Description|
|---------------|-------------------|-------------------|
| frame	        |  const uint8_t*	|    Received response frame|
| frameLen	    |    size_t	        |    Length of received frame|
| outStationId	|    uint8_t*	    |    Output: PLC station number|
| outCommand	|    uint8_t*	    |    Output: Echoed command code|
| outError	    |    uint8_t*	    |    Output: Error code (0=success)|
| outData	    |    uint8_t**	    |    Output: Allocated response data|
| outDataLen	|    size_t*	    |    Output: Length of response data|

| Return    |	Description |
|-----------|---------------|
| int	    | 0 on success, -1 on error|

---

### CRC Utilities
[`fatek_calculate_crc()`](fatek_protocol.md#fatek_calculate_crc)

```c
uint16_t fatek_calculate_crc(const uint8_t* data, size_t len);
```
| Parameter    | 	Type	       |Description|
|--------------|--------------------|----------|
| `data`       | const uint8_t*	   |Input data for CRC calculation|
| `len`	       |    size_t	       |Length of data|

| Return	 | Description|
|------------|------------|
| `uint16_t` | CRC16-Modbus checksum|

**Note**: **This is a wrapper around [`fatek_crc16_modbus()`](fatek_crc.md#implementation) for protocol use.*

[`fatek_verify_crc()`](fatek_protocol.md#)
```c
int fatek_verify_crc(const uint8_t* frame, size_t frameLen);
```

|Parameter     | 	Type	       |Description|
|--------------|------------------|------------|
|frame	       | const uint8_t*	   |Complete response frame|
|frameLen	   |    size_t	       |Frame length|

|Return	       |  Description|
|--------------|------------------|
|int	       |  1 if CRC valid, 0 if invalid|

---
### Error Handling
[`fatek_error_string()`](fatek_protocol.md)

```c
const char* fatek_error_string(uint8_t errorCode);
```
| Parameter	    |    Type	   | Description|
|---------------|--------------|------------|
| errorCode	    |   uint8_t	   |Error code from response|

| Return	    |   Description|
|---------------|----------------|
| const char*	|   Human-readable error description|

---
## Usage Example
```c
#include "fatek_protocol.h"

// Build query for system status
uint8_t* frame = NULL;
int frameLen = fatek_build_query(0x01, CMD_SYSTEM_STATUS, NULL, 0, &frame);

if (frameLen > 0) {
    // Send frame to PLC...
    free(frame);
}

// Parse response
uint8_t stationId, command, error;
uint8_t* data = NULL;
size_t dataLen = 0;

if (fatek_parse_response(response, responseLen, &stationId, &command, 
                          &error, &data, &dataLen) == 0) {
    if (error == ERR_NO_ERROR) {
        // Process data
    } else {
        printf("Error: %s\n", fatek_error_string(error));
    }
    if (data) free(data);
}
```

## Frame Structure Diagrams
### Query Frame (CMD 40H - System Status)

Offset | 0    | 1    | 2-3    | 4    | 5    | 6-...| n-4  | n-2  | n-1
-------|------|------|--------|------|------|------|------|------|-----
Value  | 0x51 | 0x10 | Length | STN  | 0x40 | (none) | CRC-H | CRC-L | 0x55AA

### Response Frame (CMD 40H - System Status)

Offset | 0    | 1    | 2-3    | 4    | 5    | 6    | 7-9  | ... | n-4  | n-2  | n-1
-------|------|------|--------|------|------|------|------|-----|------|------|-----
Value  | 0x52 | 0x10 | 0x0006 | STN  | 0x40 | ERR  | STATUS(3) | CRC-H | CRC-L | 0x55AA

## see Also
- [`CRC Module`](fatek_crc.md) - CRC16-Modbus implementation
- [`Address Parser`](address_parser.md) - Device address parsing
- [`Client Library`](../client_lib/plc_client.md) - High-level C API

---
## Detailed Function Documentation
### `fatek_build_query()`

```c
int fatek_build_query(uint8_t stationId, uint8_t command, 
                      const uint8_t* data, size_t dataLen,
                      uint8_t** outFrame){

    if (outFrame == NULL) return -1;
    if (stationId == 0 || stationId > 254) return -1;
    
    // Calculate payload: STN(1) + CMD(1) + DATA(n)
    size_t payloadLen = 2 + dataLen;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;
    ......

    free(payload);
    *outFrame = frame;
    return (int)frameLen;
    }
```
### Purpose
- Constructs a complete query frame ready to send to the PLC. This function handles:
    -   Header and protocol ID insertion
    -   Payload assembly (STN + CMD + DATA)
    -   Length field calculation
    -   CRC16-Modbus calculation over Length + Payload
    -   Terminator (0x55AA) appending

### Parameters - Detailed
| Parameter	    |Details|
|---------------|-------|
| `stationId`	    |PLC station address (1-254). Use 0 for broadcast commands (no response expected).|
| `command`	    |Command code from `FatekCommand` enum (0x40-0x4E).|
| `data`	        |Pointer to command-specific payload. Can be NULL if no data required.|
| `dataLen`	    |Number of bytes in data buffer. Must be 0 if data is NULL.|
| `outFrame`	    |Pointer that receives the allocated frame buffer. Caller must free this memory.|

### Return Value
- **Success**: Frame length in bytes (> 0)
- **Error**: -1 (invalid parameters or memory allocation failure)

### Implementation Steps
| Step	| Operation|
|-------|----------|
| 1	    | Validate stationId (1-254) and outFrame|
| 2	    | Allocate payload buffer: STN(1) + CMD(1) + DATA(n)|
| 3	    | Copy stationId and command|
| 4	    | Copy data if provided|
| 5	    | Calculate CRC over Length(2) + Payload|
| 6	    | Allocate final frame: Header(1) + ID(1) + Length(2) + Payload + CRC(2) + Terminator(2)|
| 7	    | Assemble all components in correct order|
| 8	    | Return frame length|
---

## Example: Build System Status Query
```c
uint8_t* frame = NULL;
int len = fatek_build_query(0x01, CMD_SYSTEM_STATUS, NULL, 0, &frame);

// Expected frame: 51 10 00 02 01 40 [CRC] 55 AA
//                 Head ID Len  STN CMD CRC Term

printf("Frame length: %d\n", len);  // Should be 2+2+2+2+2? = 10 bytes
```

### Memory Management
```c
uint8_t* frame = NULL;
int len = fatek_build_query(1, CMD_SYSTEM_STATUS, NULL, 0, &frame);

if (len > 0) {
    // Use frame...
    send(frame, len);
    
    // IMPORTANT: Free allocated memory
    free(frame);
}
```

### Error Conditions
| Condition	                            |   Return Value  |
|---------------------------------------|-----------------|
| outFrame == NULL	                    |       -1|
| stationId == 0 (broadcast allowed)	|   Valid (0 is allowed)|
| stationId > 254	                    |       -1|
| Memory allocation failure	            |       -1|

### Related Functions
- [`fatek_parse_response()`](fatek_protocol.md#fatek_parse_response)- Parse PLC's response
- [`fatek_calculate_crc()`](fatek_protocol.md#fatek_calculate_crc) - CRC calculation

---
## Detailed Function Documentation
### `fatek_parse_response()`

```c
int fatek_parse_response(const uint8_t* frame, size_t frameLen,
                         uint8_t* outStationId, uint8_t* outCommand,
                         uint8_t* outError, uint8_t** outData, 
                         size_t* outDataLen){
    if (!frame || frameLen < 9) return -1;
    
    if (frame[0] != FATEK_RESPONSE_HEADER) return -1;
    if (frame[1] != FATEK_PROTOCOL_ID) return -1;
    
    if (frame[frameLen - 2] != FATEK_TERMINATOR_HIGH ||
        frame[frameLen - 1] != FATEK_TERMINATOR_LOW) {
        return -1;
    }
    // full code implementation in File: fatek_protocol.c
    }
```
### Purpose
- Parses a response frame received from the PLC. Extracts:
    -   Station ID (echoed from query)
    -   Command code (echoed)
    -   Error code (0 = success, non-zero = error)
    -   Response data payload
    -   Data length

### Parameters - Detailed
| Parameter	        |Details|
|---------------|-----------|
| frame	            |Complete response frame including header, ID, length, payload, CRC, terminator|
| frameLen	        |Total length of the response frame|
| outStationId	    |Output: Station number from PLC (can be NULL)|
| outCommand	    |Output: Command code echoed by PLC (can be NULL)|
| outError	        |Output: Error code (0x00 = success). See FatekErrorCode (can be NULL)|
| outData	        |Output: Pointer to allocated response data. Caller must free. Set to NULL if no data|
| outDataLen	    |Output: Length of response data in bytes (can be NULL)|

### Return Value
- **Success**: 0
- **Error**: -1 (invalid frame, wrong header, wrong terminator)

### Frame Validation Checks
| Check	        | Condition|
|---------------|-----------|
| Header	    | Must be 0x52|
| Protocol ID	| Must be 0x10|
| Terminator	| Must end with 0x55AA|
| Length field	| Must match actual frame size|
---

## Example: Parse System Status Response
```c
// Received frame (example)
uint8_t response[] = {
    0x52, 0x10, 0x00, 0x06,  // Header, ID, Length=6
    0x01, 0x40, 0x00,        // STN=1, CMD=40H, ERR=0
    0x29, 0x00, 0x00,        // Status bytes
    0x00, 0x00,              // CRC placeholder
    0x55, 0xAA               // Terminator
};

uint8_t stationId, command, error;
uint8_t* data = NULL;
size_t dataLen = 0;

if (fatek_parse_response(response, sizeof(response), &stationId, 
                          &command, &error, &data, &dataLen) == 0) {
    
    printf("Station: %d, Command: 0x%02X, Error: 0x%02X\n", 
           stationId, command, error);
    
    if (error == 0 && dataLen >= 3) {
        uint8_t status1 = data[0];
        printf("RUN: %s\n", (status1 & 0x01) ? "YES" : "NO");
    }
    
    free(data);  // Always free if not NULL
}
```

### Memory Management Warning
```c
// ALWAYS free outData if it was allocated
if (data) {
    free(data);
}
```

### Error Codes from PLC
| Error	                    | Value	       |     Meaning|
|---------------------------|--------------|------------|
| ERR_NO_ERROR	            | 0x00	       | Operation successful|
| ERR_ILLEGAL_VALUE	        | 0x02	       | Value out of valid range|
| ERR_ILLEGAL_FORMAT	        | 0x04	   | Command format invalid|
| ERR_CHECKSUM_ERROR	        | 0x05	   | Ladder checksum error|
| ERR_ID_MISMATCH	            | 0x06	   | Program ID mismatch|
| ERR_SYNTAX_ERROR	            | 0x07	   | Ladder syntax error|
| ERR_FUNCTION_NOT_SUPPORTED	| 0x09	   | Command not supported|
| ERR_ILLEGAL_ADDRESS	        | 0x0A	   | Address out of bounds|

### Related Functions
- [`fatek_error_string()`](fatek_protocol.md#fatek_error_string) - Convert error code to readable string
- [`fatek_verify_crc()`](fatek_protocol.md#fatek_verify_crc) - Validate frame CRC

---
## Detailed Function Documentation
### `fatek_calculate_crc()`

### Purpose
- Public wrapper around [`fatek_crc16_modbus()`](fatek_crc.md#implementation) for protocol use. Provides the same CRC16-Modbus calculation.

### Implementation
```c
uint16_t fatek_calculate_crc(const uint8_t* data, size_t len) {
    return fatek_crc16_modbus(data, len);
}
```

### Usage
```c
uint8_t buffer[] = {0x00, 0x02, 0x01, 0x40};
uint16_t crc = fatek_calculate_crc(buffer, sizeof(buffer));
// crc = 0xA184
```

## See Also
[`fatek_crc16_modbus()`](fatek_crc.md#implementation) - Core implementation

---
## Detailed Function Documentation
### `fatek_verify_crc()`

```c
int fatek_verify_crc(const uint8_t* frame, size_t frameLen) {
    if (!frame || frameLen < 9) return 0;
    
    size_t crcDataLen = 2 + ((frame[2] << 8) | frame[3]);
    uint8_t* crcData = (uint8_t*)malloc(crcDataLen);
    
    // full code implementation in File: fatek_protocol.c
    // Received CRC is high byte first
    uint16_t receivedCrc = frame[frameLen - 4] | (frame[frameLen - 3] << 8);
    return (calculatedCrc == receivedCrc);
}
```
### Purpose
-   Verifies that the CRC in a received frame matches the calculated CRC over Length + Payload.

#### Parameters
| Parameter	    | Description |
|---------------|-------------|
| `frame`	    | Complete response frame|
| `frameLen`	| Total frame length|

### Return Value
- **1** - CRC is valid
- **0** - CRC is invalid or frame too short

### Implementation Steps
| Step	| Operation|
|-------|----------|
| 1	    | Verify frame length >= 9 bytes|
| 2	    | Extract Length field from bytes 2-3|
| 3	    | Calculate CRC over Length + Payload|
| 4	    | Extract received CRC from frame|
| 5	    | Compare calculated vs received|

### Example
```c
uint8_t response[256];
size_t received = receive(response, sizeof(response));

if (fatek_verify_crc(response, received)) {
    printf("CRC valid, processing response...\n");
} else {
    printf("CRC invalid! Discarding frame.\n");
}
```
---
## Detailed Function Documentation
### `fatek_error_string()`

```c
const char* fatek_error_string(uint8_t errorCode) {
    switch (errorCode) {
        case ERR_NO_ERROR:                 return "No error";
        case ERR_ILLEGAL_VALUE:            return "Illegal value";
        case ERR_ILLEGAL_FORMAT:           return "Illegal format";
        case ERR_CHECKSUM_ERROR:           return "Checksum error";
        case ERR_ID_MISMATCH:              return "ID mismatch";
        case ERR_SYNTAX_ERROR:             return "Syntax error";
        case ERR_FUNCTION_NOT_SUPPORTED:   return "Function not supported";
        case ERR_ILLEGAL_ADDRESS:          return "Illegal address";
        default:                           return "Unknown error";
    }
}
```
### Error Code Mapping

| Code	| String Returned| 
|-------|----------------|
| 0x00	| "No error"| 
| 0x02	| "Illegal value"| 
| 0x04	| "Illegal format"| 
| 0x05	| "Checksum error"| 
| 0x06	| "ID mismatch"| 
| 0x07	| "Syntax error"| 
| 0x09	| "Function not supported"| 
| 0x0A	| "Illegal address"| 
| other	| "Unknown error"| 

### Usage Example
```c
uint8_t errorCode;
fatek_parse_response(frame, frameLen, NULL, NULL, &errorCode, NULL, NULL);

if (errorCode != ERR_NO_ERROR) {
    printf("PLC Error: %s\n", fatek_error_string(errorCode));
}
```

## Version History
| Version	| Date	    | Changes|
|-----------|-----------|---------| 
| 1.0.3	| 2026-06-15	| Complete documentation with detailed function descriptions| 
| 1.0.0	| 2024-12-23	| Initial implementation| 
