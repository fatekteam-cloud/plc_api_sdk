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
    
    // 16-bit Word devices (UperLogic compatible)
    {"WX", DEVICE_TYPE_WX, false, 0, 255},
    {"WY", DEVICE_TYPE_WY, false, 0, 255},
    {"WM", DEVICE_TYPE_WM, false, 0, 4095},
    {"WS", DEVICE_TYPE_WS, false, 0, 1023},   // Word Step - ADDED
    {"WT", DEVICE_TYPE_WT, false, 0, 255},    // Word Timer - ADDED
    {"WC", DEVICE_TYPE_WC, false, 0, 255},    // Word Counter - ADDED
    
    // 32-bit double word devices
    {"DD", DEVICE_TYPE_DD, false, 0, 4095},
    {"DR", DEVICE_TYPE_DR, false, 0, 4095},
    {"DF", DEVICE_TYPE_DF, false, 0, 4095},
    
    // 32-bit double word devices for Word types (UperLogic compatible)
    {"DWX", DEVICE_TYPE_DWX, false, 0, 255},   // Double Word Input - ADDED
    {"DWY", DEVICE_TYPE_DWY, false, 0, 255},   // Double Word Output - ADDED
    {"DWM", DEVICE_TYPE_DWM, false, 0, 4095},  // Double Word Internal - ADDED
    {"DWS", DEVICE_TYPE_DWS, false, 0, 1023},  // Double Word Step - ADDED
    {"DWT", DEVICE_TYPE_DWT, false, 0, 255},   // Double Word Timer - ADDED
    {"DWC", DEVICE_TYPE_DWC, false, 0, 255},   // Double Word Counter - ADDED
    
    // 32-bit double word timer/counter registers
    {"DRT", DEVICE_TYPE_DRT, false, 0, 255},   // Double Retentive Timer - ADDED
    {"DRC", DEVICE_TYPE_DRC, false, 0, 255},   // Double Retentive Counter - ADDED
    
    {NULL, 0, false, 0, 0}
};

int parse_plc_address(const char* addressStr, ParsedAddress* result) {
    if (!addressStr || !result) return -1;
    
    // Initialize result
    memset(result, 0, sizeof(ParsedAddress));
    result->isValid = false;
    
    // Find matching device type - try longer prefixes first (3 chars, then 2, then 1)
    // This ensures "DWX" is matched before "D" and "WX"
    for (int prefixLen = 3; prefixLen >= 1; prefixLen--) {
        for (const DeviceMapping* dev = deviceTable; dev->prefix != NULL; dev++) {
            size_t devPrefixLen = strlen(dev->prefix);
            if (devPrefixLen != (size_t)prefixLen) continue;
            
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
        case DEVICE_TYPE_WS: return "WS";
        case DEVICE_TYPE_WT: return "WT";
        case DEVICE_TYPE_WC: return "WC";
        case DEVICE_TYPE_DWX: return "DWX";
        case DEVICE_TYPE_DWY: return "DWY";
        case DEVICE_TYPE_DWM: return "DWM";
        case DEVICE_TYPE_DWS: return "DWS";
        case DEVICE_TYPE_DWT: return "DWT";
        case DEVICE_TYPE_DWC: return "DWC";
        case DEVICE_TYPE_DRT: return "DRT";
        case DEVICE_TYPE_DRC: return "DRC";
        default: return "Unknown";
    }
}