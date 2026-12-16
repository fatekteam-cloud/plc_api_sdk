/*
================================================================================
  Fatek Communication SDK - COMPLETE TEST SUITE

  PURPOSE:
    Unified test application with two modes:
    1. Core SDK Self-Test (No hardware required) - Validates all SDK components
    2. Full Coverage Hardware Test (PLC required) - Tests all device ranges
       with alignment-aware iteration and detailed failure reporting.
================================================================================
*/

#define NOMINMAX

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>
#include <fstream>
#include <iomanip>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <set>
#include <algorithm>
#include <numeric>
#include <memory>
#include <sstream>
#include <functional>
#include <cmath>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <dirent.h>
#include <sys/stat.h>
#endif

// Include SDK headers
extern "C" {
#include "fatek_protocol.h"
#include "fatek_crc.h"
#include "address_parser.h"
#include "plc_client_binary.h"
}
#include "MPlcClient.hpp"

// ============================================================================
//  PART 1: CORE SDK SELF-TEST (No Hardware Required)
// ============================================================================

class TestSuite {
private:
    int totalTests = 0;
    int passedTests = 0;
    int failedTests = 0;
    int skippedTests = 0;
    std::vector<std::string> failures;
    std::vector<std::string> passedList;
    std::chrono::steady_clock::time_point startTime;
    bool verbose = true;

public:
    TestSuite() {
        startTime = std::chrono::steady_clock::now();
    }

    void setVerbose(bool v) { verbose = v; }

    void test(const std::string& name, std::function<bool()> testFn) {
        totalTests++;
        std::cout << "  [TEST] " << name << " ... " << std::flush;

        try {
            bool result = testFn();
            if (result) {
                std::cout << "PASSED  " << std::endl;
                passedTests++;
                passedList.push_back(name);
            } else {
                std::cout << "FAILED  (Fail)" << std::endl;
                failures.push_back(name + " - Assertion failed");
                failedTests++;
            }
        } catch (const std::exception& e) {
            std::cout << "FAILED  (Fail) (Exception: " << e.what() << ")" << std::endl;
            failures.push_back(name + " - Exception: " + e.what());
            failedTests++;
        } catch (...) {
            std::cout << "FAILED  (Fail) (Unknown exception)" << std::endl;
            failures.push_back(name + " - Unknown exception");
            failedTests++;
        }
    }

    template<typename T, typename U>
    void assertEqual(const std::string& name, T expected, U actual) {
        if (expected != actual) {
            std::stringstream ss;
            ss << "Expected " << expected << ", got " << actual;
            throw std::runtime_error(name + " - " + ss.str());
        }
    }

    void assertEqualFloat(const std::string& name, float expected, float actual, float epsilon = 0.0001f) {
        float diff = expected - actual;
        if (diff < 0) diff = -diff;
        if (diff > epsilon) {
            std::stringstream ss;
            ss << "Expected " << expected << ", got " << actual;
            throw std::runtime_error(name + " - " + ss.str());
        }
    }

    void assertEqual(const std::string& name, const std::string& expected, const std::string& actual) {
        if (expected != actual) {
            std::stringstream ss;
            ss << "Expected '" << expected << "', got '" << actual << "'";
            throw std::runtime_error(name + " - " + ss.str());
        }
    }

    void assertTrue(const std::string& name, bool condition) {
        if (!condition) {
            throw std::runtime_error("Assertion failed (expected true): " + name);
        }
    }

    void assertFalse(const std::string& name, bool condition) {
        if (condition) {
            throw std::runtime_error("Assertion failed (expected false): " + name);
        }
    }

    void printSummary() {
        auto endTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        auto seconds = duration.count() / 1000;
        auto minutes = seconds / 60;
        seconds = seconds % 60;

        std::cout << "\n" << std::string(60, '=') << std::endl;
        std::cout << "  CORE SDK SELF-TEST SUMMARY" << std::endl;
        std::cout << std::string(60, '=') << std::endl;
        std::cout << "  Total Tests:  " << totalTests << std::endl;
        std::cout << "  Passed:       " << passedTests << std::endl;
        std::cout << "  Failed:       " << failedTests << std::endl;
        std::cout << "  Success Rate: " << std::fixed << std::setprecision(2)
                  << (totalTests > 0 ? (double)passedTests / totalTests * 100 : 0) << "%" << std::endl;
        std::cout << "  Duration:     " << minutes << "m " << seconds << "s" << std::endl;
        std::cout << std::string(60, '=') << std::endl;

        if (!failures.empty()) {
            std::cout << "\nFAILURES:" << std::endl;
            for (const auto& f : failures) {
                std::cout << "   (Fail) " << f << std::endl;
            }
            std::cout << std::string(60, '-') << std::endl;
        }
        std::cout << std::endl;
    }

    int getFailedCount() const { return failedTests; }
    int getPassedCount() const { return passedTests; }
    int getTotalCount() const { return totalTests; }
};

// ============================================================================
//  CORE SDK TEST FUNCTIONS
// ============================================================================

bool test_crc_calculation(TestSuite& ts) {
    uint8_t data1[1] = {0x00};
    uint16_t crc1 = fatek_crc16_modbus(data1, 0);
    ts.assertEqual("CRC empty data", 0xFFFF, crc1);

    uint8_t data2[] = {0x01};
    uint16_t crc2 = fatek_crc16_modbus(data2, 1);
    ts.assertEqual("CRC 0x01", 0x807E, crc2);

    uint8_t data3[] = {'1','2','3','4','5','6','7','8','9'};
    uint16_t crc3 = fatek_crc16_modbus(data3, 9);
    ts.assertEqual("CRC '123456789'", 0x4B37, crc3);

    uint8_t data4[] = {0x00, 0x02, 0x01, 0x40};
    uint16_t crc4 = fatek_crc16_modbus(data4, 4);
    ts.assertEqual("CRC CMD 40H example", 0x84A1, crc4);
    return true;
}

bool test_frame_build_system_status(TestSuite& ts) {
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_SYSTEM_STATUS, NULL, 0, &frame);
    ts.assertEqual("Frame length CMD 40H", 10, frameLen);
    ts.assertEqual("Header", 0x51, frame[0]);
    ts.assertEqual("Protocol ID", 0x10, frame[1]);
    ts.assertEqual("Station ID", 0x01, frame[4]);
    ts.assertEqual("Command", 0x40, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_run_stop(TestSuite& ts) {
    uint8_t payload[] = {0x01};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_RUN_STOP, payload, 1, &frame);
    ts.assertEqual("Frame length CMD 41H", 11, frameLen);
    ts.assertEqual("Command", 0x41, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_single_discrete(TestSuite& ts) {
    uint8_t payload[] = {0x01, 0x58, 0x00, 0x10};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_SINGLE_DISCRETE, payload, 4, &frame);
    ts.assertEqual("Frame length CMD 42H", 14, frameLen);
    ts.assertEqual("Command", 0x42, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_read_enable(TestSuite& ts) {
    uint8_t payload[] = {0x07, 0x59, 0x00, 0x0A};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_READ_ENABLE, payload, 4, &frame);
    ts.assertEqual("Frame length CMD 43H", 14, frameLen);
    ts.assertEqual("Command", 0x43, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_read_discrete(TestSuite& ts) {
    uint8_t payload[] = {0x06, 0x58, 0x00, 0x32};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_READ_DISCRETE, payload, 4, &frame);
    ts.assertEqual("Frame length CMD 44H", 14, frameLen);
    ts.assertEqual("Command", 0x44, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_write_discrete(TestSuite& ts) {
    uint8_t payload[] = {0x04, 0x59, 0x00, 0x00, 0x01, 0x00, 0x00, 0x01};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_WRITE_DISCRETE, payload, 8, &frame);
    ts.assertEqual("Frame length CMD 45H", 18, frameLen);
    ts.assertEqual("Command", 0x45, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_read_register_16bit(TestSuite& ts) {
    uint8_t payload[] = {0x03, 0x52, 0x00, 0x0C};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_READ_REGISTER, payload, 4, &frame);
    ts.assertEqual("Frame length CMD 46H", 14, frameLen);
    ts.assertEqual("Command", 0x46, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_write_register_16bit(TestSuite& ts) {
    uint8_t payload[] = {0x02, 0x57, 0x59, 0x00, 0x10, 0xAA, 0xAA, 0x55, 0x55};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_WRITE_REGISTER, payload, 9, &frame);
    ts.assertEqual("Frame length CMD 47H", 19, frameLen);
    ts.assertEqual("Command", 0x47, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_random_read(TestSuite& ts) {
    uint8_t payload[] = {0x03, 0x52, 0x00, 0x01, 0x59, 0x00, 0x09, 0x44, 0x57, 0x4D, 0x00, 0x00};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_RANDOM_READ, payload, sizeof(payload), &frame);
    ts.assertEqual("Frame length CMD 48H", 22, frameLen);
    ts.assertEqual("Command", 0x48, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_random_write(TestSuite& ts) {
    uint8_t payload[] = {
        0x04, 0x59, 0x00, 0x00, 0x01, 0x59, 0x00, 0x01, 0x00,
        0x57, 0x4D, 0x00, 0x08, 0x55, 0x55, 0x44, 0x52, 0x00, 0x02, 0x00, 0x00, 0x00, 0xFF
    };
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_RANDOM_WRITE, payload, sizeof(payload), &frame);
    ts.assertEqual("Frame length CMD 49H", 33, frameLen);
    ts.assertEqual("Command", 0x49, frame[5]);
    free(frame);
    return true;
}

bool test_frame_build_loopback(TestSuite& ts) {
    uint8_t payload[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G'};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_LOOPBACK, payload, sizeof(payload), &frame);
    ts.assertEqual("Frame length CMD 4EH", 17, frameLen);
    ts.assertEqual("Command", 0x4E, frame[5]);
    free(frame);
    return true;
}

// Frame Parsing Tests
bool test_frame_parse_system_status_response(TestSuite& ts) {
    uint8_t response[14];
    response[0] = 0x52; response[1] = 0x10;
    response[2] = 0x00; response[3] = 0x06;
    response[4] = 0x01; response[5] = 0x40; response[6] = 0x00;
    response[7] = 0x29; response[8] = 0x00; response[9] = 0x00;

    uint8_t crcData[] = {0x00, 0x06, 0x01, 0x40, 0x00, 0x29, 0x00, 0x00};
    uint16_t crc = fatek_crc16_modbus(crcData, sizeof(crcData));
    response[10] = crc & 0xFF; response[11] = (crc >> 8) & 0xFF;
    response[12] = 0x55; response[13] = 0xAA;

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    int result = fatek_parse_response(response, 14, &stationId, &command, &error, &data, &dataLen);

    ts.assertEqual("Parse result", 0, result);
    ts.assertEqual("Station ID", 0x01, stationId);
    ts.assertEqual("Command", 0x40, command);
    ts.assertEqual("Error", 0x00, error);
    if (data) free(data);
    return true;
}

bool test_frame_parse_discrete_read_response(TestSuite& ts) {
    uint8_t response[17];
    response[0] = 0x52; response[1] = 0x10;
    response[2] = 0x00; response[3] = 0x09;
    response[4] = 0x01; response[5] = 0x44; response[6] = 0x00;
    response[7] = 0x00; response[8] = 0x01; response[9] = 0x00;
    response[10] = 0x01; response[11] = 0x01; response[12] = 0x00;

    uint8_t crcData[] = {0x00, 0x09, 0x01, 0x44, 0x00, 0x00, 0x01, 0x00, 0x01, 0x01, 0x00};
    uint16_t crc = fatek_crc16_modbus(crcData, sizeof(crcData));
    response[13] = crc & 0xFF; response[14] = (crc >> 8) & 0xFF;
    response[15] = 0x55; response[16] = 0xAA;

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    int result = fatek_parse_response(response, 17, &stationId, &command, &error, &data, &dataLen);

    ts.assertEqual("Parse result", 0, result);
    if (data) free(data);
    return true;
}

bool test_frame_parse_register_read_response(TestSuite& ts) {
    uint8_t response[17];
    response[0] = 0x52; response[1] = 0x10;
    response[2] = 0x00; response[3] = 0x09;
    response[4] = 0x01; response[5] = 0x46; response[6] = 0x00;
    response[7] = 0x10; response[8] = 0xA5; response[9] = 0x7F;
    response[10] = 0xC4; response[11] = 0x00; response[12] = 0x01;

    uint8_t crcData[] = {0x00, 0x09, 0x01, 0x46, 0x00, 0x10, 0xA5, 0x7F, 0xC4, 0x00, 0x01};
    uint16_t crc = fatek_crc16_modbus(crcData, sizeof(crcData));
    response[13] = crc & 0xFF; response[14] = (crc >> 8) & 0xFF;
    response[15] = 0x55; response[16] = 0xAA;

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    int result = fatek_parse_response(response, 17, &stationId, &command, &error, &data, &dataLen);

    ts.assertEqual("Parse result", 0, result);
    if (data) free(data);
    return true;
}

bool test_frame_parse_error_response(TestSuite& ts) {
    uint8_t response[11];
    response[0] = 0x52; response[1] = 0x10;
    response[2] = 0x00; response[3] = 0x03;
    response[4] = 0x01; response[5] = 0x46; response[6] = 0x0A;

    uint8_t crcData[] = {0x00, 0x03, 0x01, 0x46, 0x0A};
    uint16_t crc = fatek_crc16_modbus(crcData, sizeof(crcData));
    response[7] = crc & 0xFF; response[8] = (crc >> 8) & 0xFF;
    response[9] = 0x55; response[10] = 0xAA;

    uint8_t stationId, command, error;
    uint8_t* data = NULL;
    size_t dataLen = 0;
    int result = fatek_parse_response(response, 11, &stationId, &command, &error, &data, &dataLen);

    ts.assertEqual("Parse result", 0, result);
    ts.assertEqual("Error code", 0x0A, error);
    if (data) free(data);
    return true;
}

// Address Parser Tests
bool test_address_parser_bit_devices(TestSuite& ts) {
    ParsedAddress result;
    ts.assertEqual("Parse X0", 0, parse_plc_address("X0", &result));
    ts.assertEqual("X device type", 0x58U, result.deviceType);
    ts.assertEqual("Parse Y10", 0, parse_plc_address("Y10", &result));
    ts.assertEqual("Y device type", 0x59U, result.deviceType);
    ts.assertEqual("Parse M100", 0, parse_plc_address("M100", &result));
    ts.assertEqual("M device type", 0x4DU, result.deviceType);
    return true;
}

bool test_address_parser_register_devices(TestSuite& ts) {
    ParsedAddress result;
    ts.assertEqual("Parse D100", 0, parse_plc_address("D100", &result));
    ts.assertEqual("D device type", 0x44U, result.deviceType);
    ts.assertEqual("Parse R200", 0, parse_plc_address("R200", &result));
    ts.assertEqual("R device type", 0x52U, result.deviceType);
    ts.assertEqual("Parse F50", 0, parse_plc_address("F50", &result));
    ts.assertEqual("F device type", 0x46U, result.deviceType);
    return true;
}

bool test_address_parser_word_devices(TestSuite& ts) {
    ParsedAddress result;
    ts.assertEqual("Parse WX96", 0, parse_plc_address("WX96", &result));
    ts.assertEqual("WX device type", 0x5758U, result.deviceType);
    ts.assertEqual("Parse WY192", 0, parse_plc_address("WY192", &result));
    ts.assertEqual("WY device type", 0x5759U, result.deviceType);
    ts.assertEqual("Parse WM288", 0, parse_plc_address("WM288", &result));
    ts.assertEqual("WM device type", 0x574DU, result.deviceType);
    return true;
}

bool test_address_parser_double_word_devices(TestSuite& ts) {
    ParsedAddress result;
    ts.assertEqual("Parse DD100", 0, parse_plc_address("DD100", &result));
    ts.assertEqual("DD device type", 0x4444U, result.deviceType);
    ts.assertEqual("Parse DR200", 0, parse_plc_address("DR200", &result));
    ts.assertEqual("DR device type", 0x4452U, result.deviceType);
    ts.assertEqual("Parse DF300", 0, parse_plc_address("DF300", &result));
    ts.assertEqual("DF device type", 0x4446U, result.deviceType);
    ts.assertEqual("Parse DWX128", 0, parse_plc_address("DWX128", &result));
    ts.assertEqual("DWX device type", 0x445758U, result.deviceType);
    ts.assertEqual("Parse DRT10", 0, parse_plc_address("DRT10", &result));
    ts.assertEqual("DRT device type", 0x445254U, result.deviceType);
    return true;
}

bool test_address_parser_invalid(TestSuite& ts) {
    ParsedAddress result;
    int ret = parse_plc_address("Z100", &result);
    ts.assertEqual("Invalid device type", -1, ret);
    ret = parse_plc_address("D", &result);
    ts.assertEqual("Missing number", -1, ret);
    ret = parse_plc_address("D10A", &result);
    ts.assertEqual("Invalid chars", -1, ret);
    // X has 1024 points (X0-X1023) on the M series; 1024 is the first
    // rejected address, 300 is legal.
    ret = parse_plc_address("X1024", &result);
    ts.assertEqual("X out of range", -1, ret);
    ret = parse_plc_address("D8000", &result);
    ts.assertEqual("D out of range", -1, ret);
    // 32-bit devices overlay two words, so odd addresses must be refused.
    ret = parse_plc_address("DR3", &result);
    ts.assertEqual("DR unaligned", -1, ret);
    // WX addresses a group of 16 bits.
    ret = parse_plc_address("WX1", &result);
    ts.assertEqual("WX unaligned", -1, ret);
    return true;
}

bool test_error_codes(TestSuite& ts) {
    ts.assertEqual("ERR_NO_ERROR", "No error", std::string(fatek_error_string(0x00)));
    ts.assertEqual("ERR_ILLEGAL_ADDRESS", "Illegal address", std::string(fatek_error_string(0x0A)));
    return true;
}

bool test_cpp_wrapper_enum_conversion(TestSuite& ts) {
    using MPlc::ExtendedDeviceType;
    ts.assertEqual("X enum", 0x58U, static_cast<uint32_t>(ExtendedDeviceType::X));
    ts.assertEqual("D enum", 0x44U, static_cast<uint32_t>(ExtendedDeviceType::D));
    ts.assertEqual("DD enum", 0x4444U, static_cast<uint32_t>(ExtendedDeviceType::DD));
    return true;
}

bool test_cpp_wrapper_is32BitDevice(TestSuite& ts) {
    using MPlc::ExtendedDeviceType;
    using MPlc::is32BitDevice;
    ts.assertFalse("D is not 32-bit", is32BitDevice(ExtendedDeviceType::D));
    ts.assertTrue("DD is 32-bit", is32BitDevice(ExtendedDeviceType::DD));
    return true;
}

bool test_cpp_wrapper_isBitDevice(TestSuite& ts) {
    using MPlc::ExtendedDeviceType;
    using MPlc::isBitDevice;
    ts.assertTrue("X is bit", isBitDevice(ExtendedDeviceType::X));
    ts.assertFalse("D is not bit", isBitDevice(ExtendedDeviceType::D));
    return true;
}

bool test_cpp_wrapper_deviceTypeToString(TestSuite& ts) {
    using MPlc::ExtendedDeviceType;
    using MPlc::deviceTypeToString;
    ts.assertEqual("X to string", "X", deviceTypeToString(ExtendedDeviceType::X));
    ts.assertEqual("DD to string", "DD", deviceTypeToString(ExtendedDeviceType::DD));
    return true;
}

bool test_cpp_wrapper_plc_value(TestSuite& ts) {
    using MPlc::PlcValue;
    PlcValue boolVal(true);
    ts.assertEqual("Bool constructor", true, boolVal.asBit());
    PlcValue wordVal((uint16_t)0x1234);
    ts.assertEqual("Word constructor", 0x1234U, wordVal.asWord());
    return true;
}

bool test_device_type_codes(TestSuite& ts) {
    ts.assertEqual("X type", 0x58U, DEVICE_TYPE_X);
    ts.assertEqual("D type", 0x44U, DEVICE_TYPE_D);
    ts.assertEqual("DD type", 0x4444U, DEVICE_TYPE_DD);
    ts.assertEqual("WX type", 0x5758U, DEVICE_TYPE_WX);
    ts.assertEqual("DRT type", 0x445254U, DEVICE_TYPE_DRT);
    return true;
}

bool test_byte_order_16bit(TestSuite& ts) {
    uint16_t testValue = 0x1234;
    uint8_t bytes[2];
    bytes[0] = (testValue >> 8) & 0xFF;
    bytes[1] = testValue & 0xFF;
    ts.assertEqual("16-bit HIGH byte", 0x12, bytes[0]);
    ts.assertEqual("16-bit LOW byte", 0x34, bytes[1]);
    uint16_t decoded = (bytes[0] << 8) | bytes[1];
    ts.assertEqual("16-bit decode", testValue, decoded);
    return true;
}

bool test_byte_order_32bit(TestSuite& ts) {
    uint32_t testValue = 0x12345678;
    uint8_t bytes[4];
    uint16_t lowWord = testValue & 0xFFFF;
    uint16_t highWord = (testValue >> 16) & 0xFFFF;
    bytes[0] = (lowWord >> 8) & 0xFF;
    bytes[1] = lowWord & 0xFF;
    bytes[2] = (highWord >> 8) & 0xFF;
    bytes[3] = highWord & 0xFF;
    ts.assertEqual("32-bit byte 0", 0x56, bytes[0]);
    ts.assertEqual("32-bit byte 1", 0x78, bytes[1]);
    ts.assertEqual("32-bit byte 2", 0x12, bytes[2]);
    ts.assertEqual("32-bit byte 3", 0x34, bytes[3]);
    return true;
}

bool test_command_codes(TestSuite& ts) {
    ts.assertEqual("CMD_SYSTEM_STATUS", 0x40, CMD_SYSTEM_STATUS);
    ts.assertEqual("CMD_READ_REGISTER", 0x46, CMD_READ_REGISTER);
    ts.assertEqual("CMD_LOOPBACK", 0x4E, CMD_LOOPBACK);
    return true;
}

bool test_protocol_constants(TestSuite& ts) {
    ts.assertEqual("QUERY_HEADER", 0x51, FATEK_QUERY_HEADER);
    ts.assertEqual("RESPONSE_HEADER", 0x52, FATEK_RESPONSE_HEADER);
    ts.assertEqual("PROTOCOL_ID", 0x10, FATEK_PROTOCOL_ID);
    return true;
}

bool test_bulk_read_frame(TestSuite& ts) {
    uint8_t payload[] = {0x05, 0x44, 0x00, 0x64};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_READ_REGISTER, payload, 4, &frame);
    ts.assertEqual("Bulk read frame length", 14, frameLen);
    free(frame);
    return true;
}

bool test_bulk_write_frame(TestSuite& ts) {
    uint8_t payload[] = {0x05, 0x44, 0x00, 0xC8, 0x00, 0x6F, 0x00, 0xDE, 0x01, 0x4D, 0x01, 0xBC, 0x02, 0x2B};
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_WRITE_REGISTER, payload, sizeof(payload), &frame);
    ts.assertEqual("Bulk write frame length", 24, frameLen);
    free(frame);
    return true;
}

bool test_frame_crc_verification(TestSuite& ts) {
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(0x01, CMD_SYSTEM_STATUS, NULL, 0, &frame);
    int result = fatek_verify_crc(frame, frameLen);
    ts.assertEqual("CRC verification valid", 1, result);
    if (frame) { frame[5] = 0xFF; result = fatek_verify_crc(frame, frameLen); ts.assertEqual("CRC verification corrupt", 0, result); free(frame); }
    return true;
}

void runCoreSDKTests() {
    std::cout << "\n";
    std::cout << "==============================================================================\n";
    std::cout << "  RUNNING CORE SDK SELF-TEST (No Hardware Required)\n";
    std::cout << "==============================================================================\n\n";

    TestSuite ts;
    ts.setVerbose(true);

    std::cout << "--- SECTION 1: CRC16-Modbus Tests ---\n";
    ts.test("CRC Calculation", [&]() { return test_crc_calculation(ts); });

    std::cout << "\n--- SECTION 2: Protocol Frame Building Tests ---\n";
    ts.test("Frame Build - CMD 40H (System Status)", [&]() { return test_frame_build_system_status(ts); });
    ts.test("Frame Build - CMD 41H (RUN/STOP)", [&]() { return test_frame_build_run_stop(ts); });
    ts.test("Frame Build - CMD 42H (Single Discrete)", [&]() { return test_frame_build_single_discrete(ts); });
    ts.test("Frame Build - CMD 43H (Read Enable)", [&]() { return test_frame_build_read_enable(ts); });
    ts.test("Frame Build - CMD 44H (Read Discrete)", [&]() { return test_frame_build_read_discrete(ts); });
    ts.test("Frame Build - CMD 45H (Write Discrete)", [&]() { return test_frame_build_write_discrete(ts); });
    ts.test("Frame Build - CMD 46H (Read Register)", [&]() { return test_frame_build_read_register_16bit(ts); });
    ts.test("Frame Build - CMD 47H (Write Register)", [&]() { return test_frame_build_write_register_16bit(ts); });
    ts.test("Frame Build - CMD 48H (Random Read)", [&]() { return test_frame_build_random_read(ts); });
    ts.test("Frame Build - CMD 49H (Random Write)", [&]() { return test_frame_build_random_write(ts); });
    ts.test("Frame Build - CMD 4EH (Loopback)", [&]() { return test_frame_build_loopback(ts); });

    std::cout << "\n--- SECTION 3: Protocol Frame Parsing Tests ---\n";
    ts.test("Frame Parse - System Status Response", [&]() { return test_frame_parse_system_status_response(ts); });
    ts.test("Frame Parse - Discrete Read Response", [&]() { return test_frame_parse_discrete_read_response(ts); });
    ts.test("Frame Parse - Register Read Response", [&]() { return test_frame_parse_register_read_response(ts); });
    ts.test("Frame Parse - Error Response", [&]() { return test_frame_parse_error_response(ts); });

    std::cout << "\n--- SECTION 4: Address Parser Tests ---\n";
    ts.test("Address Parser - Bit Devices", [&]() { return test_address_parser_bit_devices(ts); });
    ts.test("Address Parser - Register Devices", [&]() { return test_address_parser_register_devices(ts); });
    ts.test("Address Parser - Word Devices", [&]() { return test_address_parser_word_devices(ts); });
    ts.test("Address Parser - Double Word Devices", [&]() { return test_address_parser_double_word_devices(ts); });
    ts.test("Address Parser - Invalid Addresses", [&]() { return test_address_parser_invalid(ts); });

    std::cout << "\n--- SECTION 5: Error Code Tests ---\n";
    ts.test("Error Codes", [&]() { return test_error_codes(ts); });

    std::cout << "\n--- SECTION 6: C++ Wrapper Tests ---\n";
    ts.test("C++ Wrapper - Enum Conversion", [&]() { return test_cpp_wrapper_enum_conversion(ts); });
    ts.test("C++ Wrapper - is32BitDevice", [&]() { return test_cpp_wrapper_is32BitDevice(ts); });
    ts.test("C++ Wrapper - isBitDevice", [&]() { return test_cpp_wrapper_isBitDevice(ts); });
    ts.test("C++ Wrapper - deviceTypeToString", [&]() { return test_cpp_wrapper_deviceTypeToString(ts); });
    ts.test("C++ Wrapper - PlcValue", [&]() { return test_cpp_wrapper_plc_value(ts); });

    std::cout << "\n--- SECTION 7: Device Type Code Verification ---\n";
    ts.test("Device Type Codes", [&]() { return test_device_type_codes(ts); });

    std::cout << "\n--- SECTION 8: Byte Order Verification ---\n";
    ts.test("Byte Order - 16-bit", [&]() { return test_byte_order_16bit(ts); });
    ts.test("Byte Order - 32-bit", [&]() { return test_byte_order_32bit(ts); });

    std::cout << "\n--- SECTION 9: Command Code Verification ---\n";
    ts.test("Command Codes", [&]() { return test_command_codes(ts); });

    std::cout << "\n--- SECTION 10: Protocol Constants ---\n";
    ts.test("Protocol Constants", [&]() { return test_protocol_constants(ts); });

    std::cout << "\n--- SECTION 11: Bulk Operation Tests ---\n";
    ts.test("Bulk Read Frame", [&]() { return test_bulk_read_frame(ts); });
    ts.test("Bulk Write Frame", [&]() { return test_bulk_write_frame(ts); });

    std::cout << "\n--- SECTION 12: CRC Verification ---\n";
    ts.test("Frame CRC Verification", [&]() { return test_frame_crc_verification(ts); });

    ts.printSummary();

    std::cout << "==============================================================================\n";
    if (ts.getFailedCount() == 0) {
        std::cout << "    ALL " << ts.getTotalCount() << " TESTS PASSED!\n";
        std::cout << "    SDK components are verified and ready for hardware testing.\n";
    } else {
        std::cout << "    " << ts.getFailedCount() << " TESTS FAILED.\n";
        std::cout << "    Please fix the issues before proceeding to hardware testing.\n";
    }
    std::cout << "==============================================================================\n";
}


// ============================================================================
//  PART 2: FULL COVERAGE HARDWARE TEST (PLC Required)
// ============================================================================

// USB/COM Port Enumeration
struct UsbDeviceInfo {
    std::string portName;
    std::string description;
    std::string manufacturer;
    int vid;
    int pid;
    bool isFatek;
};

std::vector<UsbDeviceInfo> enumerateComPorts() {
    std::vector<UsbDeviceInfo> devices;

#ifdef _WIN32
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        char valueName[256], valueData[256];
        DWORD valueNameSize = sizeof(valueName), valueDataSize = sizeof(valueData);
        DWORD type, index = 0;
        while (RegEnumValueA(hKey, index, valueName, &valueNameSize, NULL, &type, (LPBYTE)valueData, &valueDataSize) == ERROR_SUCCESS) {
            if (type == REG_SZ) {
                UsbDeviceInfo dev;
                dev.portName = valueData;
                dev.description = valueName;
                dev.manufacturer = "Unknown";
                dev.vid = 0; dev.pid = 0; dev.isFatek = false;

                std::string upperName = valueName;
                for (char& c : upperName) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
                if (upperName.find("FATEK") != std::string::npos || upperName.find("MPLC") != std::string::npos) {
                    dev.isFatek = true;
                    dev.manufacturer = "Fatek MPLC";
                    dev.description = std::string(valueName) + " (" + valueData + ")";
                }
                devices.push_back(dev);
            }
            index++;
            valueNameSize = sizeof(valueName); valueDataSize = sizeof(valueData);
        }
        RegCloseKey(hKey);
    }

    for (int i = 1; i <= 32; i++) {
        char portName[16];
        sprintf(portName, "COM%d", i);
        HANDLE hCom = CreateFileA(portName, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (hCom != INVALID_HANDLE_VALUE) {
            CloseHandle(hCom);
            bool found = false;
            for (const auto& dev : devices) { if (dev.portName == portName) { found = true; break; } }
            if (!found) {
                UsbDeviceInfo dev;
                dev.portName = portName; dev.description = portName; dev.manufacturer = "COM Port";
                dev.vid = 0; dev.pid = 0; dev.isFatek = false;
                devices.push_back(dev);
            }
        }
    }
#else
    DIR* dir = opendir("/dev");
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != NULL) {
            std::string name = entry->d_name;
            if (name.find("ttyUSB") == 0 || name.find("ttyACM") == 0 || name.find("ttyS") == 0) {
                std::string fullPath = "/dev/" + name;
                struct stat st;
                if (stat(fullPath.c_str(), &st) == 0 && S_ISCHR(st.st_mode)) {
                    UsbDeviceInfo dev;
                    dev.portName = fullPath; dev.description = name; dev.manufacturer = "Serial Device";
                    dev.vid = 0; dev.pid = 0; dev.isFatek = false;
                    if (name.find("ttyUSB") == 0 || name.find("ttyACM") == 0) {
                        dev.manufacturer = "USB Serial Device";
                        if (name.find("ACM") != std::string::npos) { dev.isFatek = true; dev.manufacturer = "Fatek MPLC (USB)"; }
                    }
                    devices.push_back(dev);
                }
            }
        }
        closedir(dir);
    }
#endif

    std::sort(devices.begin(), devices.end(), [](const UsbDeviceInfo& a, const UsbDeviceInfo& b) {
        if (a.isFatek && !b.isFatek) return true;
        if (!a.isFatek && b.isFatek) return false;
        return a.portName < b.portName;
    });
    return devices;
}

// ============================================================================
//  DEVICE RANGE DEFINITIONS WITH ALIGNMENT
// ============================================================================

struct DeviceRange {
    std::string name;
    uint32_t type;
    uint8_t dataType;      // 0=bit, 1=16-bit, 2=32-bit
    bool writable;
    bool isReserved;       // TRUE = read-only/system reserved - DO NOT WRITE
    int startAddr;
    int endAddr;
    bool enabled;
    std::string description;
    std::string accessType; // "READ/WRITE", "READ-ONLY", "RESERVED"
    int alignment = 1;      // step size: 1 (plain), 16 (WX/WY/WM), 32 (DWX/DWY/DWM)
};

// MPLC range table — alignment applied to WX/WY/WM (16) and DWX/DWY/DWM (32).
// Special Relay (M9120-M25599) and Special Register (R35280-R43223) are
// intentionally NOT listed - special-function areas are not tested.
static std::vector<DeviceRange> DEVICE_RANGES = {

    // ========================================================================
    // BIT DEVICES (alignment = 1, iterate every address)
    // ========================================================================
    {"X", 0x58, 0, false, false, 0, 1023, true, "Input Contact", "READ-ONLY"},
    {"Y", 0x59, 0, true,  false, 0, 1023, true, "Output Relay",  "READ/WRITE"},

    {"M", 0x4D, 0, true,  false,    0, 8519, true, "Internal Relay (Non-Retentive)", "READ/WRITE"},
    {"M", 0x4D, 0, true,  false, 8520, 9119, true, "Internal Relay (Retentive)",     "READ/WRITE"},
    // M9120 - M25599  Special Relay: NOT TESTED (PLC special-function area)

    {"S", 0x53, 0, false, false,    0, 2603, true, "Step Relay (Non-Retentive)", "READ-ONLY"},
    {"S", 0x53, 0, false, false, 2604, 3103, true, "Step Relay (Retentive)",     "READ-ONLY"},

    {"T", 0x54, 0, false, false,   0,  255, true, "Timer (1ms)",   "READ-ONLY"},
    {"T", 0x54, 0, false, false, 256,  511, true, "Timer (10ms)",  "READ-ONLY"},
    {"T", 0x54, 0, false, false, 512,  767, true, "Timer (100ms)", "READ-ONLY"},
    {"T", 0x54, 0, false, false, 768, 1023, true, "Timer (1s)",    "READ-ONLY"},

    {"C", 0x43, 0, false, false,    0,  139, true, "Counter (16-bit Retentive)",     "READ-ONLY"},
    {"C", 0x43, 0, false, false,  140, 1023, true, "Counter (16-bit Non-Retentive)", "READ-ONLY"},
    {"C", 0x43, 0, false, false, 1024, 1063, true, "Counter (32-bit Retentive)",     "READ-ONLY"},
    {"C", 0x43, 0, false, false, 1064, 1279, true, "Counter (32-bit Non-Retentive)", "READ-ONLY"},

    // ========================================================================
    // 16-BIT REGISTERS (alignment = 1)
    // ========================================================================
    {"D", 0x44, 1, true, false, 0, 7999, true, "Data Register (Retentive)", "READ/WRITE"},

    {"R", 0x52, 1, true,  false,     0,  2999, true, "Data Register (Retentive)",     "READ/WRITE"},
    {"R", 0x52, 1, true,  false,  3000, 34767, true, "Data Register (Non-Retentive)", "READ/WRITE"},
    // {"R", 0x52, 1, false, true,  34768, 35023, true, "Input Register (RESERVED)",     "RESERVED"},
    {"R", 0x52, 1, true,  false, 35024, 35279, true, "Output Register",               "READ/WRITE"},
    // R35280 - R43223 Special Register: NOT TESTED (PLC special-function area)
    {"R", 0x52, 1, true,  false, 43224, 47319, true, "Data Register (Retentive)",     "READ/WRITE"},

    // F17152-23039 mirrors R17152-23039 (firmware aliasing).
    {"F", 0x46, 1, true, false,    0,  8191, true, "High Speed File Register", "READ/WRITE"},
    {"F", 0x46, 1, true, false, 8192, 32767, true, "File Register (Standard)", "READ/WRITE"},

    // ========================================================================
    // 16-BIT WORD OVERLAYS (alignment = 16 for MPLC)
    // ========================================================================
    {"WX", 0x5758, 1, false, false, 0, 1023, true, "Word Input",  "READ-ONLY",  16},
    {"WY", 0x5759, 1, true,  false, 0, 1023, true, "Word Output", "READ/WRITE", 16},

    {"WM", 0x574D, 1, true,  false,    0, 8519, true, "Word Internal (Non-Retentive)", "READ/WRITE", 16},
    {"WM", 0x574D, 1, true,  false, 8520, 9119, true, "Word Internal (Retentive)",     "READ/WRITE", 16},
    // WM9120 - WM25599 (word view of Special Relay): NOT TESTED

    {"WS", 0x5753, 1, false, false, 0, 3103, true, "Word Step",  "READ-ONLY", 16},
    {"WT", 0x5754, 1, false, false, 0, 1023, true, "Word Timer", "READ-ONLY", 16},
    {"WC", 0x5743, 1, false, false, 0, 1279, true, "Word Counter","READ-ONLY", 16},

    {"RT", 0x5254, 1, false, false, 0, 1023, true, "Retentive Timer",   "READ-ONLY", 16},
    {"RC", 0x5243, 1, false, false, 0, 1024, true, "Retentive Counter", "READ-ONLY", 16},

    // ========================================================================
    // 32-BIT REGISTERS (alignment = 1)
    // ========================================================================
    {"DD", 0x4444, 2, true, false, 0, 7999, true, "Double Data", "READ/WRITE"},

    {"DR", 0x4452, 2, true,  false,     0,  2999, true, "Double Register (Retentive)",     "READ/WRITE"},
    {"DR", 0x4452, 2, true,  false,  3000, 34767, true, "Double Register (Non-Retentive)", "READ/WRITE"},
    // {"DR", 0x4452, 2, false, true,  34768, 35023, true, "Double Input Register (RESERVED)","RESERVED"},
    // end = 35278 (not 35279): DRn covers Rn + R(n+1), so DR35279 would touch R35280 (Special Register)
    {"DR", 0x4452, 2, true,  false, 35024, 35278, true, "Double Output Register",           "READ/WRITE"},
    // DR35280 - DR43223 (double view of Special Register): NOT TESTED
    {"DR", 0x4452, 2, true,  false, 43224, 47317, true, "Double Register (Retentive)",     "READ/WRITE"},

    {"DF", 0x4446, 2, true, false, 0, 32767, true, "Double File", "READ/WRITE"},

    // ========================================================================
    // 32-BIT WORD OVERLAYS (alignment = 32 for MPLC)
    // ========================================================================
    {"DWX", 0x445758, 2, false, false, 0, 991, true, "Double Word Input",  "READ-ONLY",  32},
    {"DWY", 0x445759, 2, true,  false, 0, 991, true, "Double Word Output", "READ/WRITE", 32},

    {"DWM", 0x44574D, 2, true,  false,    0, 8519, true, "Double Word Internal (Non-Retentive)", "READ/WRITE", 32},
    {"DWM", 0x44574D, 2, true,  false, 8520, 9101, true, "Double Word Internal (Retentive)",     "READ/WRITE", 32},
    // DWM9102 - DWM25599 (double-word view of Special Relay): NOT TESTED

    {"DWS", 0x445753, 2, false, false, 0, 3071, true, "Double Word Step",  "READ-ONLY", 32},
    {"DWT", 0x445754, 2, false, false, 0, 991, true, "Double Word Timer", "READ-ONLY", 32},
    {"DWC", 0x445743, 2, false, false, 0, 1247, true, "Double Word Counter","READ-ONLY", 32},

    {"DRT", 0x445254, 2, false, false, 0, 1023, true, "Double Retentive Timer",  "READ-ONLY", 32},
    {"DRC", 0x445243, 2, false, false, 0, 224, true, "Double Retentive Counter","READ-ONLY", 32},
};

// ============================================================================
//  TEST RESULT TRACKING
// ============================================================================

struct HardwareTestResult {
    std::string deviceType;
    int address;
    uint64_t expected;
    uint64_t actual;
    bool passed;
    bool skipped;
    bool reserved;
    std::string skipReason;
    std::string errorMessage;
};

class HardwareTestReporter {
public:
    std::vector<HardwareTestResult> results;
    std::map<std::string, std::vector<int>> failedAddressesPerDevice;
    std::map<std::string, std::vector<int>> skippedAddressesPerDevice;
    std::map<std::string, std::vector<int>> reservedAddressesPerDevice;
    std::map<std::string, int> totalPerDevice;
    std::map<std::string, int> passedPerDevice;
    std::map<std::string, int> failedPerDevice;
    std::map<std::string, int> skippedPerDevice;
    std::map<std::string, int> reservedPerDevice;
    std::map<std::string, bool> deviceSupported;

    int totalTests = 0, passedTests = 0, failedTests = 0, skippedTests = 0, reservedTests = 0;
    std::chrono::steady_clock::time_point startTime;
    std::string plcModel = "Unknown";
    std::string sdkVersion = "V1.2.0";
    int connectionType = 1;
    std::string ipAddress = "192.168.2.4";
    int port = 501;
    int timeoutMs = 3000;
    bool verbose = true;

    HardwareTestReporter() { startTime = std::chrono::steady_clock::now(); }

    void addResult(const HardwareTestResult& result) {
        results.push_back(result);
        totalTests++;
        totalPerDevice[result.deviceType]++;
        if (result.reserved) {
            reservedTests++;
            reservedPerDevice[result.deviceType]++;
            reservedAddressesPerDevice[result.deviceType].push_back(result.address);
        } else if (result.skipped) {
            skippedTests++;
            skippedPerDevice[result.deviceType]++;
            skippedAddressesPerDevice[result.deviceType].push_back(result.address);
        } else if (result.passed) {
            passedTests++;
            passedPerDevice[result.deviceType]++;
        } else {
            failedTests++;
            failedPerDevice[result.deviceType]++;
            failedAddressesPerDevice[result.deviceType].push_back(result.address);
        }
    }

    void markDeviceSupported(const std::string& deviceType, bool supported) {
        deviceSupported[deviceType] = supported;
    }

    bool isDeviceSupported(const std::string& deviceType) {
        auto it = deviceSupported.find(deviceType);
        return it != deviceSupported.end() ? it->second : true;
    }

    std::vector<std::pair<int, int>> addressesToRanges(const std::vector<int>& addresses) {
        if (addresses.empty()) return {};
        std::vector<int> sorted = addresses;
        std::sort(sorted.begin(), sorted.end());
        sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
        std::vector<std::pair<int, int>> ranges;
        int start = sorted[0], end = sorted[0];
        for (size_t i = 1; i < sorted.size(); i++) {
            if (sorted[i] == end + 1) { end = sorted[i]; }
            else { ranges.push_back({start, end}); start = sorted[i]; end = sorted[i]; }
        }
        ranges.push_back({start, end});
        return ranges;
    }

    std::string formatRanges(const std::vector<std::pair<int, int>>& ranges, int maxDisplay = 5) {
        std::stringstream ss;
        int count = 0;
        for (const auto& range : ranges) {
            if (count >= maxDisplay) { ss << "... (" << ranges.size() << " ranges total)"; break; }
            if (count > 0) ss << ", ";
            if (range.first == range.second) ss << range.first;
            else ss << range.first << "-" << range.second;
            count++;
        }
        return ss.str();
    }

    void printSummary() {
        auto endTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        auto seconds = duration.count() / 1000;
        auto minutes = seconds / 60;
        seconds = seconds % 60;

        std::cout << "\n" << std::string(80, '=') << std::endl;
        std::cout << "  FULL RANGE TEST SUMMARY REPORT" << std::endl;
        std::cout << std::string(80, '=') << std::endl;
        std::cout << "  PLC Model:       " << plcModel << std::endl;
        std::cout << "  SDK Version:     " << sdkVersion << std::endl;
        std::cout << "  Total Tests:     " << totalTests << std::endl;
        std::cout << "  Passed:          " << passedTests << std::endl;
        std::cout << "  Failed:          " << failedTests << std::endl;
        std::cout << "  Skipped:         " << skippedTests << std::endl;
        std::cout << "  Reserved:        " << reservedTests << std::endl;
        std::cout << "  Pass Rate:       " << std::fixed << std::setprecision(2)
                  << (totalTests > 0 ? (double)(passedTests + skippedTests + reservedTests) / totalTests * 100 : 0) << "%" << std::endl;
        std::cout << "  Actual Success:  " << std::fixed << std::setprecision(2)
                  << (totalTests > 0 ? (double)passedTests / totalTests * 100 : 0) << "%" << std::endl;
        std::cout << "  Duration:        " << minutes << "m " << seconds << "s" << std::endl;
        std::cout << std::string(80, '=') << std::endl;

        std::cout << "\nDEVICE BREAKDOWN:" << std::endl;
        std::cout << std::string(100, '-') << std::endl;
        std::cout << std::left << std::setw(10) << "Device"
                  << std::setw(10) << "Total"
                  << std::setw(10) << "Passed"
                  << std::setw(10) << "Failed"
                  << std::setw(10) << "Skipped"
                  << std::setw(10) << "Reserved"
                  << std::setw(12) << "Status"
                  << std::setw(15) << "Support" << std::endl;
        std::cout << std::string(100, '-') << std::endl;

        for (const auto& device : totalPerDevice) {
            int total = totalPerDevice[device.first];
            int passed = passedPerDevice[device.first];
            int failed = failedPerDevice[device.first];
            int skipped = skippedPerDevice[device.first];
            int reserved = reservedPerDevice[device.first];
            bool supported = isDeviceSupported(device.first);
            std::string status = (failed == 0) ? "PASS" : (passed == 0 && failed > 0) ? "FAIL" : "PARTIAL";
            std::string support = supported ? "SUPPORTED" : "NOT SUPPORTED";
            std::cout << std::left << std::setw(10) << device.first
                      << std::setw(10) << total
                      << std::setw(10) << passed
                      << std::setw(10) << failed
                      << std::setw(10) << skipped
                      << std::setw(10) << reserved
                      << std::setw(12) << status
                      << std::setw(15) << support << std::endl;
        }
        std::cout << std::string(100, '-') << std::endl;

        if (!failedAddressesPerDevice.empty()) {
            std::cout << "\nFAILED ADDRESSES BY DEVICE (with expected/actual/error):" << std::endl;
            std::cout << std::string(80, '-') << std::endl;
            for (const auto& dev : failedAddressesPerDevice) {
                std::cout << "  " << dev.first << " (" << dev.second.size() << " total):" << std::endl;
                for (int addr : dev.second) {
                    for (const auto& r : results) {
                        if (r.deviceType == dev.first && r.address == addr &&
                            !r.passed && !r.skipped && !r.reserved) {
                            std::cout << "    " << r.deviceType << r.address
                                      << "  expected=0x" << std::hex << r.expected
                                      << "  actual=0x" << std::hex << r.actual
                                      << std::dec;
                            if (!r.errorMessage.empty())
                                std::cout << "  error=\"" << r.errorMessage << "\"";
                            std::cout << std::endl;
                            break;
                        }
                    }
                }
            }
            std::cout << std::string(80, '-') << std::endl;
        }

        if (!skippedAddressesPerDevice.empty()) {
            std::cout << "\nSKIPPED ADDRESSES BY DEVICE:" << std::endl;
            std::cout << std::string(80, '-') << std::endl;
            for (const auto& dev : skippedAddressesPerDevice) {
                auto ranges = addressesToRanges(dev.second);
                std::cout << "  " << dev.first << ": " << formatRanges(ranges, 10)
                          << " (" << dev.second.size() << " total)" << std::endl;
            }
            std::cout << std::string(80, '-') << std::endl;
        }

        if (!reservedAddressesPerDevice.empty()) {
            std::cout << "\nRESERVED ADDRESSES BY DEVICE (System Reserved - Read Only):" << std::endl;
            std::cout << std::string(80, '-') << std::endl;
            for (const auto& dev : reservedAddressesPerDevice) {
                auto ranges = addressesToRanges(dev.second);
                std::cout << "  " << dev.first << ": " << formatRanges(ranges, 10)
                          << " (" << dev.second.size() << " total) - SYSTEM RESERVED" << std::endl;
            }
            std::cout << std::string(80, '-') << std::endl;
        }
    }

    void generateReport(const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) return;

        auto endTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        auto seconds = duration.count() / 1000;
        auto minutes = seconds / 60;
        seconds = seconds % 60;

        file << "==============================================================================\n";
        file << "  Fatek Communication SDK - FULL RANGE TEST REPORT\n";
        file << "==============================================================================\n";
        file << "  Generated:    " << getCurrentTime() << "\n";
        file << "  PLC Model:    " << plcModel << "\n";
        file << "  SDK Version:  " << sdkVersion << "\n";
        file << "==============================================================================\n\n";

        file << "TEST CONFIGURATION:\n";
        file << "  Connection Type: " << (connectionType == 1 ? "Ethernet" : connectionType == 2 ? "Serial" : "USB") << "\n";
        file << "  PLC IP: " << ipAddress << "\n";
        file << "  PLC Port: " << port << "\n";
        file << "  Timeout: " << timeoutMs << " ms\n";
        file << "  Verbose: " << (verbose ? "YES" : "NO") << "\n\n";

        file << "STATISTICS:\n";
        file << "  Total Tests:     " << totalTests << "\n";
        file << "  Passed:          " << passedTests << "\n";
        file << "  Failed:          " << failedTests << "\n";
        file << "  Skipped:         " << skippedTests << "\n";
        file << "  Reserved:        " << reservedTests << "\n";
        file << "  Pass Rate:       " << std::fixed << std::setprecision(2)
             << (totalTests > 0 ? (double)(passedTests + skippedTests + reservedTests) / totalTests * 100 : 0) << "%\n";
        file << "  Actual Success:  " << std::fixed << std::setprecision(2)
             << (totalTests > 0 ? (double)passedTests / totalTests * 100 : 0) << "%\n";
        file << "  Duration:        " << minutes << "m " << seconds << "s\n\n";

        file << "DEVICE BREAKDOWN:\n";
        file << std::string(100, '-') << "\n";
        file << std::left << std::setw(12) << "Device"
             << std::setw(10) << "Total"
             << std::setw(10) << "Passed"
             << std::setw(10) << "Failed"
             << std::setw(10) << "Skipped"
             << std::setw(10) << "Reserved"
             << std::setw(15) << "Status" << "\n";
        file << std::string(100, '-') << "\n";

        for (const auto& device : totalPerDevice) {
            int total = totalPerDevice[device.first];
            int passed = passedPerDevice[device.first];
            int failed = failedPerDevice[device.first];
            int skipped = skippedPerDevice[device.first];
            int reserved = reservedPerDevice[device.first];
            bool supported = isDeviceSupported(device.first);
            std::string status = supported ? "SUPPORTED" : "NOT SUPPORTED";
            if (failed == 0) status += " - PASS";
            else if (passed == 0 && failed > 0) status += " - FAIL";
            else status += " - PARTIAL";
            file << std::left << std::setw(12) << device.first
                 << std::setw(10) << total
                 << std::setw(10) << passed
                 << std::setw(10) << failed
                 << std::setw(10) << skipped
                 << std::setw(10) << reserved
                 << std::setw(15) << status << "\n";
        }
        file << std::string(100, '-') << "\n\n";

        if (!failedAddressesPerDevice.empty()) {
            file << "FAILED ADDRESSES BY DEVICE (with expected/actual/error):\n";
            file << std::string(80, '-') << "\n";
            for (const auto& dev : failedAddressesPerDevice) {
                file << dev.first << "  (" << dev.second.size() << " total):\n";
                for (int addr : dev.second) {
                    for (const auto& r : results) {
                        if (r.deviceType == dev.first
                            && r.address == addr
                            && !r.passed && !r.skipped && !r.reserved) {
                            file << "  " << r.deviceType << r.address
                                 << "  expected=0x" << std::hex << r.expected
                                 << "  actual=0x"   << std::hex << r.actual
                                 << std::dec;
                            if (!r.errorMessage.empty())
                                file << "  error=\"" << r.errorMessage << "\"";
                            file << "\n";
                            break;
                        }
                    }
                }
                file << "\n";
            }
            file << std::string(80, '-') << "\n\n";
        }

        if (!skippedAddressesPerDevice.empty()) {
            file << "SKIPPED ADDRESSES:\n";
            file << std::string(60, '-') << "\n";
            for (const auto& dev : skippedAddressesPerDevice) {
                auto ranges = addressesToRanges(dev.second);
                file << dev.first << ": " << formatRanges(ranges, 20)
                     << " (" << dev.second.size() << " total)\n";
            }
            file << std::string(60, '-') << "\n\n";
        }

        if (!reservedAddressesPerDevice.empty()) {
            file << "RESERVED ADDRESSES (System Reserved):\n";
            file << std::string(60, '-') << "\n";
            for (const auto& dev : reservedAddressesPerDevice) {
                auto ranges = addressesToRanges(dev.second);
                file << dev.first << ": " << formatRanges(ranges, 20)
                     << " (" << dev.second.size() << " total) - SYSTEM RESERVED\n";
            }
            file << std::string(60, '-') << "\n\n";
        }

        file << "\n==============================================================================\n";
        file.close();
        std::cout << "\nReport generated: " << filename << std::endl;
    }

private:
    std::string getCurrentTime() {
        time_t now = time(nullptr);
        char buf[64];
#ifdef _WIN32
        ctime_s(buf, sizeof(buf), &now);
#else
        ctime_r(&now, buf);
#endif
        std::string timeStr(buf);
        if (!timeStr.empty() && timeStr.back() == '\n') timeStr.pop_back();
        return timeStr;
    }
};

// ============================================================================
//  HARDWARE TEST GLOBAL VARIABLES
// ============================================================================

struct HardwareTestConfig {
    int connectionType = 1;
    std::string ipAddress = "192.168.2.4";
    int port = 501;
    std::string comPort = "COM3";
    int baudRate = 9600;
    int timeoutMs = 3000;
    int retryCount = 3;
    uint8_t stationId = 1;
    bool verbose = true;
    bool stopOnError = false;
    std::string plcModel = "Unknown";
};

HardwareTestConfig g_hwConfig;
HardwareTestReporter g_hwReporter;
std::unique_ptr<MPlc::Client> g_hwClient;
bool g_hwConnected = false;

// ============================================================================
//  HELPER FUNCTIONS
// ============================================================================

void hwPrintHeader(const std::string& title) {
    std::cout << "\n" << std::string(60, '-') << std::endl;
    std::cout << "  " << title << std::endl;
    std::cout << std::string(60, '-') << std::endl;
}

void hwRecordResult(const std::string& deviceType, int address,
                    uint64_t expected, uint64_t actual, bool passed,
                    bool skipped = false, bool reserved = false,
                    const std::string& error = "",
                    const std::string& skipReason = "") {
    HardwareTestResult result;
    result.deviceType = deviceType;
    result.address = address;
    result.expected = expected;
    result.actual = actual;
    result.passed = passed;
    result.skipped = skipped;
    result.reserved = reserved;
    result.skipReason = skipReason.empty() ? error : skipReason;
    result.errorMessage = error;
    g_hwReporter.addResult(result);

    if (reserved) {
        if (g_hwConfig.verbose) std::cout << "  " << deviceType << address << " = RESERVED\n";
    } else if (skipped) {
        if (g_hwConfig.verbose) std::cout << "  " << deviceType << address << " = SKIPPED\n";
    } else if (passed) {
        if (g_hwConfig.verbose) std::cout << "  " << deviceType << address << " = " << actual << " (PASS)\n";
    } else {
        if (g_hwConfig.verbose) std::cout << "  " << deviceType << address << " = FAILED: " << error << "\n";
    }
}

// ============================================================================
//  CONNECTION FUNCTIONS
// ============================================================================

bool hwSelectConnectionType() {
    std::cout << "\n========================================\n";
    std::cout << "  SELECT CONNECTION TYPE\n";
    std::cout << "========================================\n";
    std::cout << "  1. Ethernet (TCP/IP)\n";
    std::cout << "  2. Serial (COM port)\n";
    std::cout << "  3. USB (Auto-detect COM port)\n";
    std::cout << "========================================\n";
    std::cout << "Enter choice (1-3): ";

    int choice;
    std::cin >> choice;
    std::cin.ignore();
    if (choice < 1 || choice > 3) { std::cout << "Invalid choice!\n"; return false; }
    g_hwConfig.connectionType = choice;
    return true;
}

bool hwConnectEthernet() {
    std::cout << "\n--- Ethernet Connection ---\n";
    std::string ip;
    int port;
    std::cout << "Enter PLC IP address [192.168.2.4]: ";
    std::getline(std::cin, ip);
    if (ip.empty()) ip = "192.168.2.4";
    std::cout << "Enter PLC port [501]: ";
    std::string portStr;
    std::getline(std::cin, portStr);
    port = portStr.empty() ? 501 : std::stoi(portStr);

    g_hwConfig.ipAddress = ip;
    g_hwConfig.port = port;

    MPlc::ConnectionParams cppParams;
    cppParams.ipAddress = ip;
    cppParams.port = port;
    cppParams.timeoutMs = g_hwConfig.timeoutMs;
    cppParams.retryCount = g_hwConfig.retryCount;
    cppParams.stationId = g_hwConfig.stationId;

    try {
        g_hwClient->connect(cppParams);
        g_hwConnected = true;
        std::cout << "\n  Connected to PLC via Ethernet!\n";
        return true;
    } catch (const MPlc::PlcException& e) {
        std::cout << "\n  Connection failed: " << e.what() << std::endl;
        return false;
    }
}

bool hwConnectSerial() {
    std::cout << "\n--- Serial Connection ---\n";
    std::string portName;
    int baudRate;
    std::cout << "Enter COM port [COM1]: ";
    std::getline(std::cin, portName);
    if (portName.empty()) portName = "COM1";
    std::cout << "Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ";
    std::string baudStr;
    std::getline(std::cin, baudStr);
    baudRate = baudStr.empty() ? 9600 : std::stoi(baudStr);

    g_hwConfig.comPort = portName;
    g_hwConfig.baudRate = baudRate;

    MPlc::ExtendedConnectionParams cppParams;
    cppParams.type = MPlc::ConnectionType::SERIAL;
    cppParams.timeoutMs = g_hwConfig.timeoutMs;
    cppParams.retryCount = g_hwConfig.retryCount;
    cppParams.stationId = g_hwConfig.stationId;
    cppParams.serial.portName = portName;
    cppParams.serial.baudRate = baudRate;
    cppParams.serial.dataBits = 8;
    cppParams.serial.stopBits = 1;
    cppParams.serial.parity = 'N';

    try {
        g_hwClient->connectEx(cppParams);
        g_hwConnected = true;
        std::cout << "\n  Connected to PLC via Serial!\n";
        return true;
    } catch (const MPlc::PlcException& e) {
        std::cout << "\n  Connection failed: " << e.what() << std::endl;
        return false;
    }
}

bool hwConnectUSB() {
    std::cout << "\n--- USB Connection (Auto-Detect) ---\n";
    auto devices = enumerateComPorts();

    if (devices.empty()) {
        std::cout << "\n  No COM ports found!\n";
        std::cout << "  1. Make sure USB cable is connected\n";
        std::cout << "  2. Make sure device drivers are installed\n";
        std::cin.get();
        return false;
    }

    std::cout << "\n|-----------------------------------------------------------------|\n";
    std::cout << "|                      Available COM Ports                        |\n";
    std::cout << "|-----------------------------------------------------------------|\n";
    std::cout << "| #  | Port             | Description                             |\n";
    std::cout << "|----|------------------|-----------------------------------------|\n";

    int fatekIndex = -1;
    for (size_t i = 0; i < devices.size(); i++) {
        std::string marker = devices[i].isFatek ? " Fatek MPLC" : "";
        std::cout << "| " << std::setw(2) << std::right << (i + 1)
                  << " | " << std::setw(16) << std::left << devices[i].portName
                  << " | " << std::setw(39) << std::left << devices[i].description
                  << marker << " |\n";
        if (devices[i].isFatek && fatekIndex == -1) fatekIndex = (int)i;
    }
    std::cout << "|----|------------------|-----------------------------------------|\n";
    std::cout << "|  0 | Cancel           |                                         |\n";
    std::cout << "|-----------------------------------------------------------------|\n";

    int choice;
    if (fatekIndex != -1) {
        std::cout << "\n Fatek MPLC detected on " << devices[fatekIndex].portName
                  << " (Option " << (fatekIndex + 1) << ")\n";
        std::cout << "Press Enter to auto-select, or enter a different number: ";
        std::string input;
        std::getline(std::cin, input);
        choice = input.empty() ? fatekIndex + 1 : std::stoi(input);
    } else {
        std::cout << "\nSelect COM port (1-" << devices.size() << ") or 0 to cancel: ";
        std::cin >> choice;
        std::cin.ignore();
    }

    if (choice == 0 || choice < 0 || choice > (int)devices.size()) {
        std::cout << "Cancelled.\n";
        return false;
    }

    int selected = choice - 1;
    std::string portName = devices[selected].portName;
    std::cout << "\nSelected: " << portName << " - " << devices[selected].description << std::endl;

    std::cout << "Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: ";
    std::string baudStr;
    std::getline(std::cin, baudStr);
    int baudRate = baudStr.empty() ? 9600 : std::stoi(baudStr);

    g_hwConfig.comPort = portName;
    g_hwConfig.baudRate = baudRate;

    MPlc::ExtendedConnectionParams cppParams;
    cppParams.type = MPlc::ConnectionType::USB;
    cppParams.timeoutMs = g_hwConfig.timeoutMs;
    cppParams.retryCount = g_hwConfig.retryCount;
    cppParams.stationId = g_hwConfig.stationId;
    cppParams.serial.portName = portName;
    cppParams.serial.baudRate = baudRate;
    cppParams.serial.dataBits = 8;
    cppParams.serial.stopBits = 1;
    cppParams.serial.parity = 'N';

    try {
        g_hwClient->connectEx(cppParams);
        g_hwConnected = true;
        std::cout << "\n  Connected to PLC via USB!\n";
        return true;
    } catch (const MPlc::PlcException& e) {
        std::cout << "\n  Connection failed: " << e.what() << std::endl;
        return false;
    }
}

// ============================================================================
//  PLC MODEL AUTO-DETECTION
// ============================================================================

struct PLCInfo {
    std::string model;
    std::string series;
    bool isDetected;
};

PLCInfo detectPLCModel() {
    PLCInfo info;
    info.isDetected = false;
    info.model = "Unknown";
    info.series = "Unknown";

    if (!g_hwClient || !g_hwConnected) {
        return info;
    }

    try {
        auto status = g_hwClient->getSystemStatus();
        if (!status.isRunning) {
            std::cout << "  PLC is STOPPED. Model detection may be limited.\n";
        }

        bool supportsD = false, supportsR = false, supportsF = false, supports32 = false;
        bool supportsWX = false, supportsWY = false, supportsWM = false;
        bool supportsDD = false, supportsDR = false, supportsDF = false;

        try { g_hwClient->read("D0"); supportsD = true; } catch (...) {}
        try { g_hwClient->read("R0"); supportsR = true; } catch (...) {}
        try { g_hwClient->read("F0"); supportsF = true; } catch (...) {}
        try { g_hwClient->read("DD0"); supports32 = true; } catch (...) {}
        try { g_hwClient->read("WX0"); supportsWX = true; } catch (...) {}
        try { g_hwClient->read("WY0"); supportsWY = true; } catch (...) {}
        try { g_hwClient->read("WM0"); supportsWM = true; } catch (...) {}
        try { g_hwClient->read("DD0"); supportsDD = true; } catch (...) {}
        try { g_hwClient->read("DR0"); supportsDR = true; } catch (...) {}
        try { g_hwClient->read("DF0"); supportsDF = true; } catch (...) {}

        std::string modelStr;
        try {
            for (int i = 0; i < 10; i++) {
                uint32_t val = g_hwClient->read("D" + std::to_string(i));
                if (val >= 0x20 && val <= 0x7E) {
                    modelStr += (char)val;
                }
            }
        } catch (...) {}

        uint16_t modelCode = 0;
        try {
            modelCode = (uint16_t)g_hwClient->read("R35000");
        } catch (...) {}

        if (modelCode != 0) {
            std::map<uint16_t, std::string> modelMap = {
                {0x0001, "MQ2M0-1616"},
                {0x0002, "MQ2M1-1616"},
                {0x0003, "MQ2M3-1616"},
                {0x0004, "MQ2M6-1616"},
                {0x0010, "MAIN0-1616"},
                {0x0011, "MAIN3-1616"},
                {0x0012, "MA114-1616"},
                {0x0020, "MU2C4-1616"},
                {0x0021, "MU2C6-1616"},
                {0x0022, "MU3C2-1616"},
                {0x0023, "MU3C3-1616"},
                {0x0024, "MU3C4-1616"},
                {0x0025, "MU3C5-1616"},
                {0x0026, "MU3C6-1616"},
                {0x0030, "M52C4-1616"},
                {0x0031, "M52C5-1616"},
                {0x0032, "M53C6-1616"},
                {0x0040, "ME2C3-1616"},
                {0x0041, "ME2C4-1616"},
                {0x0042, "ME2C5-1616"},
                {0x0043, "ME3C6-1616"},
            };

            auto it = modelMap.find(modelCode);
            if (it != modelMap.end()) {
                info.model = it->second;
                info.isDetected = true;
            }
        }

        if (!info.isDetected) {
            if (supportsD && supportsR && supportsF && supports32 &&
                supportsWX && supportsWY && supportsWM &&
                supportsDD && supportsDR && supportsDF) {
                info.model = "M-Series (Advanced)";
                info.isDetected = true;
            } else if (supportsD && supportsR && supportsF) {
                info.model = "M-Series (Standard)";
                info.isDetected = true;
            } else if (supportsD && supportsR) {
                info.model = "M-Series (Compact)";
                info.isDetected = true;
            } else if (supportsD) {
                info.model = "M-Series (Basic)";
                info.isDetected = true;
            }
        }

        if (!modelStr.empty() && !info.isDetected) {
            for (const std::string& prefix : {
                "MQ2M0", "MQ2M1", "MQ2M3", "MQ2M6",
                "MAIN0", "MAIN3", "MA114",
                "MU2C4", "MU2C6", "MU3C2", "MU3C3", "MU3C4", "MU3C5", "MU3C6",
                "M52C4", "M52C5", "M53C6",
                "ME2C3", "ME2C4", "ME2C5", "ME3C6"
            }) {
                if (modelStr.find(prefix) != std::string::npos) {
                    info.model = prefix + "-1616";
                    info.isDetected = true;
                    break;
                }
            }
        }

        if (!info.isDetected) {
            info.model = "M-Series (Unknown Variant)";
            info.isDetected = true;
        }

        std::cout << "  Detected PLC Model: " << info.model << std::endl;
        std::cout << "  Features: D:" << (supportsD ? "(YES)" : "(NO)")
                  << " R:" << (supportsR ? "(YES)" : "(NO)")
                  << " F:" << (supportsF ? "(YES)" : "(NO)")
                  << " 32-bit:" << (supports32 ? "(YES)" : "(NO)")
                  << " WX:" << (supportsWX ? "(YES)" : "(NO)")
                  << " WY:" << (supportsWY ? "(YES)" : "(NO)")
                  << " WM:" << (supportsWM ? "(YES)" : "(NO)") << std::endl;

    } catch (const std::exception& e) {
        std::cout << "  Could not detect PLC model: " << e.what() << std::endl;
        info.model = "Unknown (Detection Failed)";
        info.isDetected = false;
    }

    return info;
}

bool hwConnectToPLC() {
    std::cout << "\n========================================\n";
    std::cout << "  CONNECTING TO PLC\n";
    std::cout << "========================================\n";

    try {
        g_hwClient = std::make_unique<MPlc::Client>();
    } catch (const MPlc::PlcException& e) {
        std::cout << "  Failed to create client: " << e.what() << std::endl;
        return false;
    }

    if (!hwSelectConnectionType()) return false;

    bool success = false;
    if (g_hwConfig.connectionType == 1) success = hwConnectEthernet();
    else if (g_hwConfig.connectionType == 2) success = hwConnectSerial();
    else success = hwConnectUSB();

    if (success) {
        std::cout << "\nDetecting PLC model...\n";
        auto plcInfo = detectPLCModel();

        g_hwReporter.plcModel = plcInfo.model;
        g_hwConfig.plcModel = plcInfo.model;

        std::cout << "  Using PLC Model: " << g_hwReporter.plcModel << " for testing\n";
    }
    return success;
}

void hwDisconnectPLC() {
    if (g_hwConnected && g_hwClient) {
        try { g_hwClient->disconnect(); } catch (...) {}
        g_hwClient.reset();
        g_hwConnected = false;
        std::cout << "Disconnected from PLC\n";
    }
}

// ============================================================================
//  TEST FUNCTIONS WITH ALIGNMENT-AWARE ITERATION
// ============================================================================

bool hwIsDeviceSupported(const DeviceRange& range) {
    if (!g_hwClient || !g_hwConnected) return false;
    if (g_hwReporter.isDeviceSupported(range.name)) return true;

    std::string addrStr = range.name + std::to_string(range.startAddr);
    try {
        if (range.dataType == 0) g_hwClient->readBit(addrStr);
        else if (range.dataType == 1) g_hwClient->readUInt16(addrStr);
        else g_hwClient->readUInt32(addrStr);
        g_hwReporter.markDeviceSupported(range.name, true);
        return true;
    } catch (const MPlc::PlcException& e) {
        std::string error = e.what();
        if (error.find("Illegal") != std::string::npos ||
            error.find("invalid") != std::string::npos ||
            error.find("address") != std::string::npos) {
            g_hwReporter.markDeviceSupported(range.name, false);
            return false;
        }
        g_hwReporter.markDeviceSupported(range.name, true);
        return true;
    }
}

void hwTestFullRange16Bit(const DeviceRange& range) {
    if (!hwIsDeviceSupported(range)) {
        std::cout << "    " << range.name << " not supported on this PLC. Skipping.\n";
        for (int addr = range.startAddr; addr <= range.endAddr; addr++) {
            hwRecordResult(range.name, addr, 0, 0, false, true, false, "Device type not supported", "DEVICE_NOT_SUPPORTED");
        }
        return;
    }

    std::string accessStr = range.isReserved ? "RESERVED" : range.accessType;
    hwPrintHeader("FULL RANGE: " + range.name + " (" + std::to_string(range.startAddr) + " to " +
                  std::to_string(range.endAddr) + ") - " + range.description + " [" + accessStr + "]");

    int step = (range.alignment > 0) ? range.alignment : 1;
    int start = range.startAddr;
    if (step > 1 && (start % step) != 0) {
        start = ((start / step) + 1) * step;
    }
    int totalAddresses = (start > range.endAddr) ? 0 : ((range.endAddr - start) / step + 1);
    if (totalAddresses == 0) {
        std::cout << "  No aligned addresses in range. Skipping.\n";
        return;
    }

    int passedCount = 0, failedCount = 0, skippedCount = 0, reservedCount = 0;
    int progressStep = (totalAddresses / 20) + 1;

    std::cout << "  Testing " << totalAddresses << " addresses (step=" << step << ", start=" << start << ")...\n";
    std::cout << "  Access Type: " << accessStr << "\n";
    std::cout << "  Is Reserved: " << (range.isReserved ? "YES (Skip entirely)" : "NO (Test normally)") << "\n";

    auto startTime = std::chrono::steady_clock::now();
    const int DELAY_MS = 15;

    for (int addr = start; addr <= range.endAddr; addr += step) {
        if (!g_hwConnected || !g_hwClient) {
            std::cout << "\n  Connection lost! Stopping test.\n";
            return;
        }

        std::string addrStr = range.name + std::to_string(addr);

        if (range.isReserved) {
            hwRecordResult(range.name, addr, 0, 0, false, false, true, "System Reserved", "SYSTEM_RESERVED");
            reservedCount++;
            continue;
        }

        if (!range.writable) {
            try {
                uint16_t readVal = g_hwClient->readUInt16(addrStr);
                hwRecordResult(range.name, addr, 0, readVal, true, false, false, "", "");
                passedCount++;
                std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_MS / 2));
            } catch (const MPlc::PlcException& e) {
                std::string error = e.what();
                if (error.find("Illegal") != std::string::npos ||
                    error.find("invalid") != std::string::npos ||
                    error.find("address") != std::string::npos) {
                    hwRecordResult(range.name, addr, 0, 0, false, true, false, error, "ILLEGAL_ADDRESS");
                    skippedCount++;
                } else {
                    hwRecordResult(range.name, addr, 0, 0, false, false, false, error, "");
                    failedCount++;
                }
            }
            continue;
        }

        uint16_t testVal = (uint16_t)((addr % 65535) + 1);
        try {
            g_hwClient->writeUInt16(addrStr, testVal);
            std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_MS));
            uint16_t readVal = g_hwClient->readUInt16(addrStr);
            std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_MS / 2));

            bool passed = (readVal == testVal);
            if (passed) {
                passedCount++;
                hwRecordResult(range.name, addr, testVal, readVal, true, false, false, "", "");
            } else {
                failedCount++;
                std::ostringstream ss;
                ss << "Value mismatch: wrote 0x" << std::hex << testVal
                   << " read 0x" << readVal;
                hwRecordResult(range.name, addr, testVal, readVal, false, false, false, ss.str(), "");
            }
        } catch (const MPlc::PlcException& e) {
            std::string error = e.what();
            if (error.find("Illegal") != std::string::npos ||
                error.find("invalid") != std::string::npos ||
                error.find("address") != std::string::npos) {
                hwRecordResult(range.name, addr, testVal, 0, false, true, false, error, "ILLEGAL_ADDRESS");
                skippedCount++;
            } else if (error.find("Emergency") != std::string::npos ||
                       error.find("stop") != std::string::npos ||
                       error.find("RUN") != std::string::npos) {
                hwRecordResult(range.name, addr, testVal, 0, false, false, true, error, "SYSTEM_RESERVED");
                reservedCount++;
            } else {
                hwRecordResult(range.name, addr, testVal, 0, false, false, false, error, "");
                failedCount++;
            }
        }

        if ((addr - start) % progressStep == 0 && addr > start) {
            int progress = (addr - start) * 100 / totalAddresses;
            std::cout << "\r  Progress: " << progress << "% (" << (addr - start)
                      << "/" << totalAddresses << ") - Passed: " << passedCount
                      << ", Failed: " << failedCount << ", Skipped: " << skippedCount
                      << ", Reserved: " << reservedCount << std::flush;
        }
    }

    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    std::cout << "\r  Progress: 100% (" << totalAddresses << "/" << totalAddresses << ")\n";
    std::cout << "  Results: " << passedCount << " passed, " << failedCount << " failed, "
              << skippedCount << " skipped, " << reservedCount << " reserved\n";
    std::cout << "  Time: " << duration.count() << " ms\n";
}

void hwTestFullRange32Bit(const DeviceRange& range) {
    if (!hwIsDeviceSupported(range)) {
        std::cout << "    " << range.name << " not supported on this PLC. Skipping.\n";
        for (int addr = range.startAddr; addr <= range.endAddr; addr++) {
            hwRecordResult(range.name, addr, 0, 0, false, true, false, "Device type not supported", "DEVICE_NOT_SUPPORTED");
        }
        return;
    }

    std::string accessStr = range.isReserved ? "RESERVED" : range.accessType;
    hwPrintHeader("FULL RANGE: " + range.name + " (" + std::to_string(range.startAddr) + " to " +
                  std::to_string(range.endAddr) + ") - " + range.description + " [" + accessStr + "]");

    int step = (range.alignment > 0) ? range.alignment : 1;
    int start = range.startAddr;
    if (step > 1 && (start % step) != 0) {
        start = ((start / step) + 1) * step;
    }
    int totalAddresses = (start > range.endAddr) ? 0 : ((range.endAddr - start) / step + 1);
    if (totalAddresses == 0) {
        std::cout << "  No aligned addresses in range. Skipping.\n";
        return;
    }

    int passedCount = 0, failedCount = 0, skippedCount = 0, reservedCount = 0;
    int progressStep = (totalAddresses / 20) + 1;

    std::cout << "  Testing " << totalAddresses << " addresses (step=" << step << ", start=" << start << ")...\n";
    std::cout << "  Access Type: " << accessStr << "\n";
    std::cout << "  Is Reserved: " << (range.isReserved ? "YES (Skip entirely)" : "NO (Test normally)") << "\n";

    auto startTime = std::chrono::steady_clock::now();
    const int DELAY_MS = 20;

    for (int addr = start; addr <= range.endAddr; addr += step) {
        if (!g_hwConnected || !g_hwClient) {
            std::cout << "\n  Connection lost! Stopping test.\n";
            return;
        }

        std::string addrStr = range.name + std::to_string(addr);

        if (range.isReserved) {
            hwRecordResult(range.name, addr, 0, 0, false, false, true, "System Reserved", "SYSTEM_RESERVED");
            reservedCount++;
            continue;
        }

        if (!range.writable) {
            try {
                uint32_t readVal = g_hwClient->readUInt32(addrStr);
                hwRecordResult(range.name, addr, 0, readVal, true, false, false, "", "");
                passedCount++;
                std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_MS / 2));
            } catch (const MPlc::PlcException& e) {
                std::string error = e.what();
                if (error.find("Illegal") != std::string::npos ||
                    error.find("invalid") != std::string::npos ||
                    error.find("address") != std::string::npos) {
                    hwRecordResult(range.name, addr, 0, 0, false, true, false, error, "ILLEGAL_ADDRESS");
                    skippedCount++;
                } else {
                    hwRecordResult(range.name, addr, 0, 0, false, false, false, error, "");
                    failedCount++;
                }
            }
            continue;
        }

        uint32_t testVal = (uint32_t)((addr * 0x12345678) % 0xFFFFFFFF);
        if (testVal == 0) testVal = 0x12345678;

        try {
            g_hwClient->writeUInt32(addrStr, testVal);
            std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_MS));
            uint32_t readVal = g_hwClient->readUInt32(addrStr);
            std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_MS / 2));

            bool passed = (readVal == testVal);
            if (passed) {
                passedCount++;
                hwRecordResult(range.name, addr, testVal, readVal, true, false, false, "", "");
            } else {
                failedCount++;
                std::ostringstream ss;
                ss << "Value mismatch: wrote 0x" << std::hex << testVal
                   << " read 0x" << readVal;
                hwRecordResult(range.name, addr, testVal, readVal, false, false, false, ss.str(), "");
            }
        } catch (const MPlc::PlcException& e) {
            std::string error = e.what();
            if (error.find("Illegal") != std::string::npos ||
                error.find("invalid") != std::string::npos ||
                error.find("address") != std::string::npos) {
                hwRecordResult(range.name, addr, testVal, 0, false, true, false, error, "ILLEGAL_ADDRESS");
                skippedCount++;
            } else if (error.find("Emergency") != std::string::npos ||
                       error.find("stop") != std::string::npos ||
                       error.find("RUN") != std::string::npos) {
                hwRecordResult(range.name, addr, testVal, 0, false, false, true, error, "SYSTEM_RESERVED");
                reservedCount++;
            } else {
                hwRecordResult(range.name, addr, testVal, 0, false, false, false, error, "");
                failedCount++;
            }
        }

        if ((addr - start) % progressStep == 0 && addr > start) {
            int progress = (addr - start) * 100 / totalAddresses;
            std::cout << "\r  Progress: " << progress << "% (" << (addr - start)
                      << "/" << totalAddresses << ") - Passed: " << passedCount
                      << ", Failed: " << failedCount << ", Skipped: " << skippedCount
                      << ", Reserved: " << reservedCount << std::flush;
        }
    }

    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    std::cout << "\r  Progress: 100% (" << totalAddresses << "/" << totalAddresses << ")\n";
    std::cout << "  Results: " << passedCount << " passed, " << failedCount << " failed, "
              << skippedCount << " skipped, " << reservedCount << " reserved\n";
    std::cout << "  Time: " << duration.count() << " ms\n";
}

void hwTestFullRangeDiscrete(const DeviceRange& range) {
    if (!hwIsDeviceSupported(range)) {
        std::cout << "    " << range.name << " not supported on this PLC. Skipping.\n";
        for (int addr = range.startAddr; addr <= range.endAddr; addr++) {
            hwRecordResult(range.name, addr, 0, 0, false, true, false, "Device type not supported", "DEVICE_NOT_SUPPORTED");
        }
        return;
    }

    std::string accessStr = range.isReserved ? "RESERVED" : range.accessType;
    hwPrintHeader("FULL RANGE: " + range.name + " (" + std::to_string(range.startAddr) + " to " +
                  std::to_string(range.endAddr) + ") - " + range.description + " [" + accessStr + "]");

    int step = (range.alignment > 0) ? range.alignment : 1;
    int start = range.startAddr;
    if (step > 1 && (start % step) != 0) {
        start = ((start / step) + 1) * step;
    }
    int totalAddresses = (start > range.endAddr) ? 0 : ((range.endAddr - start) / step + 1);
    if (totalAddresses == 0) {
        std::cout << "  No aligned addresses in range. Skipping.\n";
        return;
    }

    int passedCount = 0, failedCount = 0, skippedCount = 0, reservedCount = 0;
    int progressStep = (totalAddresses / 20) + 1;

    std::cout << "  Testing " << totalAddresses << " addresses (step=" << step << ", start=" << start << ")...\n";
    std::cout << "  Access Type: " << accessStr << "\n";
    std::cout << "  Is Reserved: " << (range.isReserved ? "YES (Skip entirely)" : "NO (Test normally)") << "\n";

    auto startTime = std::chrono::steady_clock::now();
    const int DELAY_MS = 15;

    for (int addr = start; addr <= range.endAddr; addr += step) {
        if (!g_hwConnected || !g_hwClient) {
            std::cout << "\n  Connection lost! Stopping test.\n";
            return;
        }

        std::string addrStr = range.name + std::to_string(addr);

        if (range.isReserved) {
            hwRecordResult(range.name, addr, 0, 0, false, false, true, "System Reserved", "SYSTEM_RESERVED");
            reservedCount++;
            continue;
        }

        if (!range.writable) {
            try {
                bool readVal = g_hwClient->readBit(addrStr);
                hwRecordResult(range.name, addr, 0, readVal ? 1 : 0, true, false, false, "", "");
                passedCount++;
                std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_MS / 2));
            } catch (const MPlc::PlcException& e) {
                std::string error = e.what();
                if (error.find("Illegal") != std::string::npos ||
                    error.find("invalid") != std::string::npos ||
                    error.find("address") != std::string::npos) {
                    hwRecordResult(range.name, addr, 0, 0, false, true, false, error, "ILLEGAL_ADDRESS");
                    skippedCount++;
                } else {
                    hwRecordResult(range.name, addr, 0, 0, false, false, false, error, "");
                    failedCount++;
                }
            }
            continue;
        }

        try {
            g_hwClient->writeBit(addrStr, true);
            std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_MS));
            bool readVal = g_hwClient->readBit(addrStr);
            std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_MS / 2));

            bool passed = (readVal == true);
            if (passed) {
                passedCount++;
                hwRecordResult(range.name, addr, 1, readVal ? 1 : 0, true, false, false, "", "");
            } else {
                failedCount++;
                hwRecordResult(range.name, addr, 1, readVal ? 1 : 0, false, false, false,
                               "Value mismatch: wrote 1 read 0", "");
            }
        } catch (const MPlc::PlcException& e) {
            std::string error = e.what();
            if (error.find("Illegal") != std::string::npos ||
                error.find("invalid") != std::string::npos ||
                error.find("address") != std::string::npos) {
                hwRecordResult(range.name, addr, 1, 0, false, true, false, error, "ILLEGAL_ADDRESS");
                skippedCount++;
            } else if (error.find("Emergency") != std::string::npos ||
                       error.find("stop") != std::string::npos ||
                       error.find("RUN") != std::string::npos) {
                hwRecordResult(range.name, addr, 1, 0, false, false, true, error, "SYSTEM_RESERVED");
                reservedCount++;
            } else {
                hwRecordResult(range.name, addr, 1, 0, false, false, false, error, "");
                failedCount++;
            }
        }

        if ((addr - start) % progressStep == 0 && addr > start) {
            int progress = (addr - start) * 100 / totalAddresses;
            std::cout << "\r  Progress: " << progress << "% (" << (addr - start)
                      << "/" << totalAddresses << ") - Passed: " << passedCount
                      << ", Failed: " << failedCount << ", Skipped: " << skippedCount
                      << ", Reserved: " << reservedCount << std::flush;
        }
    }

    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    std::cout << "\r  Progress: 100% (" << totalAddresses << "/" << totalAddresses << ")\n";
    std::cout << "  Results: " << passedCount << " passed, " << failedCount << " failed, "
              << skippedCount << " skipped, " << reservedCount << " reserved\n";
    std::cout << "  Time: " << duration.count() << " ms\n";
}

void hwRunAllFullRangeTests() {
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "  STARTING FULL RANGE TESTS" << std::endl;
    std::cout << "  PLC Model: " << g_hwReporter.plcModel << std::endl;
    std::cout << "  Testing ALL device types with alignment-aware iteration" << std::endl;
    std::cout << "  WX/WY/WM step by 16; DWX/DWY/DWM step by 32" << std::endl;
    std::cout << "  RESERVED ADDRESSES will be identified and skipped (no writes)" << std::endl;
    std::cout << std::string(80, '=') << std::endl;

    if (!g_hwClient || !g_hwConnected) {
        std::cout << "  Not connected to PLC. Cannot run full range tests.\n";
        return;
    }

    int totalAddresses = 0;
    for (const auto& range : DEVICE_RANGES) {
        if (!range.enabled) continue;
        int step = (range.alignment > 0) ? range.alignment : 1;
        int start = range.startAddr;
        if (step > 1 && (start % step) != 0) start = ((start / step) + 1) * step;
        if (start > range.endAddr) continue;
        totalAddresses += (range.endAddr - start) / step + 1;
    }

    std::cout << "\nTotal addresses to test: " << totalAddresses << std::endl;
    std::cout << "PLC Model: " << g_hwReporter.plcModel << std::endl;
    std::cout << "Estimated time: " << (totalAddresses * 30 / 1000) << " seconds" << std::endl;
    std::cout << "\nPress Enter to continue, or Ctrl+C to cancel..." << std::endl;
    std::cin.get();

    for (const auto& range : DEVICE_RANGES) {
        if (!range.enabled) {
            std::cout << "  Skipping " << range.name << " (disabled)\n";
            continue;
        }
        if (!g_hwConnected || !g_hwClient) {
            std::cout << "\n  Connection lost! Stopping tests.\n";
            break;
        }
        try {
            if (range.dataType == 0) hwTestFullRangeDiscrete(range);
            else if (range.dataType == 1) hwTestFullRange16Bit(range);
            else hwTestFullRange32Bit(range);
        } catch (const std::exception& e) {
            std::cout << "  Exception during test: " << e.what() << std::endl;
        }
    }
}

void runFullCoverageHardwareTest() {
    std::cout << "\n";
    std::cout << "==============================================================================\n";
    std::cout << "  RUNNING FULL COVERAGE HARDWARE TEST (PLC Required)\n";
    std::cout << "==============================================================================\n";

    if (!hwConnectToPLC()) {
        std::cout << "\n  Failed to connect to PLC. Exiting.\n";
        return;
    }

    hwRunAllFullRangeTests();
    hwDisconnectPLC();

    g_hwReporter.connectionType = g_hwConfig.connectionType;
    g_hwReporter.ipAddress = g_hwConfig.ipAddress;
    g_hwReporter.port = g_hwConfig.port;
    g_hwReporter.timeoutMs = g_hwConfig.timeoutMs;
    g_hwReporter.verbose = g_hwConfig.verbose;
    g_hwReporter.printSummary();

    std::string reportFile = "test_report_" + g_hwReporter.plcModel + "_" + std::to_string(std::time(nullptr)) + ".txt";
    
    // =========================================================
    // NEW: Create reports folder one level up from the bin folder
    // =========================================================
    std::filesystem::path currentPath = std::filesystem::current_path();
    std::filesystem::path projectRoot = currentPath;

    while (projectRoot.has_parent_path() && projectRoot.filename() != "tests_full_coverage") {
        projectRoot = projectRoot.parent_path();
    }
    
    if (projectRoot.filename() != "tests_full_coverage") {
        projectRoot = currentPath;
    }
    
    std::filesystem::path reportsDir = projectRoot / "reports";
    
    // Create the folder if it doesn't exist
    if (!std::filesystem::exists(reportsDir)) {
        std::filesystem::create_directories(reportsDir);
    }
    
    std::filesystem::path fullReportPath = reportsDir / reportFile;
    
    // Pass the full path to the generator
    g_hwReporter.generateReport(fullReportPath.string());

    std::cout << "\n========================================\n";
    std::cout << "  FULL RANGE TEST COMPLETE\n";
    std::cout << "========================================\n";
}

// ============================================================================
//  MAIN
// ============================================================================

void printMainMenu() {
    std::cout << "\n";
    std::cout << "==============================================================================\n";
    std::cout << "  Fatek Communication SDK - COMPLETE TEST SUITE v3.4\n";
    std::cout << "==============================================================================\n";
    std::cout << "  \n";
    std::cout << "  |=============================================================|\n";
    std::cout << "  |  1. Core SDK Self-Test (No Hardware Required)              |\n";
    std::cout << "  |=============================================================|\n";
    std::cout << "  |  2. Full Coverage Hardware Test (PLC Required)             |\n";
    std::cout << "  |     - Alignment-aware WM/WX/WY/DWM/DWX/DWY iteration        |\n";
    std::cout << "  |     - Detailed failure report (expected/actual/error)      |\n";
    std::cout << "  |=============================================================|\n";
    std::cout << "  |  0. Exit                                                   |\n";
    std::cout << "  |=============================================================|\n";
    std::cout << "\nEnter choice: ";
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        std::string arg = argv[1];
        if (arg == "--core" || arg == "-c") {
            runCoreSDKTests();
            return 0;
        } else if (arg == "--hardware" || arg == "-h") {
            if (argc > 2) {
                std::string connType = argv[2];
                if (connType == "-t" && argc > 3) {
                    g_hwConfig.connectionType = std::stoi(argv[3]);
                }
                if (connType == "-i" && argc > 3) {
                    g_hwConfig.ipAddress = argv[3];
                }
                if (connType == "-p" && argc > 3) {
                    g_hwConfig.port = std::stoi(argv[3]);
                }
                if (connType == "-c" && argc > 3) {
                    g_hwConfig.comPort = argv[3];
                }
                if (connType == "-b" && argc > 3) {
                    g_hwConfig.baudRate = std::stoi(argv[3]);
                }
            }
            runFullCoverageHardwareTest();
            return 0;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "\nUsage: full_coverage_test [OPTIONS]\n";
            std::cout << "  --core, -c           Run Core SDK Self-Test\n";
            std::cout << "  --hardware, -h       Run Full Coverage Hardware Test\n";
            std::cout << "  -t 1|2|3             Connection type (1=Ethernet, 2=Serial, 3=USB)\n";
            std::cout << "  -i IP                PLC IP address (default: 192.168.2.4)\n";
            std::cout << "  -p PORT              PLC port (default: 501)\n";
            std::cout << "  -c COM               COM port (default: COM3)\n";
            std::cout << "  -b BAUD              Baud rate (default: 9600)\n";
            std::cout << "  --help               Show this help\n";
            return 0;
        }
    }

    int choice;
    do {
        printMainMenu();
        std::cin >> choice;
        std::cin.ignore();

        switch (choice) {
            case 1:
                runCoreSDKTests();
                break;
            case 2:
                runFullCoverageHardwareTest();
                break;
            case 0:
                std::cout << "\nExiting...\n";
                break;
            default:
                std::cout << "\nInvalid choice! Please try again.\n";
        }
    } while (choice != 0);

    return 0;
}