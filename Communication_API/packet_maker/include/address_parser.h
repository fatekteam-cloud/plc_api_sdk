#ifndef ADDRESS_PARSER_H
#define ADDRESS_PARSER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// ==================== Device Type Definitions ====================

// Bit devices
#define DEVICE_TYPE_X   0x58
#define DEVICE_TYPE_Y   0x59
#define DEVICE_TYPE_M   0x4D
#define DEVICE_TYPE_S   0x53
#define DEVICE_TYPE_T   0x54
#define DEVICE_TYPE_C   0x43

// 16-bit Register devices
#define DEVICE_TYPE_D   0x44
#define DEVICE_TYPE_R   0x52
#define DEVICE_TYPE_F   0x46

// 16-bit Word devices (UperLogic compatible)
#define DEVICE_TYPE_WX  0x5758
#define DEVICE_TYPE_WY  0x5759
#define DEVICE_TYPE_WM  0x574D
#define DEVICE_TYPE_WS  0x5753   // Word Step
#define DEVICE_TYPE_WT  0x5754   // Word Timer
#define DEVICE_TYPE_WC  0x5743   // Word Counter
#define DEVICE_TYPE_RT  0x5254   // Retentive Timer 
#define DEVICE_TYPE_RC  0x5243   // Retentive Counter 

// 32-bit Double Word devices
#define DEVICE_TYPE_DD  0x4444
#define DEVICE_TYPE_DR  0x4452
#define DEVICE_TYPE_DF  0x4446

// 32-bit Double Word for Word types (UperLogic compatible)
#define DEVICE_TYPE_DWX 0x445758
#define DEVICE_TYPE_DWY 0x445759
#define DEVICE_TYPE_DWM 0x44574D
#define DEVICE_TYPE_DWS 0x445753
#define DEVICE_TYPE_DWT 0x445754
#define DEVICE_TYPE_DWC 0x445743

// 32-bit Double Word Timer/Counter registers
#define DEVICE_TYPE_DRT 0x445254  // Double Retentive Timer
#define DEVICE_TYPE_DRC 0x445243  // Double Retentive Counter

typedef struct {
    uint32_t deviceType;
    uint16_t address;
    bool isBitDevice;
    bool isValid;
    char errorMsg[256];
} ParsedAddress;

int parse_plc_address(const char* addressStr, ParsedAddress* result);
bool is_valid_plc_address(const char* addressStr);
const char* get_device_type_name(uint32_t deviceType);

#ifdef __cplusplus
}
#endif

#endif // ADDRESS_PARSER_H