#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "address_parser.h"

void test_parse_bit_devices() {
    ParsedAddress result;
    
    // Test X (Input)
    assert(parse_plc_address("X0", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_X);
    assert(result.address == 0);
    assert(result.isBitDevice == true);
    
    assert(parse_plc_address("X255", &result) == 0);
    assert(result.address == 255);
    
    // Test Y (Output)
    assert(parse_plc_address("Y10", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_Y);
    assert(result.address == 10);
    
    // Test M (Internal relay)
    assert(parse_plc_address("M100", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_M);
    assert(result.address == 100);
    
    // Test S (Step relay)
    assert(parse_plc_address("S50", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_S);
    assert(result.address == 50);
    
    // Test T (Timer contact)
    assert(parse_plc_address("T30", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_T);
    assert(result.address == 30);
    
    // Test C (Counter contact)
    assert(parse_plc_address("C20", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_C);
    assert(result.address == 20);
    
    printf("✓ Bit device parsing tests passed\n");
}

void test_parse_register_devices() {
    ParsedAddress result;
    
    // Test D (Data register)
    assert(parse_plc_address("D100", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_D);
    assert(result.address == 100);
    assert(result.isBitDevice == false);
    
    // Test R (Register)
    assert(parse_plc_address("R200", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_R);
    assert(result.address == 200);
    
    // Test F (File register)
    assert(parse_plc_address("F50", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_F);
    assert(result.address == 50);
    
    printf("✓ Register device parsing tests passed\n");
}

void test_parse_word_devices() {
    ParsedAddress result;
    
    // Test WX (Word Input)
    assert(parse_plc_address("WX100", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_WX);
    assert(result.address == 100);
    assert(result.isBitDevice == false);
    
    // Test WY (Word Output)
    assert(parse_plc_address("WY200", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_WY);
    assert(result.address == 200);
    
    // Test WM (Word Internal)
    assert(parse_plc_address("WM300", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_WM);
    assert(result.address == 300);
    
    // Test WS (Word Step)
    assert(parse_plc_address("WS50", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_WS);
    assert(result.address == 50);
    
    // Test WT (Word Timer)
    assert(parse_plc_address("WT25", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_WT);
    assert(result.address == 25);
    
    // Test WC (Word Counter)
    assert(parse_plc_address("WC15", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_WC);
    assert(result.address == 15);
    
    printf("✓ Word device parsing tests passed\n");
}

void test_parse_double_word_devices() {
    ParsedAddress result;
    
    // Test DD (Double Data register)
    assert(parse_plc_address("DD100", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DD);
    assert(result.address == 100);
    assert(result.isBitDevice == false);
    
    // Test DR (Double Register)
    assert(parse_plc_address("DR200", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DR);
    assert(result.address == 200);
    
    // Test DF (Double File)
    assert(parse_plc_address("DF300", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DF);
    assert(result.address == 300);
    
    printf("✓ Double word device parsing tests passed\n");
}

void test_parse_double_word_extended_devices() {
    ParsedAddress result;
    
    // Test DWX (Double Word Input)
    assert(parse_plc_address("DWX100", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DWX);
    assert(result.address == 100);
    
    // Test DWY (Double Word Output)
    assert(parse_plc_address("DWY200", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DWY);
    assert(result.address == 200);
    
    // Test DWM (Double Word Internal)
    assert(parse_plc_address("DWM300", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DWM);
    assert(result.address == 300);
    
    // Test DWS (Double Word Step)
    assert(parse_plc_address("DWS50", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DWS);
    assert(result.address == 50);
    
    // Test DWT (Double Word Timer)
    assert(parse_plc_address("DWT25", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DWT);
    assert(result.address == 25);
    
    // Test DWC (Double Word Counter)
    assert(parse_plc_address("DWC15", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DWC);
    assert(result.address == 15);
    
    // Test DRT (Double Retentive Timer)
    assert(parse_plc_address("DRT10", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DRT);
    assert(result.address == 10);
    
    // Test DRC (Double Retentive Counter)
    assert(parse_plc_address("DRC20", &result) == 0);
    assert(result.deviceType == DEVICE_TYPE_DRC);
    assert(result.address == 20);
    
    printf("✓ Extended double word device parsing tests passed\n");
}

void test_invalid_addresses() {
    ParsedAddress result;
    
    // Invalid device type
    assert(parse_plc_address("Z100", &result) != 0);
    
    // Missing number
    assert(parse_plc_address("D", &result) != 0);
    
    // Invalid characters
    assert(parse_plc_address("D10A", &result) != 0);
    
    // Out of range - X max is 255
    assert(parse_plc_address("X300", &result) != 0);
    
    // Out of range - M max is 4095
    assert(parse_plc_address("M5000", &result) != 0);
    
    // Out of range - WS max is 1023
    assert(parse_plc_address("WS2000", &result) != 0);
    
    printf("✓ Invalid address tests passed\n");
}

void test_address_range_boundaries() {
    ParsedAddress result;
    
    // Test boundary values
    assert(parse_plc_address("X0", &result) == 0);
    assert(parse_plc_address("X255", &result) == 0);
    assert(parse_plc_address("M0", &result) == 0);
    assert(parse_plc_address("M4095", &result) == 0);
    assert(parse_plc_address("S0", &result) == 0);
    assert(parse_plc_address("S1023", &result) == 0);
    assert(parse_plc_address("WS0", &result) == 0);
    assert(parse_plc_address("WS1023", &result) == 0);
    assert(parse_plc_address("WT0", &result) == 0);
    assert(parse_plc_address("WT255", &result) == 0);
    assert(parse_plc_address("WC0", &result) == 0);
    assert(parse_plc_address("WC255", &result) == 0);
    
    printf("✓ Address range boundary tests passed\n");
}

void test_get_device_type_name() {
    // Verify all device types have names
    assert(strcmp(get_device_type_name(DEVICE_TYPE_X), "X") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_Y), "Y") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_M), "M") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_S), "S") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_T), "T") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_C), "C") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_D), "D") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_R), "R") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_F), "F") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_WX), "WX") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_WY), "WY") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_WM), "WM") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_WS), "WS") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_WT), "WT") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_WC), "WC") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DD), "DD") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DR), "DR") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DF), "DF") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DWX), "DWX") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DWY), "DWY") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DWM), "DWM") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DWS), "DWS") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DWT), "DWT") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DWC), "DWC") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DRT), "DRT") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DRC), "DRC") == 0);
    
    printf("✓ Device type name tests passed\n");
}

int main() {
    printf("========================================\n");
    printf("Address Parser Tests - Complete Suite\n");
    printf("========================================\n\n");
    
    test_parse_bit_devices();
    test_parse_register_devices();
    test_parse_word_devices();
    test_parse_double_word_devices();
    test_parse_double_word_extended_devices();
    test_invalid_addresses();
    test_address_range_boundaries();
    test_get_device_type_name();
    
    printf("\n========================================\n");
    printf("✅ ALL address parser tests passed!\n");
    printf("========================================\n");
    return 0;
}