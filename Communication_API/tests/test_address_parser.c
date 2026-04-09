#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "address_parser.h"

void test_parse_bit_devices() {
    ParsedAddress result;
    
    // Test X (Input)
    assert(parse_plc_address("X0", &result) == 0);
    assert(result.deviceType == 0x58);
    assert(result.address == 0);
    assert(result.isBitDevice == true);
    
    assert(parse_plc_address("X255", &result) == 0);
    assert(result.address == 255);
    
    // Test Y (Output)
    assert(parse_plc_address("Y10", &result) == 0);
    assert(result.deviceType == 0x59);
    assert(result.address == 10);
    
    // Test M (Internal relay)
    assert(parse_plc_address("M100", &result) == 0);
    assert(result.deviceType == 0x4D);
    assert(result.address == 100);
    
    printf("✓ Bit device parsing tests passed\n");
}

void test_parse_register_devices() {
    ParsedAddress result;
    
    // Test D (Data register)
    assert(parse_plc_address("D100", &result) == 0);
    assert(result.deviceType == 0x44);
    assert(result.address == 100);
    assert(result.isBitDevice == false);
    
    // Test R (Register)
    assert(parse_plc_address("R200", &result) == 0);
    assert(result.deviceType == 0x52);
    assert(result.address == 200);
    
    // Test F (File register)
    assert(parse_plc_address("F50", &result) == 0);
    assert(result.deviceType == 0x46);
    assert(result.address == 50);
    
    printf("✓ Register device parsing tests passed\n");
}

void test_parse_double_word_devices() {
    ParsedAddress result;
    
    assert(parse_plc_address("DD100", &result) == 0);
    assert(result.deviceType == 0x4444);
    assert(result.address == 100);
    
    assert(parse_plc_address("DR200", &result) == 0);
    assert(result.deviceType == 0x4452);
    assert(result.address == 200);
    
    printf("✓ Double word device parsing tests passed\n");
}

void test_invalid_addresses() {
    ParsedAddress result;
    
    // Invalid device type
    assert(parse_plc_address("Z100", &result) != 0);
    
    // Missing number
    assert(parse_plc_address("D", &result) != 0);
    
    // Invalid characters
    assert(parse_plc_address("D10A", &result) != 0);
    
    // Out of range
    assert(parse_plc_address("X300", &result) != 0);  // X max is 255
    
    printf("✓ Invalid address tests passed\n");
}

int main() {
    printf("Running Address Parser Tests...\n");
    
    test_parse_bit_devices();
    test_parse_register_devices();
    test_parse_double_word_devices();
    test_invalid_addresses();
    
    printf("\n✅ All address parser tests passed!\n");
    return 0;
}