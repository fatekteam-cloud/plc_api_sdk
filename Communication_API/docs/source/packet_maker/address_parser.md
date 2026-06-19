# address_parser.h - PLC Address String Parser

[![Version](https://img.shields.io/badge/version-1.0.4-blue)]()
**File:** `address_parser.h` / `address_parser.c` | **Module:** [`packet_maker`](packet_maker.md)

## Overview
This module parses PLC address strings (e.g., "D100", "Y10", "DD200") into device type codes and numeric addresses. It supports **all 28 Fatek M-Series device types**.

## 📁 Related Examples
> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
```

| Example | Description |
|---------|-------------|
| `test_address_parser.c` | Complete address parser test for all 28 device types |
| `test_real_plc.c` | Real PLC test using address parsing |
| `full_test.c` | Complete hardware test with all device types |

## Supported Device Types

### Bit Devices (6 types)

| Device | Code | Description | Address Range |
|--------|------|-------------|---------------|
| X | 0x58 | Input bit | 0-255 |
| Y | 0x59 | Output bit | 0-255 |
| M | 0x4D | Internal relay | 0-4095 |
| S | 0x53 | Step relay | 0-1023 |
| T | 0x54 | Timer contact | 0-255 |
| C | 0x43 | Counter contact | 0-255 |

### 16-bit Registers (3 types)

| Device | Code | Description | Address Range |
|--------|------|-------------|---------------|
| D | 0x44 | Data register | 0-4095 |
| R | 0x52 | General register | 0-4095 |
| F | 0x46 | File register | 0-4095 |

### 16-bit Word Devices (8 types)

| Device | Code | Description | Address Range |
|--------|------|-------------|---------------|
| WX | 0x5758 | Word input | 0-255 |
| WY | 0x5759 | Word output | 0-255 |
| WM | 0x574D | Word internal | 0-4095 |
| WS | 0x5753 | Word step | 0-1023 |
| WT | 0x5754 | Word timer | 0-255 |
| WC | 0x5743 | Word counter | 0-255 |
| RT | 0x5254 | Retentive timer | 0-255 |
| RC | 0x5243 | Retentive counter | 0-255 |

### 32-bit Registers (3 types)

| Device | Code | Description | Address Range |
|--------|------|-------------|---------------|
| DD | 0x4444 | Double data | 0-4095 |
| DR | 0x4452 | Double register | 0-4095 |
| DF | 0x4446 | Double file | 0-4095 |

### Extended 32-bit Devices (8 types)

| Device | Code | Description | Address Range |
|--------|------|-------------|---------------|
| DWX | 0x445758 | Double word input | 0-255 |
| DWY | 0x445759 | Double word output | 0-255 |
| DWM | 0x44574D | Double word internal | 0-4095 |
| DWS | 0x445753 | Double word step | 0-1023 |
| DWT | 0x445754 | Double word timer | 0-255 |
| DWC | 0x445743 | Double word counter | 0-255 |
| DRT | 0x445254 | Double retentive timer | 0-255 |
| DRC | 0x445243 | Double retentive counter | 0-255 |

**Total: 28 Device Types**

## Data Structures

### `ParsedAddress`

```c
typedef struct {
    uint32_t deviceType;    // Device code (e.g., 0x44 for D)
    uint16_t address;       // Numeric address
    bool isBitDevice;       // true for X,Y,M,S,T,C
    bool isValid;           // true if parsing succeeded
    char errorMsg[256];     // Error description if invalid
} ParsedAddress;
```
---

## Function Reference
[`parse_plc_address()`](address_parser.md#parse_plc_address)
```c
int parse_plc_address(const char* addressStr, ParsedAddress* result);
```

| **Parameter**	  |     **Type**	            | **Description**|
|----------------|--------------------------|--------------------|
| `addressStr`|   `const char*`	        | Input address string (e.g., "D100")|
| `result`	  |   `ParsedAddress*`	    | Output structure with parsed data|

| **Return**	| **Description**|
|--------------|-----------------|
| int	    | 0 on success, -1 on error|
---

[`is_valid_plc_address()`](address_parser.md#is_valid_plc_address)
```c
bool is_valid_plc_address(const char* addressStr);
```

| Parameter	   |     Type	      |Description|
|--------------|------------------|-----------|
| addressStr   |  const char*	  |Input address string|

| Return	|Description|
|-----------|-----------|
| bool	    |true if address is valid, false otherwise|

---

[`get_device_type_name()`](address_parser.md#get_device_type_name)
```c
const char* get_device_type_name(uint32_t deviceType);
```

| Parameter	    | Type	    | Description|
|---------------|------------|-----------|
| `deviceType`	| `uint32_t`	| Device type code|

| Return	    | Description|
|---------------|------------|
| `const char*`	| String name of device type (e.g., "D", "DD")|

---
## Usage Examples
### Basic Parsing
```c
#include "address_parser.h"

ParsedAddress result;
if (parse_plc_address("D100", &result) == 0) {
    printf("Device: 0x%08X\n", result.deviceType);  // 0x44
    printf("Address: %d\n", result.address);        // 100
    printf("Is Bit: %s\n", result.isBitDevice ? "Yes" : "No");  // No
}
```

### All Device Types Example
```c
const char* testAddresses[] = {
    "X0", "Y10", "M100", "S5", "T255", "C100",
    "D100", "R500", "F200",
    "WX0", "WY10", "WM100", "WS50", "WT25", "WC75",
    "RT10", "RC20",
    "DD100", "DR200", "DF300",
    "DWX100", "DWY200", "DWM300", "DWS400", "DWT500", "DWC600",
    "DRT100", "DRC200"
};

ParsedAddress result;
for (int i = 0; i < 28; i++) {
    if (parse_plc_address(testAddresses[i], &result) == 0) {
        printf("%s → Type=0x%08X, Addr=%d, %s\n",
               testAddresses[i], result.deviceType, result.address,
               result.isBitDevice ? "Bit" : "Register");
    }
}
```
### Validation
```c
if (is_valid_plc_address("D100")) {
    printf("Valid address\n");
} else {
    printf("Invalid address\n");
}
```

### Getting Device Name
```c
uint32_t deviceType = 0x44;  // D register
printf("Device: %s\n", get_device_type_name(deviceType));  // "D"
```
### Parsing Logic
- The parser tries prefixes in this order:

|Priority	|Prefix Length	|Examples|
|-----------|---------------|---------|
|1st	    |3 characters	|DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC|
|2nd	    |2 characters	|DD, DR, DF, WS, WT, WC, RT, RC, WX, WY, WM|
|3rd	    |1 character	|X, Y, M, S, T, C, D, R, F|


### See Also
- [`Client Library`](../client_lib/plc_client.md) - Uses this parser for string address functions
- [`C++ Wrapper`](../cpp_wrapper/MPlcClient.md) - parseAddress() method

---

## Detailed Function Documentation
### `parse_plc_address()`

```c
int parse_plc_address(const char* addressStr, ParsedAddress* result)
{
    if (!addressStr || !result) return -1;
    
    // Initialize result
    memset(result, 0, sizeof(ParsedAddress));
    result->isValid = false;

    // Full code implementation in File: address_parser.c
    
    snprintf(result->errorMsg, sizeof(result->errorMsg),
             "Unknown device type in '%s'", addressStr);
    return -1;
}
```
### Purpose
- Parses a PLC address string into its component parts: device type code and numeric address. This is the primary function for converting user-friendly addresses like "D100" into the format required by the protocol.

#### Parameters - Detailed
| Parameter	    | Details |
|---------------|----------|
| addressStr	| Null-terminated string containing the PLC address. Examples: "X0", "Y10", "D100", "DD200". Cannot be NULL.|
| result	    | Pointer to ParsedAddress structure that will be filled with parsed data. Cannot be NULL.|

### Return Value
- `0` - Success, result contains valid parsed data
- `-1` - Error, result.errorMsg contains error description

### Parsing Algorithm
| Step	|    Operation|
|-------|-------------| 
| 1	    | Validate input parameters (not NULL)| 
| 2	    | Initialize result structure (zero all fields)| 
| 3	    | Try 3-character prefixes (DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC)| 
| 4	    | Try 2-character prefixes (DD, DR, DF, WS, WT, WC, RT, RC, WX, WY, WM)| 
| 5	    | Try 1-character prefixes (X,Y,M,S,T,C,D,R,F)| 
| 6	    | Extract numeric address using strtol()| 
| 7	    | Validate address is within device range| 
| 8	    | Set isValid = true and return 0| 

### Range Validation
| Device Type	                           |  Minimum Address	    |     Maximum Address|
|------------------------------------------|------------------------|-------------------|
| X, Y, T, C, WX, WY, WT, WC, RT, RC	   |       0	            |         255| 
| M, D, R, F, WM	                       |       0	            |         4095| 
| S, WS	                                   |       0	            |         1023| 
| DD, DR, DF, DWM	                       |       0	            |         4095| 
| DWX, DWY	                               |       0	            |         255| 
| DWS	                                   |       0	            |         1023| 
| DWT, DWC, DRT, DRC	                   |       0	            |         255| 

### Error Conditions
|Input	     |       Error Message	                           |     Return|
|-------------|------------------------------------------|----------------|
|`"Z100"`	 |   `"Unknown device type in 'Z100'"`              |        -1|
|`"D"`	     |   `"Missing address number after 'D'"`	       |        -1|
|`"D10A"`	 |   `"Invalid characters after address: 'A'" `     |        -1|
|`"X300"`	 |   `"Address 300 out of range for X (0-255)"`	   |        -1|
|`NULL`	     |   (crash if not handled)	                       |        -1|

### Complete Example
```c
ParsedAddress result;

// Success case
if (parse_plc_address("DD100", &result) == 0) {
    // result.deviceType = 0x4444
    // result.address = 100
    // result.isBitDevice = false
    // result.isValid = true
    // result.errorMsg[0] = '\0'
}

// Error case
if (parse_plc_address("X300", &result) == -1) {
    printf("Error: %s\n", result.errorMsg);
    // Output: "Error: Address 300 out of range for X (0-255)"
}
```
---
### Related Functions
- [`is_valid_plc_address()`](address_parser.md#is_valid_plc_address) - Simplified validation wrapper
- [`get_device_type_name()`](address_parser.md#get_device_type_name) - Convert device code to string

---
##  Detailed Description
### `is_valid_plc_address()`

### Purpose
- Simplified validation function that returns true/false without detailed error information. Useful for quick checks where error details aren't needed.

## Implementation
```c
bool is_valid_plc_address(const char* addressStr) {
    ParsedAddress result;
    return parse_plc_address(addressStr, &result) == 0 && result.isValid;
}
```

### Usage Example
```c
// Quick validation for GUI input
const char* userInput = "D100";
if (is_valid_plc_address(userInput)) {
    printf("Address is valid!\n");
    // Proceed with operation
} else {
    printf("Invalid address. Please enter a valid PLC address.\n");
}
```

### Test Cases
| Input	        | Return|
|---------------|-------|
| `"D100"`	    | `true`|
| `"X0"`	    | `true`|
| `"DD200"`	    | `true`|
| `"Z100"`	    | `false`|
| `"X300"`	    | `false`|
| `"D"`	        | `false`|

---
## Detailed Description
### `get_device_type_name()`
```c
const char* get_device_type_name(uint32_t deviceType){
    switch (deviceType) {
        case DEVICE_TYPE_X:  return "X";
        case DEVICE_TYPE_Y:  return "Y";
        case DEVICE_TYPE_M:  return "M";
        case DEVICE_TYPE_S:  return "S";
        case DEVICE_TYPE_T:  return "T";
        case DEVICE_TYPE_C:  return "C";

        //full code implementation in File: address_parser.c
}
```

### Purpose
- Converts a device type code (e.g., 0x44) to its string representation (e.g., "D"). Useful for logging and debugging.

### Device Code to Name Mapping
| Code	    | Name	        |Code	    |Name|
|-----------|---------------|-----------|-----|
| 0x58	    | "X"	        |0x59	    |"Y"|
| 0x4D	    | "M"	        |0x53	    |"S"|
| 0x54	    | "T"	        |0x43	    |"C"|
| 0x44	    | "D"	        |0x52	    |"R"|
| 0x46	    | "F"	        |0x4444	    |"DD"|
| 0x4452	| "DR"	        |0x4446	    |"DF"|
| 0x5758	| "WX"	        |0x5759	    |"WY"|
| 0x574D	| "WM"	        |0x5753	    |"WS"|
| 0x5754	| "WT"	        |0x5743	    |"WC"|
| 0x5254	| "RT"	        |0x5243	    |"RC"|
| 0x445758	| "DWX"	        |0x445759	|"DWY"|
| 0x44574D	| "DWM"	        |0x445753	|"DWS"|
| 0x445754	| "DWT"	        |0x445743	|"DWC"|
| 0x445254	| "DRT"	        |0x445243	|"DRC"|
| others	| "Unknown"		|

### Usage Example
```c
ParsedAddress result;
parse_plc_address("DD100", &result);

printf("Device type: %s\n", get_device_type_name(result.deviceType));
// Output: "Device type: DD"
```

### Debug Logging
```c
void log_read(const ParsedAddress* addr, uint32_t value) {
    printf("Read %s%d = %u\n", 
           get_device_type_name(addr->deviceType),
           addr->address,
           value);
}
```

### Return Value
- For valid device codes: Pointer to static string (e.g., `"D"`, `"DD"`)
- For unknown codes: `"Unknown"`

**Note**: **Returned strings are read-only; do not modify or free them.*

---

## Test Validation
- All 28 device types are tested in `test_address_parser.c`:

```c
// Expected output from test
✅ Bit device parsing tests passed
✅ Register device parsing tests passed
✅ Word device parsing tests passed
✅ Double word device parsing tests passed
✅ Extended double word device parsing tests passed
✅ Invalid address tests passed
✅ Address range boundary tests passed
✅ Device type name tests passed
```

## Version History
| Version	| Date	        |Changes|
|-----------|---------------|-------|
| 1.0.3	    | 2026-06-15	|Complete documentation with 28 device types|
| 1.0.0	    | 2024-12-23	|Initial implementation|
