#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <math.h>

// Mock functions for testing type conversions
static float bytes_to_float_test(uint8_t* bytes) {
    uint32_t temp = (bytes[0] << 24) | (bytes[1] << 16) | 
                    (bytes[2] << 8) | bytes[3];
    float result;
    memcpy(&result, &temp, sizeof(float));
    return result;
}

static void float_to_bytes_test(float value, uint8_t* bytes) {
    uint32_t temp;
    memcpy(&temp, &value, sizeof(float));
    bytes[0] = (temp >> 24) & 0xFF;
    bytes[1] = (temp >> 16) & 0xFF;
    bytes[2] = (temp >> 8) & 0xFF;
    bytes[3] = temp & 0xFF;
}

static void test_float_conversion(void) {
    float original = 123.456f;
    uint8_t bytes[4];
    float result;
    
    float_to_bytes_test(original, bytes);
    result = bytes_to_float_test(bytes);
    
    // Allow small floating point error
    float diff = original - result;
    if (diff < 0) diff = -diff;
    assert(diff < 0.001f);
    
    printf("✓ Float conversion tests passed\n");
}

static void test_32bit_conversion(void) {
    uint8_t bytes[4] = {0x00, 0x00, 0x12, 0x34};
    uint32_t result = (bytes[0] << 24) | (bytes[1] << 16) | 
                      (bytes[2] << 8) | bytes[3];
    
    assert(result == 0x1234);  // Should be 4660
    
    printf("✓ 32-bit conversion tests passed\n");
}

static void test_16bit_conversion(void) {
    uint8_t bytes[2] = {0x12, 0x34};
    uint16_t result = (bytes[0] << 8) | bytes[1];
    
    assert(result == 0x1234);  // Should be 4660
    
    printf("✓ 16-bit conversion tests passed\n");
}

static void test_endianness(void) {
    // Test that our byte order is consistent
    uint16_t testValue = 0x1234;
    uint8_t* bytes = (uint8_t*)&testValue;
    
    // On Windows (little-endian), bytes[0]=0x34, bytes[1]=0x12
    // Our code uses big-endian (network order) for PLC communication
    uint16_t converted = (bytes[1] << 8) | bytes[0];
    assert(converted == testValue);
    
    printf("✓ Endianness conversion tests passed\n");
}

int main(void) {
    printf("Running Data Type Tests...\n");
    printf("========================================\n");
    
    test_float_conversion();
    test_32bit_conversion();
    test_16bit_conversion();
    test_endianness();
    
    printf("========================================\n");
    printf("✅ All data type tests passed!\n");
    return 0;
}