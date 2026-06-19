# fatek_crc.h - CRC16-Modbus Calculation

[![Version](https://img.shields.io/badge/version-1.0.3-blue)]()
**File:** `fatek_crc.h` / `fatek_crc.c` | **Module:** [`packet_maker`](packet_maker.md)

## Overview

This module provides CRC16-Modbus checksum calculation for M-PLC protocol frames. The CRC is used to verify data integrity during communication between the master (PC) and slave (PLC).

## 📁 Related Examples

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
```

| Example | Description |
|---------|-------------|
| `test_crc.c`| CRC16-Modbus validation and calculation test |

## Why CRC16-Modbus?

The Fatek M-Series PLC protocol uses the standard CRC16-Modbus algorithm with:
- **Initial Value:** `0xFFFF`
- **Polynomial:** `0xA001` (reversed 0x8005)
- **Byte Order:** High byte first in the frame

## Function Reference
### [`fatek_crc16_modbus()`](fatek_crc.md#fatek_crc16_modbus-1)
```c
uint16_t fatek_crc16_modbus(const uint8_t* data, size_t len);
```
| Parameter	  |     Type	        |Description|
|-------------|---------------------|------------|
| data	      | const uint8_t*	    |Pointer to input data buffer|
| len	      |   size_t	        |Length of data in bytes|

| Return	    |         Description|
|---------------|-----------------------------------|
| uint16_t	    |   Calculated CRC16 value (internal representation)|

Note: **The returned value is in internal format. When building frames, the protocol requires High byte first, then Low byte.*

### Usage Example
```c
#include "fatek_crc.h"

uint8_t testData[] = {0x00, 0x02, 0x01, 0x40};
uint16_t crc = fatek_crc16_modbus(testData, sizeof(testData));

// For protocol frame: High byte first
uint8_t crcHigh = (crc >> 8) & 0xFF;
uint8_t crcLow = crc & 0xFF;

printf("CRC: 0x%04X\n", crc);
printf("Frame order: %02X %02X\n", crcHigh, crcLow);
```
---
### Algorithm Details
The CRC calculation follows these steps:

1. Initialize CRC variable to 0xFFFF

2. For each byte in the data:
    - XOR the byte with the lower byte of CRC
    - For each of 8 bits:
        - If LSB is 1: Right shift by 1, then XOR with 0xA001
        - If LSB is 0: Right shift by 1

3. Return the final CRC value

### Protocol Frame Integration
The CRC is calculated over:

```
Length (2 bytes) + Payload (n bytes)
```
In the final frame, CRC is placed before the terminator:

```
[Header][ID][Length][Payload][CRC-High][CRC-Low][0x55][0xAA]
```

## See Also
- [`fatek_build_query()`](fatek_protocol.md/#fatek_build_query) - Automatically calculates CRC for query frames
- [`fatek_verify_crc()`](fatek_protocol.md/#fatek_verify_crc) - Verifies CRC in received frames

---
## Source File - Detailed Description
### `fatek_crc16_modbus()`
```c
uint16_t fatek_crc16_modbus(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i];
        
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc = crc >> 1;
            }
        }
    }
    
    return crc;
}
```
## Step-by-Step Execution
| Step   |	Operation	                  | Example|
|--------|--------------------------------|---------|
| 1   	 | Initialize `crc = 0xFFFF`        | 	`0xFFFF`|
| 2	     | For each byte: XOR with crc	  | `0xFFFF ^ 0x00 = 0xFFFF`|
| 3	     | For 8 bits: Check LSB	      |    If LSB=1, shift and XOR with 0xA001|
| 4	     | After all bytes processed	  |    Return final CRC|

### Example Calculation
```
Input: data = `{0x00, 0x02, 0x01, 0x40}`, len = 4
Expected Output: `0xA184` (internal) → Frame order: 0xA1 (High), 0x84 (Low)
```
---
### Performance Note
- This function processes 8 bit operations per byte. For large payloads (up to 256 bytes), execution time is negligible (~microseconds).

#### Related Functions
- [fatek_verify_crc()](fatek_protocol.md/#fatek_verify_crc) - Validates CRC in received frame 
- [fatek_build_query()](fatek_protocol.md/#fatek_build_query) - Automatically calls this function

## Version History
| Version	|Date	         |Changes |
|-----------|----------------|--------|
| 1.0.3	    |2026-06-15	     |Documentation update|
| 1.0.0	    |2024-12-23	     |Initial implementation|
