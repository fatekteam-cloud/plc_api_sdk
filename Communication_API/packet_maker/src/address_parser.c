#include "address_parser.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>

typedef struct {
    const char* prefix;
    uint16_t type;
    bool isBit;
    int minAddr;
    int maxAddr;
} DeviceMapping;

static const DeviceMapping deviceTable[] = {
    // Bit devices
    {"X",  DEVICE_TYPE_X,  true,  0, 255},
    {"Y",  DEVICE_TYPE_Y,  true,  0, 255},
    {"M",  DEVICE_TYPE_M,  true,  0, 4095},
    {"S",  DEVICE_TYPE_S,  true,  0, 1023},
    {"T",  DEVICE_TYPE_T,  true,  0, 255},
    {"C",  DEVICE_TYPE_C,  true,  0, 255},
    
    // 16-bit register devices
    {"D",  DEVICE_TYPE_D,  false, 0, 4095},
    {"R",  DEVICE_TYPE_R,  false, 0, 4095},
    {"F",  DEVICE_TYPE_F,  false, 0, 4095},
    
    // 32-bit double word devices
    {"DD", DEVICE_TYPE_DD, false, 0, 4095},
    {"DR", DEVICE_TYPE_DR, false, 0, 4095},
    {"DF", DEVICE_TYPE_DF, false, 0, 4095},
    
    // Word devices
    {"WX", DEVICE_TYPE_WX, false, 0, 255},
    {"WY", DEVICE_TYPE_WY, false, 0, 255},
    {"WM", DEVICE_TYPE_WM, false, 0, 4095},
    
    {NULL, 0, false, 0, 0}
};

int parse_plc_address(const char* addressStr, ParsedAddress* result) {
    if (!addressStr || !result) return -1;
    
    // Initialize result
    memset(result, 0, sizeof(ParsedAddress));
    result->isValid = false;
    
    // Find matching device type
    for (const DeviceMapping* dev = deviceTable; dev->prefix != NULL; dev++) {
        size_t prefixLen = strlen(dev->prefix);
        
        // Check if address starts with this prefix
        if (strncmp(addressStr, dev->prefix, prefixLen) == 0) {
            // Extract numeric part
            const char* numStr = addressStr + prefixLen;
            
            // Validate numeric part exists
            if (!isdigit(numStr[0])) {
                snprintf(result->errorMsg, sizeof(result->errorMsg),
                         "Missing address number after '%s'", dev->prefix);
                return -1;
            }
            
            // Convert to number
            char* endptr;
            long addr = strtol(numStr, &endptr, 10);
            
            // Check if entire string was consumed
            if (*endptr != '\0') {
                snprintf(result->errorMsg, sizeof(result->errorMsg),
                         "Invalid characters after address: '%s'", endptr);
                return -1;
            }
            
            // Check address range
            if (addr < dev->minAddr || addr > dev->maxAddr) {
                snprintf(result->errorMsg, sizeof(result->errorMsg),
                         "Address %ld out of range for %s (0-%d)",
                         addr, dev->prefix, dev->maxAddr);
                return -1;
            }
            
            // Fill result
            result->deviceType = dev->type;
            result->address = (uint16_t)addr;
            result->isBitDevice = dev->isBit;
            result->isValid = true;
            result->errorMsg[0] = '\0';
            
            return 0;
        }
    }
    
    // No match found
    snprintf(result->errorMsg, sizeof(result->errorMsg),
             "Unknown device type in '%s'", addressStr);
    return -1;
}

bool is_valid_plc_address(const char* addressStr) {
    ParsedAddress result;
    return parse_plc_address(addressStr, &result) == 0 && result.isValid;
}

const char* get_device_type_name(uint16_t deviceType) {
    switch (deviceType) {
        case DEVICE_TYPE_X:  return "X";
        case DEVICE_TYPE_Y:  return "Y";
        case DEVICE_TYPE_M:  return "M";
        case DEVICE_TYPE_S:  return "S";
        case DEVICE_TYPE_T:  return "T";
        case DEVICE_TYPE_C:  return "C";
        case DEVICE_TYPE_D:  return "D";
        case DEVICE_TYPE_R:  return "R";
        case DEVICE_TYPE_F:  return "F";
        case DEVICE_TYPE_DD: return "DD";
        case DEVICE_TYPE_DR: return "DR";
        case DEVICE_TYPE_DF: return "DF";
        case DEVICE_TYPE_WX: return "WX";
        case DEVICE_TYPE_WY: return "WY";
        case DEVICE_TYPE_WM: return "WM";
        default: return "Unknown";
    }
}