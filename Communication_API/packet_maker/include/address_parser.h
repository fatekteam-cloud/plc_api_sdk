#ifndef ADDRESS_PARSER_H
#define ADDRESS_PARSER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief PLC Device Types (Fatek M-Series)
 */
typedef enum {
    DEVICE_TYPE_X = 0x58,   // Input (bit) - Read only
    DEVICE_TYPE_Y = 0x59,   // Output (bit) - Read/Write
    DEVICE_TYPE_M = 0x4D,   // Internal relay (bit)
    DEVICE_TYPE_S = 0x53,   // Step relay (bit)
    DEVICE_TYPE_T = 0x54,   // Timer contact (bit)
    DEVICE_TYPE_C = 0x43,   // Counter contact (bit)
    
    DEVICE_TYPE_D = 0x44,   // Data register (16-bit)
    DEVICE_TYPE_R = 0x52,   // Register (16-bit)
    DEVICE_TYPE_F = 0x46,   // File register (16-bit)
    DEVICE_TYPE_DD = 0x4444, // Double word D (32-bit)
    DEVICE_TYPE_DR = 0x4452, // Double word R (32-bit)
    DEVICE_TYPE_DF = 0x4446, // Double word F (32-bit)
    
    // Word devices (16-bit)
    DEVICE_TYPE_WX = 0x5758, // Word input
    DEVICE_TYPE_WY = 0x5759, // Word output
    DEVICE_TYPE_WM = 0x574D, // Word internal relay
} DeviceType;

/**
 * @brief Parsed address result
 */
typedef struct {
    uint16_t deviceType;     // Device type code (can be 1 or 2 bytes)
    uint16_t address;        // Numeric address
    bool isBitDevice;        // true = bit device, false = register device
    bool isValid;            // true if parsing succeeded
    char errorMsg[64];       // Error message if invalid
} ParsedAddress;

/**
 * @brief Parse PLC address string
 * 
 * Supported formats:
 *   - "D100"     -> Data register 100
 *   - "M0"       -> Internal relay 0
 *   - "X10"      -> Input 10
 *   - "Y5"       -> Output 5
 *   - "DD200"    -> Double word data register 200
 *   - "WX100"    -> Word input 100
 * 
 * @param addressStr String address (e.g., "D100")
 * @param result    Output parsed result
 * @return 0 on success, -1 on error
 */
int parse_plc_address(const char* addressStr, ParsedAddress* result);

/**
 * @brief Validate if address string is valid
 * @param addressStr Address to validate
 * @return true if valid
 */
bool is_valid_plc_address(const char* addressStr);

/**
 * @brief Get device type name as string
 * @param deviceType Device type code
 * @return String name (e.g., "D", "M", "X")
 */
const char* get_device_type_name(uint16_t deviceType);

#ifdef __cplusplus
}
#endif

#endif // ADDRESS_PARSER_H