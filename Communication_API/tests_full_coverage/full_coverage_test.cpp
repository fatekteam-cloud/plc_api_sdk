/*
================================================================================
  M-PLC Communication SDK - FULL RANGE HARDWARE TEST SUITE
  
  PURPOSE:
    Comprehensive test suite that tests EVERY address in the range for ALL device types.
    
    - Tests EVERY address: D0,D1,D2...D4095
    - Tests EVERY address: R0,R1,R2...R4095
    - Tests EVERY address: X0,X1,X2...X255
    - Tests EVERY address: Y0,Y1,Y2...Y255
    - Tests EVERY address: M0,M1,M2...M4095
    - Tests EVERY address: F0,F1,F2...F4095
    - Tests EVERY address: WX0,WX1,WX2...WX255
    - And ALL 28 device types with FULL range coverage
================================================================================
*/

#include <iostream>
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

// Include headers
#include "MPlcClient.hpp"
#include "address_parser.h"
#include "fatek_protocol.h"
#include "plc_client.h"

// ============================================================================
//  TEST CONFIGURATION & CONSTANTS
// ============================================================================

struct TestConfig {
    // Connection settings
    int connectionType = 1;  // 1=Ethernet, 2=Serial, 3=USB
    std::string ipAddress = "192.168.2.4";
    int port = 501;
    std::string comPort = "COM3";
    int baudRate = 9600;
    int timeoutMs = 3000;
    int retryCount = 3;
    uint8_t stationId = 1;
    
    // Test settings
    bool verbose = true;
    bool stopOnError = false;
    bool fullRangeTest = true;     // NEW: Test EVERY address
    int threadCount = 4;
    int opsPerThread = 50;
    
    // Address ranges - FULL ranges
    struct DeviceRange {
        std::string name;
        uint32_t type;
        uint8_t dataType;  // 0=bit, 1=16-bit, 2=32-bit
        bool writable;
        int startAddr;
        int endAddr;
        int step;          // 1 for full range, 2 for 32-bit (uses 2 registers)
    };
};

// ============================================================================
//  TEST RESULT TRACKING
// ============================================================================

struct TestResult {
    std::string testName;
    std::string deviceType;
    std::string operation;
    int address;
    uint64_t expected;
    uint64_t actual;
    bool passed;
    std::string errorMessage;
    double executionTimeMs;
    
    TestResult() : address(0), expected(0), actual(0), passed(false), executionTimeMs(0) {}
};

class TestReporter {
public:
    std::vector<TestResult> results;
    int totalTests = 0;
    int passedTests = 0;
    int failedTests = 0;
    int totalAddresses = 0;
    int passedAddresses = 0;
    int failedAddresses = 0;
    std::chrono::steady_clock::time_point startTime;
    std::map<std::string, int> deviceStats;
    
    TestReporter() {
        startTime = std::chrono::steady_clock::now();
    }
    
    void addResult(const TestResult& result) {
        results.push_back(result);
        totalTests++;
        if (result.passed) {
            passedTests++;
            passedAddresses++;
        } else {
            failedTests++;
            failedAddresses++;
        }
        deviceStats[result.deviceType]++;
    }
    
    void printSummary() {
        auto endTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        
        std::cout << "\n" << std::string(80, '=') << std::endl;
        std::cout << "FULL RANGE TEST SUMMARY REPORT" << std::endl;
        std::cout << std::string(80, '=') << std::endl;
        std::cout << "  Total Tests:     " << totalTests << std::endl;
        std::cout << "  Passed:          " << passedTests << std::endl;
        std::cout << "  Failed:          " << failedTests << std::endl;
        std::cout << "  Success Rate:    " << std::fixed << std::setprecision(2) 
                  << (totalTests > 0 ? (double)passedTests / totalTests * 100 : 0) << "%" << std::endl;
        std::cout << "  Total Addresses: " << passedAddresses + failedAddresses << std::endl;
        std::cout << "  Duration:        " << duration.count() << " ms" << std::endl;
        std::cout << std::string(80, '=') << std::endl;
        
        // Device breakdown
        std::cout << "\nDEVICE COVERAGE BREAKDOWN:" << std::endl;
        std::cout << std::string(60, '-') << std::endl;
        for (const auto& stat : deviceStats) {
            std::cout << "  " << std::left << std::setw(8) << stat.first 
                      << " : " << stat.second << " tests" << std::endl;
        }
        std::cout << std::string(60, '-') << std::endl;
        
        if (failedTests > 0) {
            std::cout << "\nFAILED TESTS:" << std::endl;
            int count = 0;
            for (const auto& r : results) {
                if (!r.passed && count < 20) {
                    std::cout << r.deviceType << r.address 
                              << " (expected: " << r.expected << ", got: " << r.actual << ")" 
                              << " - " << r.errorMessage << std::endl;
                    count++;
                }
            }
            if (failedTests > 20) {
                std::cout << "  ... and " << (failedTests - 20) << " more failures" << std::endl;
            }
        }
    }
    
    void generateReport(const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) return;
        
        auto endTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        
        file << "==============================================================================\n";
        file << "  M-PLC COMMUNICATION SDK - FULL RANGE TEST REPORT\n";
        file << "  Generated: " << getCurrentTime() << "\n";
        file << "==============================================================================\n\n";
        
        file << "TEST CONFIGURATION:\n";
        file << "  Connection Type: " << (connectionType == 1 ? "Ethernet" : connectionType == 2 ? "Serial" : "USB") << "\n";
        file << "  PLC IP: " << ipAddress << "\n";
        file << "  PLC Port: " << port << "\n";
        file << "  Timeout: " << timeoutMs << " ms\n";
        file << "  Full Range Test: YES\n";
        file << "  Verbose: " << (verbose ? "YES" : "NO") << "\n\n";
        
        file << "STATISTICS:\n";
        file << "  Total Tests: " << totalTests << "\n";
        file << "  Passed: " << passedTests << "\n";
        file << "  Failed: " << failedTests << "\n";
        file << "  Success Rate: " << std::fixed << std::setprecision(2) 
             << (totalTests > 0 ? (double)passedTests / totalTests * 100 : 0) << "%\n";
        file << "  Total Addresses: " << passedAddresses + failedAddresses << "\n";
        file << "  Duration: " << duration.count() << " ms\n\n";
        
        file << "DEVICE BREAKDOWN:\n";
        file << std::string(40, '-') << "\n";
        for (const auto& stat : deviceStats) {
            file << "  " << std::left << std::setw(10) << stat.first 
                 << " : " << stat.second << " addresses\n";
        }
        file << std::string(40, '-') << "\n\n";
        
        // All results
        file << "DETAILED RESULTS:\n";
        file << std::string(100, '-') << "\n";
        file << std::left << std::setw(12) << "Device" 
             << std::setw(10) << "Address"
             << std::setw(10) << "Status"
             << std::setw(15) << "Expected"
             << std::setw(15) << "Actual"
             << std::setw(30) << "Error" << "\n";
        file << std::string(100, '-') << "\n";
        
        for (const auto& r : results) {
            file << std::left << std::setw(12) << r.deviceType
                 << std::setw(10) << r.address
                 << std::setw(10) << (r.passed ? "PASS" : "FAIL")
                 << std::setw(15) << r.expected
                 << std::setw(15) << r.actual
                 << std::setw(30) << r.errorMessage << "\n";
        }
        
        file << std::string(100, '-') << "\n";
        file << "\n==============================================================================\n";
        file.close();
        
        std::cout << "\nFull report generated: " << filename << std::endl;
    }
    
    int connectionType = 1;
    std::string ipAddress = "192.168.2.4";
    int port = 501;
    int timeoutMs = 3000;
    bool verbose = true;

private:
    std::string getCurrentTime() {
        time_t now = time(nullptr);
        char buf[64];
        ctime_s(buf, sizeof(buf), &now);
        return std::string(buf);
    }
};

// ============================================================================
//  GLOBAL VARIABLES
// ============================================================================

TestConfig g_config;
TestReporter g_reporter;
PlcClient* g_client = nullptr;
MPlc::Client* g_cppClient = nullptr;
bool g_connected = false;

// ============================================================================
//  HELPER FUNCTIONS
// ============================================================================

void printHeader(const std::string& title) {
    std::cout << "\n" << std::string(60, '-') << std::endl;
    std::cout << "  " << title << std::endl;
    std::cout << std::string(60, '-') << std::endl;
}

void logInfo(const std::string& msg) {
    if (g_config.verbose) {
        std::cout << "[INFO] " << msg << std::endl;
    }
}

void logPass(const std::string& msg) {
    std::cout << "[PASS] " << msg << std::endl;
}

void logFail(const std::string& msg) {
    std::cout << "[FAIL] " << msg << std::endl;
}

void logDetail(const std::string& msg) {
    if (g_config.verbose) {
        std::cout << "  " << msg << std::endl;
    }
}

void recordResult(const std::string& testName, const std::string& deviceType,
                  const std::string& operation, int address, 
                  uint64_t expected, uint64_t actual, bool passed,
                  const std::string& error = "") {
    TestResult result;
    result.testName = testName;
    result.deviceType = deviceType;
    result.operation = operation;
    result.address = address;
    result.expected = expected;
    result.actual = actual;
    result.passed = passed;
    result.errorMessage = error;
    result.executionTimeMs = 0.0;
    g_reporter.addResult(result);
}

// ============================================================================
//  CONNECTION MANAGEMENT
// ============================================================================

bool connectToPLC() {
    std::cout << "\n========================================" << std::endl;
    std::cout << "  CONNECTING TO PLC" << std::endl;
    std::cout << "========================================" << std::endl;
    
    g_client = plc_client_create();
    if (!g_client) {
        std::cout << "Failed to create client" << std::endl;
        return false;
    }
    
    g_cppClient = new MPlc::Client();
    bool success = false;
    
    if (g_config.connectionType == 1) {
        std::cout << "  Ethernet: " << g_config.ipAddress << ":" << g_config.port << std::endl;
        ConnectionParams params;
        params.ipAddress = const_cast<char*>(g_config.ipAddress.c_str());
        params.port = g_config.port;
        params.timeoutMs = g_config.timeoutMs;
        params.retryCount = g_config.retryCount;
        params.stationId = g_config.stationId;
        if (plc_client_connect(g_client, &params) == 0) success = true;
    } else {
        std::cout << "  " << (g_config.connectionType == 2 ? "Serial" : "USB") 
                  << ": " << g_config.comPort << " @ " << g_config.baudRate << std::endl;
        ExtendedConnectionParams params;
        params.type = (g_config.connectionType == 2) ? CONNECTION_SERIAL : CONNECTION_USB;
        params.timeoutMs = g_config.timeoutMs;
        params.retryCount = g_config.retryCount;
        params.stationId = g_config.stationId;
        strcpy(params.connection.serial.portName, g_config.comPort.c_str());
        params.connection.serial.baudRate = g_config.baudRate;
        params.connection.serial.dataBits = 8;
        params.connection.serial.stopBits = 1;
        params.connection.serial.parity = 'N';
        if (plc_client_connect_ex(g_client, &params) == 0) success = true;
    }
    
    if (success) {
        g_connected = true;
        std::cout << "✅ Connected to PLC!" << std::endl;
        try {
            if (g_config.connectionType == 1) {
                MPlc::ConnectionParams cppParams;
                cppParams.ipAddress = g_config.ipAddress;
                cppParams.port = g_config.port;
                cppParams.timeoutMs = g_config.timeoutMs;
                cppParams.retryCount = g_config.retryCount;
                cppParams.stationId = g_config.stationId;
                g_cppClient->connect(cppParams);
            } else {
                MPlc::ExtendedConnectionParams cppParams;
                cppParams.type = (g_config.connectionType == 2) ? MPlc::ConnectionType::SERIAL : MPlc::ConnectionType::USB;
                cppParams.timeoutMs = g_config.timeoutMs;
                cppParams.retryCount = g_config.retryCount;
                cppParams.stationId = g_config.stationId;
                cppParams.serial.portName = g_config.comPort;
                cppParams.serial.baudRate = g_config.baudRate;
                cppParams.serial.dataBits = 8;
                cppParams.serial.stopBits = 1;
                cppParams.serial.parity = 'N';
                g_cppClient->connectEx(cppParams);
            }
        } catch (const std::exception& e) {
            // C++ client optional
        }
        return true;
    } else {
        std::cout << "Connection failed" << std::endl;
        return false;
    }
}

void disconnectPLC() {
    if (g_connected) {
        if (g_client) { plc_client_disconnect(g_client); plc_client_destroy(g_client); g_client = nullptr; }
        if (g_cppClient) { try { g_cppClient->disconnect(); } catch (...) {} delete g_cppClient; g_cppClient = nullptr; }
        g_connected = false;
        std::cout << "Disconnected from PLC" << std::endl;
    }
}

// ============================================================================
//  FULL RANGE TESTS - 16-BIT REGISTERS
// ============================================================================

void testFullRange16Bit(const std::string& name, uint32_t deviceType, 
                        int startAddr, int endAddr, bool writable) {
    printHeader("FULL RANGE: " + name + " (" + std::to_string(startAddr) + " to " + std::to_string(endAddr) + ")");
    
    int totalAddresses = endAddr - startAddr + 1;
    int passedCount = 0;
    int failedCount = 0;
    int progressStep = std::max(1, totalAddresses / 20);  // Show progress every 5%
    
    std::cout << "  Testing " << totalAddresses << " addresses..." << std::endl;
    std::cout << "  Writable: " << (writable ? "YES" : "NO (read-only)") << std::endl;
    
    auto startTime = std::chrono::steady_clock::now();
    
    for (int addr = startAddr; addr <= endAddr; addr++) {
        if (writable) {
            // Test with multiple values
            std::vector<uint16_t> testValues = {
                (uint16_t)(addr % 65535),
                (uint16_t)((addr * 7) % 65535),
                (uint16_t)(0xFFFF - (addr % 65535))
            };
            
            for (uint16_t val : testValues) {
                // Write
                int ret = plc_client_write_register_ex(g_client, deviceType, addr, val);
                if (ret != 0) {
                    recordResult("FullRange16", name, "write", addr, val, 0, false,
                                 "Write failed: " + std::string(plc_client_get_last_error_string(g_client)));
                    failedCount++;
                    continue;
                }
                
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                
                // Read back
                uint16_t readVal;
                ret = plc_client_read_register_ex(g_client, deviceType, addr, &readVal);
                if (ret != 0) {
                    recordResult("FullRange16", name, "read", addr, val, 0, false,
                                 "Read failed: " + std::string(plc_client_get_last_error_string(g_client)));
                    failedCount++;
                    continue;
                }
                
                bool passed = (readVal == val);
                recordResult("FullRange16", name, "write_read", addr, val, readVal, passed);
                if (passed) passedCount++;
                else failedCount++;
            }
        } else {
            // Read-only
            uint16_t readVal;
            int ret = plc_client_read_register_ex(g_client, deviceType, addr, &readVal);
            bool passed = (ret == 0);
            recordResult("FullRange16_ReadOnly", name, "read", addr, 0, readVal, passed);
            if (passed) passedCount++;
            else failedCount++;
        }
        
        // Progress update
        if ((addr - startAddr) % progressStep == 0 && addr > startAddr) {
            int progress = (addr - startAddr) * 100 / totalAddresses;
            std::cout << "\r  Progress: " << progress << "% (" << (addr - startAddr) 
                      << "/" << totalAddresses << " addresses)" << std::flush;
        }
    }
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "\r  Progress: 100% (" << totalAddresses << "/" << totalAddresses << " addresses)" << std::endl;
    std::cout << "  Results: " << passedCount << " passed, " << failedCount << " failed" << std::endl;
    std::cout << "  Time: " << duration.count() << " ms" << std::endl;
}

// ============================================================================
//  FULL RANGE TESTS - 32-BIT REGISTERS
// ============================================================================

void testFullRange32Bit(const std::string& name, uint32_t deviceType, 
                        int startAddr, int endAddr, bool writable) {
    printHeader("FULL RANGE: " + name + " (" + std::to_string(startAddr) + " to " + std::to_string(endAddr) + ")");
    
    int totalAddresses = endAddr - startAddr + 1;
    int passedCount = 0;
    int failedCount = 0;
    int progressStep = std::max(1, totalAddresses / 20);
    
    std::cout << "  Testing " << totalAddresses << " addresses..." << std::endl;
    std::cout << "  Writable: " << (writable ? "YES" : "NO (read-only)") << std::endl;
    
    auto startTime = std::chrono::steady_clock::now();
    
    for (int addr = startAddr; addr <= endAddr; addr++) {
        // For 32-bit devices, addresses are spaced by 2
        int actualAddr = addr;
        
        if (writable) {
            std::vector<uint32_t> testValues = {
                (uint32_t)(addr % 0xFFFFFFFF),
                (uint32_t)((addr * 0x12345678) % 0xFFFFFFFF),
                (uint32_t)(0xFFFFFFFF - (addr % 0xFFFFFFFF))
            };
            
            for (uint32_t val : testValues) {
                int ret = plc_client_write_register_32(g_client, deviceType, actualAddr, val);
                if (ret != 0) {
                    recordResult("FullRange32", name, "write", actualAddr, val, 0, false,
                                 "Write failed: " + std::string(plc_client_get_last_error_string(g_client)));
                    failedCount++;
                    continue;
                }
                
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                
                uint32_t readVal;
                ret = plc_client_read_register_32(g_client, deviceType, actualAddr, &readVal);
                if (ret != 0) {
                    recordResult("FullRange32", name, "read", actualAddr, val, 0, false,
                                 "Read failed: " + std::string(plc_client_get_last_error_string(g_client)));
                    failedCount++;
                    continue;
                }
                
                bool passed = (readVal == val);
                recordResult("FullRange32", name, "write_read", actualAddr, val, readVal, passed);
                if (passed) passedCount++;
                else failedCount++;
            }
        } else {
            uint32_t readVal;
            int ret = plc_client_read_register_32(g_client, deviceType, actualAddr, &readVal);
            bool passed = (ret == 0);
            recordResult("FullRange32_ReadOnly", name, "read", actualAddr, 0, readVal, passed);
            if (passed) passedCount++;
            else failedCount++;
        }
        
        if ((addr - startAddr) % progressStep == 0 && addr > startAddr) {
            int progress = (addr - startAddr) * 100 / totalAddresses;
            std::cout << "\r  Progress: " << progress << "% (" << (addr - startAddr) 
                      << "/" << totalAddresses << " addresses)" << std::flush;
        }
    }
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "\r  Progress: 100% (" << totalAddresses << "/" << totalAddresses << " addresses)" << std::endl;
    std::cout << "  Results: " << passedCount << " passed, " << failedCount << " failed" << std::endl;
    std::cout << "  Time: " << duration.count() << " ms" << std::endl;
}

// ============================================================================
//  FULL RANGE TESTS - DISCRETE DEVICES
// ============================================================================

void testFullRangeDiscrete(const std::string& name, uint8_t deviceType, 
                           int startAddr, int endAddr, bool writable) {
    printHeader("FULL RANGE: " + name + " (" + std::to_string(startAddr) + " to " + std::to_string(endAddr) + ")");
    
    int totalAddresses = endAddr - startAddr + 1;
    int passedCount = 0;
    int failedCount = 0;
    int progressStep = std::max(1, totalAddresses / 20);
    
    std::cout << "  Testing " << totalAddresses << " addresses..." << std::endl;
    std::cout << "  Writable: " << (writable ? "YES" : "NO (read-only)") << std::endl;
    
    auto startTime = std::chrono::steady_clock::now();
    
    for (int addr = startAddr; addr <= endAddr; addr++) {
        if (writable) {
            // Test both ON and OFF
            for (uint8_t val : {0, 1}) {
                int ret = plc_client_write_discrete_single(g_client, deviceType, addr, val);
                if (ret != 0) {
                    recordResult("FullRangeDiscrete", name, "write", addr, val, 0, false,
                                 "Write failed: " + std::string(plc_client_get_last_error_string(g_client)));
                    failedCount++;
                    continue;
                }
                
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                
                uint8_t readVal;
                ret = plc_client_read_discrete_single(g_client, deviceType, addr, &readVal);
                if (ret != 0) {
                    recordResult("FullRangeDiscrete", name, "read", addr, val, 0, false,
                                 "Read failed: " + std::string(plc_client_get_last_error_string(g_client)));
                    failedCount++;
                    continue;
                }
                
                bool passed = (readVal == val);
                recordResult("FullRangeDiscrete", name, "write_read", addr, val, readVal, passed);
                if (passed) passedCount++;
                else failedCount++;
            }
        } else {
            uint8_t readVal;
            int ret = plc_client_read_discrete_single(g_client, deviceType, addr, &readVal);
            bool passed = (ret == 0);
            recordResult("FullRangeDiscrete_ReadOnly", name, "read", addr, 0, readVal, passed);
            if (passed) passedCount++;
            else failedCount++;
        }
        
        if ((addr - startAddr) % progressStep == 0 && addr > startAddr) {
            int progress = (addr - startAddr) * 100 / totalAddresses;
            std::cout << "\r  Progress: " << progress << "% (" << (addr - startAddr) 
                      << "/" << totalAddresses << " addresses)" << std::flush;
        }
    }
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "\r  Progress: 100% (" << totalAddresses << "/" << totalAddresses << " addresses)" << std::endl;
    std::cout << "  Results: " << passedCount << " passed, " << failedCount << " failed" << std::endl;
    std::cout << "  Time: " << duration.count() << " ms" << std::endl;
}

// ============================================================================
//  RUN ALL FULL RANGE TESTS
// ============================================================================

void runAllFullRangeTests() {
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "  STARTING FULL RANGE TESTS" << std::endl;
    std::cout << "  Testing EVERY address for ALL 28 device types" << std::endl;
    std::cout << std::string(80, '=') << std::endl;
    
    if (!g_client || !g_connected) {
        std::cout << "Not connected to PLC. Cannot run full range tests." << std::endl;
        return;
    }
    
    // ========== 16-BIT REGISTERS ==========
    // D: 0-4095 (4096 addresses)
    testFullRange16Bit("D", 0x44, 0, 4095, true);
    
    // R: 0-4095 (4096 addresses)
    testFullRange16Bit("R", 0x52, 0, 4095, true);
    
    // F: 0-4095 (4096 addresses)
    testFullRange16Bit("F", 0x46, 0, 4095, true);
    
    // WX: 0-255 (256 addresses) - Read-only
    testFullRange16Bit("WX", 0x5758, 0, 255, false);
    
    // WY: 0-255 (256 addresses)
    testFullRange16Bit("WY", 0x5759, 0, 255, true);
    
    // WM: 0-4095 (4096 addresses)
    testFullRange16Bit("WM", 0x574D, 0, 4095, true);
    
    // WS: 0-1023 (1024 addresses)
    testFullRange16Bit("WS", 0x5753, 0, 1023, true);
    
    // WT: 0-255 (256 addresses)
    testFullRange16Bit("WT", 0x5754, 0, 255, true);
    
    // WC: 0-255 (256 addresses)
    testFullRange16Bit("WC", 0x5743, 0, 255, true);
    
    // RT: 0-255 (256 addresses)
    testFullRange16Bit("RT", 0x5254, 0, 255, true);
    
    // RC: 0-255 (256 addresses)
    testFullRange16Bit("RC", 0x5243, 0, 255, true);
    
    // ========== 32-BIT REGISTERS ==========
    // DD: 0-4095 (4096 addresses, uses 2 registers each)
    testFullRange32Bit("DD", 0x4444, 0, 4095, true);
    
    // DR: 0-4095 (4096 addresses)
    testFullRange32Bit("DR", 0x4452, 0, 4095, true);
    
    // DF: 0-4095 (4096 addresses)
    testFullRange32Bit("DF", 0x4446, 0, 4095, true);
    
    // DWX: 0-255 (256 addresses) - Read-only
    testFullRange32Bit("DWX", 0x445758, 0, 255, false);
    
    // DWY: 0-255 (256 addresses)
    testFullRange32Bit("DWY", 0x445759, 0, 255, true);
    
    // DWM: 0-4095 (4096 addresses)
    testFullRange32Bit("DWM", 0x44574D, 0, 4095, true);
    
    // DWS: 0-1023 (1024 addresses)
    testFullRange32Bit("DWS", 0x445753, 0, 1023, true);
    
    // DWT: 0-255 (256 addresses)
    testFullRange32Bit("DWT", 0x445754, 0, 255, true);
    
    // DWC: 0-255 (256 addresses)
    testFullRange32Bit("DWC", 0x445743, 0, 255, true);
    
    // DRT: 0-255 (256 addresses)
    testFullRange32Bit("DRT", 0x445254, 0, 255, true);
    
    // DRC: 0-255 (256 addresses)
    testFullRange32Bit("DRC", 0x445243, 0, 255, true);
    
    // ========== DISCRETE DEVICES ==========
    // X: 0-255 (256 addresses) - Read-only
    testFullRangeDiscrete("X", 0x58, 0, 255, false);
    
    // Y: 0-255 (256 addresses)
    testFullRangeDiscrete("Y", 0x59, 0, 255, true);
    
    // M: 0-4095 (4096 addresses)
    testFullRangeDiscrete("M", 0x4D, 0, 4095, true);
    
    // S: 0-1023 (1024 addresses) - Read-only
    testFullRangeDiscrete("S", 0x53, 0, 1023, false);
    
    // T: 0-255 (256 addresses) - Read-only
    testFullRangeDiscrete("T", 0x54, 0, 255, false);
    
    // C: 0-255 (256 addresses) - Read-only
    testFullRangeDiscrete("C", 0x43, 0, 255, false);
}

// ============================================================================
//  MAIN
// ============================================================================

int main(int argc, char* argv[]) {
    std::cout << "==============================================================================\n";
    std::cout << "  M-PLC COMMUNICATION SDK - FULL RANGE TEST SUITE v1.0.10\n";
    std::cout << "  Testing EVERY Address for ALL 28 Device Types\n";
    std::cout << "==============================================================================\n";
    
    // Parse command line
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-t" && i + 1 < argc) {
            g_config.connectionType = std::stoi(argv[++i]);
        } else if (arg == "-i" && i + 1 < argc) {
            g_config.ipAddress = argv[++i];
        } else if (arg == "-p" && i + 1 < argc) {
            g_config.port = std::stoi(argv[++i]);
        } else if (arg == "-c" && i + 1 < argc) {
            g_config.comPort = argv[++i];
        } else if (arg == "-b" && i + 1 < argc) {
            g_config.baudRate = std::stoi(argv[++i]);
        } else if (arg == "-v") {
            g_config.verbose = true;
        } else if (arg == "-q") {
            g_config.verbose = false;
        } else if (arg == "-s" || arg == "--sample") {
            g_config.fullRangeTest = false;  // Use sample mode instead
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "\nUsage: full_range_test.exe [options]\n";
            std::cout << "Options:\n";
            std::cout << "  -t 1|2|3    Connection type (1=Ethernet, 2=Serial, 3=USB)\n";
            std::cout << "  -i IP       PLC IP address (default: 192.168.2.4)\n";
            std::cout << "  -p PORT     PLC port (default: 501)\n";
            std::cout << "  -c COM      COM port (default: COM3)\n";
            std::cout << "  -b BAUD     Baud rate (default: 9600)\n";
            std::cout << "  -v          Verbose output\n";
            std::cout << "  -q          Quiet output\n";
            std::cout << "  -s, --sample Use sample mode (test only sample addresses)\n";
            std::cout << "  -h, --help  Show this help\n";
            return 0;
        }
    }
    
    // Display config
    std::cout << "\nConfiguration:" << std::endl;
    std::cout << "  Connection: " << (g_config.connectionType == 1 ? "Ethernet" : 
                                      g_config.connectionType == 2 ? "Serial" : "USB") << std::endl;
    if (g_config.connectionType == 1) {
        std::cout << "  IP: " << g_config.ipAddress << ":" << g_config.port << std::endl;
    } else {
        std::cout << "  Port: " << g_config.comPort << " @ " << g_config.baudRate << std::endl;
    }
    std::cout << "  Timeout: " << g_config.timeoutMs << " ms" << std::endl;
    std::cout << "  Test Mode: " << (g_config.fullRangeTest ? "FULL RANGE" : "SAMPLE") << std::endl;
    std::cout << "  Verbose: " << (g_config.verbose ? "YES" : "NO") << std::endl;
    
    std::cout << "\n WARNING: Full range test will write to ALL addresses!" << std::endl;
    std::cout << "   Total addresses to test: ~30,000+" << std::endl;
    std::cout << "   Estimated time: 5-15 minutes depending on PLC speed" << std::endl;
    std::cout << "   Press Enter to continue, or Ctrl+C to cancel..." << std::endl;
    std::cin.get();
    
    // Connect to PLC
    if (!connectToPLC()) {
        std::cout << "\n Failed to connect to PLC. Exiting." << std::endl;
        return 1;
    }
    
    // Run full range tests
    runAllFullRangeTests();
    
    // Disconnect
    disconnectPLC();
    
    // Print summary
    g_reporter.connectionType = g_config.connectionType;
    g_reporter.ipAddress = g_config.ipAddress;
    g_reporter.port = g_config.port;
    g_reporter.timeoutMs = g_config.timeoutMs;
    g_reporter.verbose = g_config.verbose;
    g_reporter.printSummary();
    g_reporter.generateReport("test_report_full_range.txt");
    
    std::cout << "\n========================================" << std::endl;
    std::cout << "  FULL RANGE TEST COMPLETE" << std::endl;
    std::cout << "========================================" << std::endl;
    
    return (g_reporter.failedTests > 0) ? 1 : 0;
}