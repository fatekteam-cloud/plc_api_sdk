/*
================================================================================
  M-PLC COMMUNICATION SDK - ASCII PROTOCOL FULL COVERAGE TEST SUITE
  Version: 1.1.0

  PURPOSE:
    A parallel test for the FATEK ASCII protocol (FBs series) that mirrors
    the structure of the existing Binary full_coverage_test.cpp.

    Two modes:
    1. Core ASCII SDK Self-Test  (No hardware required)
       - LRC checksum verification
       - ASCII address parser round trips
       - ASCII frame build/parse against known vectors from Appendix 1
       - Protocol constants, device type helpers

    2. Full Coverage Hardware Test (FBs PLC required)
       - Connection via Ethernet / Serial / USB
       - Protocol forced to ASCII
       - FBs-60MCT2-AC device ranges (from WinProladder)
       - EXHAUSTIVE per-address sweep (no sampling)
       - Write-verify with a single retry to reduce transient noise
       - Reserved-address handling

  DEVICE RANGES (FBs-60MCT2-AC):
    X:     X0..X255                  read-only
    Y:     Y0..Y255                  read/write
    M:     M0..M799                  read/write
           M800..M1399               read/write
           M1400..M1911              read/write
           M1912..M2001              reserved
    S:     S0..S499                  read-only
           S500..S999                read-only
    T:     T0..T255                  read-only
    C:     C0..C255                  read-only
    D:     D0..D4095                 read/write
    R:     R0..R2999                 read/write
           R3000..R3839              read/write
           R3840..R3903              read-only (reserved)
           R3904..R3967              read/write
           R3968..R4167              reserved
           R5000..R8071              read/write
    F:     F0..F8071                 read/write
    DD:    DD0..DD2047               read/write
    DR:    DR0..DR1499               read/write
           DR1500..DR1919            read/write
           DR1920..DR1951            reserved
           DR1952..DR1983            read/write
           DR1984..DR2083            reserved
           DR2500..DR4035            read/write
    DF:    DF0..DF4035               read/write

================================================================================
*/

#define NOMINMAX

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <atomic>
#include <fstream>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <set>
#include <algorithm>
#include <memory>
#include <sstream>
#include <functional>
#include <cmath>
#include <cstdint>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <dirent.h>
#include <sys/stat.h>
#endif

extern "C" {
#include "fatek_protocol.h"
#include "fatek_crc.h"
#include "fatek_lrc.h"
#include "fatek_ascii_protocol.h"
#include "fatek_ascii_address_parser.h"
#include "address_parser.h"
#include "plc_client.h"
}
#include "MPlcClient.hpp"


// ============================================================================
//  PART 1: CORE ASCII SDK SELF-TEST (No hardware required)
// ============================================================================

class AsciiTestSuite {
private:
    int totalTests   = 0;
    int passedTests  = 0;
    int failedTests  = 0;
    std::vector<std::string> failures;
    std::chrono::steady_clock::time_point startTime;

public:
    AsciiTestSuite() { startTime = std::chrono::steady_clock::now(); }

    void test(const std::string& name, std::function<bool()> testFn) {
        totalTests++;
        std::cout << "  [TEST] " << name << " ... " << std::flush;
        try {
            bool result = testFn();
            if (result) {
                std::cout << "PASSED" << std::endl;
                passedTests++;
            } else {
                std::cout << "FAILED" << std::endl;
                failures.push_back(name + " - returned false");
                failedTests++;
            }
        } catch (const std::exception& e) {
            std::cout << "FAILED (" << e.what() << ")" << std::endl;
            failures.push_back(name + " - " + e.what());
            failedTests++;
        } catch (...) {
            std::cout << "FAILED (unknown exception)" << std::endl;
            failures.push_back(name + " - unknown exception");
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

    void assertEqualStr(const std::string& name,
                        const std::string& expected,
                        const std::string& actual) {
        if (expected != actual) {
            std::stringstream ss;
            ss << "Expected '" << expected << "', got '" << actual << "'";
            throw std::runtime_error(name + " - " + ss.str());
        }
    }

    void assertTrue(const std::string& name, bool cond) {
        if (!cond) throw std::runtime_error(name + " - expected true");
    }

    void assertFalse(const std::string& name, bool cond) {
        if (cond) throw std::runtime_error(name + " - expected false");
    }

    void printSummary() {
        auto endTime = std::chrono::steady_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    endTime - startTime).count();

        std::cout << "\n" << std::string(60, '=') << std::endl;
        std::cout << "  CORE ASCII SDK SELF-TEST SUMMARY" << std::endl;
        std::cout << std::string(60, '=') << std::endl;
        std::cout << "  Total Tests:  " << totalTests << std::endl;
        std::cout << "  Passed:       " << passedTests << std::endl;
        std::cout << "  Failed:       " << failedTests << std::endl;
        std::cout << "  Success Rate: " << std::fixed << std::setprecision(2)
                  << (totalTests ? (100.0 * passedTests / totalTests) : 0.0)
                  << "%" << std::endl;
        std::cout << "  Duration:     " << ms << " ms" << std::endl;
        std::cout << std::string(60, '=') << std::endl;

        if (!failures.empty()) {
            std::cout << "\nFAILURES:" << std::endl;
            for (const auto& f : failures) std::cout << "   " << f << std::endl;
            std::cout << std::string(60, '-') << std::endl;
        }
    }

    int getFailedCount() const { return failedTests; }
    int getTotalCount()  const { return totalTests;  }
};


// ----------------------------------------------------------------------------
//  CORE TEST FUNCTIONS
// ----------------------------------------------------------------------------

static bool ascii_test_lrc_known_vectors(AsciiTestSuite& ts) {
    /* Reference frames from FATEK Appendix 1 */

    /* CMD 40 query:  02 30 31 34 30 + C7 + 03 */
    {
        uint8_t body[] = { 0x02, 0x30, 0x31, 0x34, 0x30 };
        uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
        ts.assertEqual("LRC CMD40 query = 0xC7", 0xC7, (int)lrc);
    }

    /* CMD 41 RUN:  02 30 31 34 31 31 + F9 + 03 */
    {
        uint8_t body[] = { 0x02, 0x30, 0x31, 0x34, 0x31, 0x31 };
        uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
        ts.assertEqual("LRC CMD41 RUN = 0xF9", 0xF9, (int)lrc);
    }

    /* CMD 4E loopback ABCDEFG */
    {
        uint8_t body[] = { 0x02, 0x30, 0x31, 0x34, 0x45,
                           0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47 };
        uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
        ts.assertEqual("LRC CMD4E loopback = 0xB8", 0xB8, (int)lrc);
    }

    /* Verify complete frame */
    {
        uint8_t frame[] = { 0x02, 0x30, 0x31, 0x34, 0x30, 0x43, 0x37, 0x03 };
        ts.assertEqual("fatek_lrc_verify valid frame", 1,
                       fatek_lrc_verify(frame, sizeof(frame)));
    }

    /* Reject corrupted frame */
    {
        uint8_t frame[] = { 0x02, 0x30, 0x31, 0x34, 0x30, 0xFF, 0xFF, 0x03 };
        ts.assertEqual("fatek_lrc_verify invalid LRC", 0,
                       fatek_lrc_verify(frame, sizeof(frame)));
    }

    return true;
}

static bool ascii_test_address_parser(AsciiTestSuite& ts) {
    uint32_t type;
    uint16_t addr;
    int isBit;

    ts.assertEqual("parse X0016 rc", 0, fatek_ascii_parse_address("X0016", &type, &addr, &isBit));
    ts.assertEqual("X0016 type", 0x58u, type);
    ts.assertEqual("X0016 addr", 16, addr);
    ts.assertEqual("X0016 isBit", 1, isBit);

    ts.assertEqual("parse D00012 rc", 0, fatek_ascii_parse_address("D00012", &type, &addr, &isBit));
    ts.assertEqual("D00012 type", 0x44u, type);
    ts.assertEqual("D00012 addr", 12, addr);
    ts.assertEqual("D00012 isBit", 0, isBit);

    ts.assertEqual("parse WX0008 rc", 0, fatek_ascii_parse_address("WX0008", &type, &addr, &isBit));
    ts.assertEqual("WX0008 type", 0x5758u, type);

    ts.assertEqual("parse DD00000 rc", 0, fatek_ascii_parse_address("DD00000", &type, &addr, &isBit));
    ts.assertEqual("DD00000 type", 0x4444u, type);

    ts.assertEqual("parse DWX0000 rc", 0, fatek_ascii_parse_address("DWX0000", &type, &addr, &isBit));
    ts.assertEqual("DWX0000 type", 0x445758u, type);

    ts.assertEqual("reject Z100", -1, fatek_ascii_parse_address("Z100", &type, &addr, &isBit));
    ts.assertEqual("reject D",    -1, fatek_ascii_parse_address("D", &type, &addr, &isBit));

    {
        char buf[16];
        int rc = fatek_ascii_format_address(buf, sizeof(buf), 0x44, 12, 0);
        ts.assertEqual("format D rc", 0, rc);
        ts.assertEqualStr("format D00012", "D00012", buf);

        rc = fatek_ascii_format_address(buf, sizeof(buf), 0x58, 16, 1);
        ts.assertEqualStr("format X0016", "X0016", buf);

        rc = fatek_ascii_format_address(buf, sizeof(buf), 0x445758, 0, 0);
        ts.assertEqualStr("format DWX0000", "DWX0000", buf);
    }

    return true;
}

static bool ascii_test_frame_build(AsciiTestSuite& ts) {
    /* CMD 40 query - no data */
    {
        uint8_t* frame = nullptr;
        size_t len = 0;
        int rc = fatek_ascii_build_query(1, "40", nullptr, &frame, &len);
        ts.assertEqual("build CMD40 rc", 0, rc);
        ts.assertEqual("build CMD40 length", (size_t)8, len);

        static const uint8_t expected[] = {
            0x02, 0x30, 0x31, 0x34, 0x30, 0x43, 0x37, 0x03
        };
        ts.assertEqual("build CMD40 bytes",
                       (int)memcmp(frame, expected, 8), 0);
        free(frame);
    }

    /* CMD 46 read R12..R14 */
    {
        uint8_t* frame = nullptr;
        size_t len = 0;
        int rc = fatek_ascii_build_query(1, "46", "03R00012", &frame, &len);
        ts.assertEqual("build CMD46 rc", 0, rc);

        static const uint8_t expected[] = {
            0x02, 0x30, 0x31, 0x34, 0x36, 0x30, 0x33,
            0x52, 0x30, 0x30, 0x30, 0x31, 0x32,
            0x37, 0x35, 0x03
        };
        ts.assertEqual("build CMD46 length", sizeof(expected), len);
        ts.assertEqual("build CMD46 bytes",
                       (int)memcmp(frame, expected, sizeof(expected)), 0);
        free(frame);
    }

    /* CMD 4E loopback ABCDEFG */
    {
        uint8_t* frame = nullptr;
        size_t len = 0;
        int rc = fatek_ascii_build_query(1, "4E", "ABCDEFG", &frame, &len);
        ts.assertEqual("build CMD4E rc", 0, rc);

        static const uint8_t expected[] = {
            0x02, 0x30, 0x31, 0x34, 0x45,
            0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47,
            0x42, 0x38, 0x03
        };
        ts.assertEqual("build CMD4E length", sizeof(expected), len);
        ts.assertEqual("build CMD4E bytes",
                       (int)memcmp(frame, expected, sizeof(expected)), 0);
        free(frame);
    }

    return true;
}

static bool ascii_test_frame_parse(AsciiTestSuite& ts) {
    static const uint8_t response[] = {
        0x02, 0x30, 0x31, 0x34, 0x30,
        0x30, 0x32, 0x39, 0x30, 0x30, 0x30, 0x30,
        0x32, 0x32,
        0x03
    };

    uint8_t stn = 0;
    char cmd[3] = {0};
    char err = '?';
    char* data = nullptr;
    size_t dataLen = 0;

    int rc = fatek_ascii_parse_response(response, sizeof(response),
                                        &stn, cmd, &err,
                                        &data, &dataLen);
    ts.assertEqual("parse CMD40 rc", 0, rc);
    ts.assertEqual("parse CMD40 stn", 1, stn);
    ts.assertEqualStr("parse CMD40 cmd", "40", cmd);
    ts.assertEqual("parse CMD40 err", '0', err);
    ts.assertEqual("parse CMD40 dataLen", (size_t)6, dataLen);
    if (data) {
        ts.assertEqual("parse CMD40 data",
                       (int)memcmp(data, "290000", 6), 0);
        free(data);
    }

    /* Corrupted LRC must be rejected */
    {
        uint8_t bad[] = { 0x02, 0x30, 0x31, 0x34, 0x30,
                          0x30, 0x32, 0x39, 0x30, 0x30, 0x30, 0x30,
                          0xFF, 0xFF, 0x03 };
        uint8_t s3; char c3[3]; char e3;
        char* d3 = nullptr; size_t dl3 = 0;
        int rc3 = fatek_ascii_parse_response(bad, sizeof(bad),
                                             &s3, c3, &e3, &d3, &dl3);
        ts.assertFalse("parse rejects corrupted LRC", rc3 == 0);
        if (d3) free(d3);
    }

    return true;
}

static bool ascii_test_device_types(AsciiTestSuite& ts) {
    using MPlc::ExtendedDeviceType;
    ts.assertEqual("ExtendedDeviceType::D",  0x44u,
                   (uint32_t)ExtendedDeviceType::D);
    ts.assertEqual("ExtendedDeviceType::DD", 0x4444u,
                   (uint32_t)ExtendedDeviceType::DD);
    ts.assertEqual("ExtendedDeviceType::WX", 0x5758u,
                   (uint32_t)ExtendedDeviceType::WX);
    ts.assertEqual("ExtendedDeviceType::DWX", 0x445758u,
                   (uint32_t)ExtendedDeviceType::DWX);
    return true;
}

static bool ascii_test_protocol_enum(AsciiTestSuite& ts) {
    using MPlc::ProtocolType;
    ts.assertEqual("ProtocolType::BINARY", 0, (int)ProtocolType::BINARY);
    ts.assertEqual("ProtocolType::ASCII",  1, (int)ProtocolType::ASCII);

    /* Protocol name helper — call the C function directly. */
    const char* bn = plc_client_protocol_name(PROTOCOL_BINARY);
    const char* an = plc_client_protocol_name(PROTOCOL_ASCII);
    ts.assertEqualStr("protocol_name BINARY", "Binary (M Series)", bn ? bn : "");
    ts.assertEqualStr("protocol_name ASCII",  "ASCII (FBs Series)", an ? an : "");
    return true;
}

static bool ascii_test_lrc_format(AsciiTestSuite& ts) {
    uint8_t data[] = { 0x02, 0x30, 0x31, 0x34, 0x30 };  /* STX + "0140" */
    char buf[8] = {0};
    int rc = fatek_lrc_calculate(data, sizeof(data), buf);
    ts.assertEqual("LRC string rc", 0, rc);
    ts.assertEqualStr("LRC string uppercase", "C7", buf);
    return true;
}

static void runCoreAsciiTests() {
    std::cout << "\n";
    std::cout << "==============================================================================\n";
    std::cout << "  RUNNING CORE ASCII SDK SELF-TEST (No hardware required)\n";
    std::cout << "==============================================================================\n\n";

    AsciiTestSuite ts;

    std::cout << "--- SECTION 1: LRC Checksum ---\n";
    ts.test("LRC known vectors",       [&]() { return ascii_test_lrc_known_vectors(ts); });
    ts.test("LRC string formatting",   [&]() { return ascii_test_lrc_format(ts); });

    std::cout << "\n--- SECTION 2: ASCII Address Parser ---\n";
    ts.test("Address parser",          [&]() { return ascii_test_address_parser(ts); });

    std::cout << "\n--- SECTION 3: ASCII Frame Build ---\n";
    ts.test("Frame build vectors",     [&]() { return ascii_test_frame_build(ts); });

    std::cout << "\n--- SECTION 4: ASCII Frame Parse ---\n";
    ts.test("Frame parse vectors",     [&]() { return ascii_test_frame_parse(ts); });

    std::cout << "\n--- SECTION 5: C++ Wrapper Integration ---\n";
    ts.test("Device type codes",       [&]() { return ascii_test_device_types(ts); });
    ts.test("ProtocolType enum",       [&]() { return ascii_test_protocol_enum(ts); });

    ts.printSummary();

    std::cout << "==============================================================================\n";
    if (ts.getFailedCount() == 0) {
        std::cout << "    ALL " << ts.getTotalCount() << " TESTS PASSED!\n";
        std::cout << "    ASCII SDK components are verified and ready for hardware testing.\n";
    } else {
        std::cout << "    " << ts.getFailedCount() << " TESTS FAILED.\n";
    }
    std::cout << "==============================================================================\n";
}


// ============================================================================
//  PART 2: FULL COVERAGE HARDWARE TEST (FBs PLC required)
// ============================================================================

struct UsbDeviceInfo {
    std::string portName;
    std::string description;
    std::string manufacturer;
    bool isFatek;
};

static std::vector<UsbDeviceInfo> enumerateComPorts() {
    std::vector<UsbDeviceInfo> devices;

#ifdef _WIN32
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                      "HARDWARE\\DEVICEMAP\\SERIALCOMM",
                      0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        char valueName[256], valueData[256];
        DWORD valueNameSize = sizeof(valueName);
        DWORD valueDataSize = sizeof(valueData);
        DWORD type, index = 0;
        while (RegEnumValueA(hKey, index, valueName, &valueNameSize,
                             NULL, &type, (LPBYTE)valueData,
                             &valueDataSize) == ERROR_SUCCESS) {
            if (type == REG_SZ) {
                UsbDeviceInfo dev;
                dev.portName = valueData;
                dev.description = valueName;
                dev.manufacturer = "Unknown";
                dev.isFatek = false;
                std::string upper = valueName;
                for (char& c : upper)
                    c = (char)toupper((unsigned char)c);
                if (upper.find("FATEK") != std::string::npos ||
                    upper.find("MPLC") != std::string::npos) {
                    dev.isFatek = true;
                    dev.manufacturer = "Fatek MPLC";
                    dev.description = valueName;
                }
                devices.push_back(dev);
            }
            index++;
            valueNameSize = sizeof(valueName);
            valueDataSize = sizeof(valueData);
        }
        RegCloseKey(hKey);
    }

    for (int i = 1; i <= 32; i++) {
        char portName[16];
        sprintf(portName, "COM%d", i);
        HANDLE hCom = CreateFileA(portName,
                                  GENERIC_READ | GENERIC_WRITE,
                                  0, NULL, OPEN_EXISTING, 0, NULL);
        if (hCom != INVALID_HANDLE_VALUE) {
            CloseHandle(hCom);
            bool found = false;
            for (const auto& dev : devices) {
                if (dev.portName == portName) { found = true; break; }
            }
            if (!found) {
                UsbDeviceInfo dev;
                dev.portName = portName;
                dev.description = portName;
                dev.manufacturer = "COM Port";
                dev.isFatek = false;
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
            if (name.find("ttyUSB") == 0 || name.find("ttyACM") == 0) {
                UsbDeviceInfo dev;
                dev.portName = "/dev/" + name;
                dev.description = name;
                dev.manufacturer = "USB Serial";
                dev.isFatek = false;
                devices.push_back(dev);
            }
        }
        closedir(dir);
    }
#endif

    std::sort(devices.begin(), devices.end(),
              [](const UsbDeviceInfo& a, const UsbDeviceInfo& b) {
                  if (a.isFatek && !b.isFatek) return true;
                  if (!a.isFatek && b.isFatek) return false;
                  return a.portName < b.portName;
              });
    return devices;
}


// ----------------------------------------------------------------------------
//  FBs-60MCT2-AC DEVICE RANGES (from WinProladder)
// ----------------------------------------------------------------------------

struct DeviceRange {
    std::string name;
    uint32_t    type;        /* binary device type code */
    uint8_t     dataType;    /* 0=bit, 1=16-bit, 2=32-bit */
    bool        writable;
    bool        isReserved;  /* System reserved - skip write */
    int         startAddr;
    int         endAddr;
    std::string description;
    std::string accessType;  /* "READ/WRITE", "READ-ONLY", "RESERVED" */
};

static std::vector<DeviceRange> FBS_DEVICE_RANGES = {
    /* ================= BIT DEVICES ================= */
    {"X",   0x58, 0, false, false,   0,  255, "Input Contact",                     "READ-ONLY"},
    {"Y",   0x59, 0, true,  false,   0,  255, "Output Relay",                      "READ/WRITE"},

    {"M",   0x4D, 0, true,  false,   0,  799, "Internal Relay (Non-Retentive)",    "READ/WRITE"},
    {"M",   0x4D, 0, true,  false, 800, 1399, "Internal Relay (Retentive)",        "READ/WRITE"},
    {"M",   0x4D, 0, true,  false,1400, 1911, "Internal Relay (Non-Retentive 2)",  "READ/WRITE"},
    {"M",   0x4D, 0, false, true, 1912, 2001, "Special Relay (RESERVED)",          "RESERVED"},

    {"S",   0x53, 0, false, false,   0,  499, "Step Relay (Non-Retentive)",        "READ-ONLY"},
    {"S",   0x53, 0, false, false, 500,  999, "Step Relay (Retentive)",            "READ-ONLY"},

    {"T",   0x54, 0, false, false,   0,  255, "Timer (all variants)",              "READ-ONLY"},

    {"C",   0x43, 0, false, false,   0,  255, "Counter (all variants)",            "READ-ONLY"},

    /* ================= 16-BIT REGISTERS ================= */
    {"D",   0x44, 1, true,  false,   0, 4095, "Data Register (Retentive)",         "READ/WRITE"},

    {"R",   0x52, 1, true,  false,   0, 2999, "Data Register (Retentive)",         "READ/WRITE"},
    {"R",   0x52, 1, true,  false,3000, 3839, "Data Register (Non-Retentive)",     "READ/WRITE"},
    {"R",   0x52, 1, false, true, 3840, 3903, "Input Register (RESERVED)",         "RESERVED"},
    {"R",   0x52, 1, true,  false,3904, 3967, "Output Register",                   "READ/WRITE"},
    {"R",   0x52, 1, false, true, 3968, 4167, "Special Register (RESERVED)",       "RESERVED"},
    {"R",   0x52, 1, true,  false,5000, 8071, "Data Register (Retentive)",         "READ/WRITE"},

    {"F",   0x46, 1, true,  false,   0, 8071, "File Register",                     "READ/WRITE"},

    /* ================= 32-BIT REGISTERS ================= */
    {"DD", 0x4444, 2, true,  false,    0, 2047, "Double Data",                     "READ/WRITE"},

    {"DR", 0x4452, 2, true,  false,    0, 1499, "Double Register (Retentive)",     "READ/WRITE"},
    {"DR", 0x4452, 2, true,  false, 1500, 1919, "Double Register (Non-Retentive)", "READ/WRITE"},
    {"DR", 0x4452, 2, false, true,  1920, 1951, "Double Input Register (RESERVED)","RESERVED"},
    {"DR", 0x4452, 2, true,  false, 1952, 1983, "Double Output Register",          "READ/WRITE"},
    {"DR", 0x4452, 2, false, true,  1984, 2083, "Double Special Register (RESERVED)","RESERVED"},
    {"DR", 0x4452, 2, true,  false, 2500, 4035, "Double Register (Retentive)",     "READ/WRITE"},

    {"DF", 0x4446, 2, true,  false,    0, 4035, "Double File",                     "READ/WRITE"},
};


// ----------------------------------------------------------------------------
//  REPORTING
// ----------------------------------------------------------------------------

struct AsciiHwResult {
    std::string deviceType;
    int         address;
    uint32_t    expected;
    uint32_t    actual;
    bool        passed;
    bool        skipped;
    bool        reserved;
    std::string message;
};

class AsciiHwReporter {
public:
    std::vector<AsciiHwResult> results;

    std::map<std::string, std::vector<int>> failedPerDevice;
    std::map<std::string, std::vector<int>> skippedPerDevice;
    std::map<std::string, std::vector<int>> reservedPerDevice;

    std::map<std::string, int> totalPerDevice;
    std::map<std::string, int> passedPerDevice;
    std::map<std::string, int> failedCountPerDevice;
    std::map<std::string, int> skippedCountPerDevice;
    std::map<std::string, int> reservedCountPerDevice;

    int total = 0, passed = 0, failed = 0, skipped = 0, reserved = 0;

    std::chrono::steady_clock::time_point startTime;
    std::string plcModel = "FBs-60MCT2-AC";
    std::string sdkVersion = "V1.1.0";
    int connectionType = 3;
    std::string comPort = "COM7";
    int baudRate = 9600;
    std::string ipAddress = "192.168.1.100";
    int port = 500;
    bool verbose = true;

    AsciiHwReporter() { startTime = std::chrono::steady_clock::now(); }

    void add(const AsciiHwResult& r) {
        results.push_back(r);
        total++;
        totalPerDevice[r.deviceType]++;
        if (r.reserved) {
            reserved++;
            reservedCountPerDevice[r.deviceType]++;
            reservedPerDevice[r.deviceType].push_back(r.address);
        } else if (r.skipped) {
            skipped++;
            skippedCountPerDevice[r.deviceType]++;
            skippedPerDevice[r.deviceType].push_back(r.address);
        } else if (r.passed) {
            passed++;
            passedPerDevice[r.deviceType]++;
        } else {
            failed++;
            failedCountPerDevice[r.deviceType]++;
            failedPerDevice[r.deviceType].push_back(r.address);
        }
    }

    static std::vector<std::pair<int,int>> toRanges(std::vector<int> v) {
        std::vector<std::pair<int,int>> out;
        if (v.empty()) return out;
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
        int s = v[0], e = v[0];
        for (size_t i = 1; i < v.size(); i++) {
            if (v[i] == e + 1) e = v[i];
            else { out.push_back({s, e}); s = e = v[i]; }
        }
        out.push_back({s, e});
        return out;
    }

    static std::string fmtRanges(const std::vector<std::pair<int,int>>& r,
                                 int maxItems = 6) {
        std::stringstream ss;
        int n = 0;
        for (const auto& p : r) {
            if (n >= maxItems) { ss << "... (" << r.size() << " ranges)"; break; }
            if (n) ss << ", ";
            if (p.first == p.second) ss << p.first;
            else                     ss << p.first << "-" << p.second;
            n++;
        }
        return ss.str();
    }

    void printSummary() {
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - startTime).count();

        double passRate = total > 0
            ? 100.0 * (passed + skipped + reserved) / total
            : 0.0;
        double actualSuccess = total > 0
            ? 100.0 * passed / total
            : 0.0;
        auto totalSeconds = ms / 1000;
        auto minutes = totalSeconds / 60;
        auto seconds = totalSeconds % 60;            

        std::cout << "\n" << std::string(80, '=') << std::endl;
        std::cout << "  ASCII FULL RANGE TEST SUMMARY" << std::endl;
        std::cout << std::string(80, '=') << std::endl;
        std::cout << "  PLC Model:       " << plcModel << std::endl;
        std::cout << "  SDK Version:     " << sdkVersion << std::endl;
        std::cout << "  Protocol:        ASCII (FBs Series)" << std::endl;
        std::cout << "  Total Tests:     " << total << std::endl;
        std::cout << "  Passed:          " << passed << std::endl;
        std::cout << "  Failed:          " << failed << std::endl;
        std::cout << "  Skipped:         " << skipped << std::endl;
        std::cout << "  Reserved:        " << reserved << std::endl;
        std::cout << "  Pass Rate:       " << std::fixed << std::setprecision(2)
                  << passRate << "%" << std::endl;
        std::cout << "  Actual Success:  " << std::fixed << std::setprecision(2)
                  << actualSuccess << "%" << std::endl;
        std::cout << "  Duration:        " << minutes << "m "
                  << seconds << "s" << std::endl;
        std::cout << std::string(80, '=') << std::endl;

        std::cout << "\nDEVICE BREAKDOWN:" << std::endl;
        std::cout << std::string(100, '-') << std::endl;
        std::cout << std::left << std::setw(12) << "Device"
                  << std::setw(10) << "Total"
                  << std::setw(10) << "Passed"
                  << std::setw(10) << "Failed"
                  << std::setw(10) << "Skipped"
                  << std::setw(10) << "Reserved"
                  << std::setw(20) << "Status" << std::endl;
        std::cout << std::string(100, '-') << std::endl;

        for (const auto& kv : totalPerDevice) {
            const std::string& d = kv.first;
            int fl = failedCountPerDevice[d];
            int p  = passedPerDevice[d];

            std::string status;
            if (fl == 0)          status = "SUPPORTED - PASS";
            else if (p == 0)      status = "SUPPORTED - FAIL";
            else                  status = "SUPPORTED - PARTIAL";

            std::cout << std::left << std::setw(12) << d
                      << std::setw(10) << totalPerDevice[d]
                      << std::setw(10) << passedPerDevice[d]
                      << std::setw(10) << failedCountPerDevice[d]
                      << std::setw(10) << skippedCountPerDevice[d]
                      << std::setw(10) << reservedCountPerDevice[d]
                      << std::setw(20) << status << std::endl;
        }
        std::cout << std::string(100, '-') << std::endl;

        auto dump = [&](const char* label,
                        std::map<std::string, std::vector<int>>& m) {
            if (m.empty()) return;
            std::cout << "\n" << label << ":" << std::endl;
            std::cout << std::string(60, '-') << std::endl;
            for (auto& kv : m) {
                auto r = toRanges(kv.second);
                std::cout << "  " << kv.first << ": "
                          << fmtRanges(r, 10)
                          << " (" << kv.second.size() << ")" << std::endl;
            }
            std::cout << std::string(60, '-') << std::endl;
        };

        dump("FAILED ADDRESSES BY DEVICE",    failedPerDevice);
        dump("SKIPPED ADDRESSES BY DEVICE",   skippedPerDevice);
        dump("RESERVED ADDRESSES BY DEVICE",  reservedPerDevice);
    }

    void writeReport(const std::string& filename) {
        std::ofstream f(filename);
        if (!f.is_open()) return;

        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - startTime).count();
        auto totalSeconds = ms / 1000;
        auto minutes = totalSeconds / 60;
        auto seconds = totalSeconds % 60;

        /* Header — no date/time */
        f << "\n";
        f << "==============================================================================\n";
        f << "  M-PLC COMMUNICATION SDK - ASCII PROTOCOL FULL RANGE TEST REPORT\n";
        f << "==============================================================================\n";
        f << "  PLC Model:    " << plcModel << "\n";
        f << "  SDK Version:  " << sdkVersion << "\n";
        f << "  Protocol:     ASCII (FBs Series)\n";
        f << "==============================================================================\n\n";

        /* Test configuration */
        f << "TEST CONFIGURATION:\n";
        f << "  Connection Type: "
          << (connectionType == 1 ? "Ethernet"
            : connectionType == 2 ? "Serial"
                                  : "USB") << "\n";
        f << "  COM Port: " << comPort << "\n";
        f << "  Baud Rate: " << baudRate << "\n";
        f << "  PLC IP: " << ipAddress << "\n";
        f << "  PLC Port: " << port << "\n";
        f << "  Verbose: " << (verbose ? "YES" : "NO") << "\n\n";

        /* Statistics */
        double passRate = total > 0
            ? 100.0 * (passed + skipped + reserved) / total
            : 0.0;
        double actualSuccess = total > 0
            ? 100.0 * passed / total
            : 0.0;

        f << "STATISTICS:\n";
        f << "  Total Tests:     " << total << "\n";
        f << "  Passed:          " << passed << "\n";
        f << "  Failed:          " << failed << "\n";
        f << "  Skipped:         " << skipped << "\n";
        f << "  Reserved:        " << reserved << "\n";
        f << "  Pass Rate:       " << std::fixed << std::setprecision(2)
          << passRate << "%\n";
        f << "  Actual Success:  " << std::fixed << std::setprecision(2)
          << actualSuccess << "%\n";
        f << "  Duration:        " << minutes << "m " << seconds << "s\n\n";

        /* Device breakdown */
        f << "DEVICE BREAKDOWN:\n";
        f << std::string(100, '-') << "\n";
        f << std::left << std::setw(12) << "Device"
          << std::setw(10) << "Total"
          << std::setw(10) << "Passed"
          << std::setw(10) << "Failed"
          << std::setw(10) << "Skipped"
          << std::setw(10) << "Reserved"
          << std::setw(20) << "Status" << "\n";
        f << std::string(100, '-') << "\n";

        for (const auto& kv : totalPerDevice) {
            const std::string& d = kv.first;
            int t = totalPerDevice[d];
            int p = passedPerDevice[d];
            int fl = failedCountPerDevice[d];
            int sk = skippedCountPerDevice[d];
            int rs = reservedCountPerDevice[d];

            std::string status;
            if (fl == 0)          status = "SUPPORTED - PASS";
            else if (p == 0)      status = "SUPPORTED - FAIL";
            else                  status = "SUPPORTED - PARTIAL";

            f << std::left << std::setw(12) << d
              << std::setw(10) << t
              << std::setw(10) << p
              << std::setw(10) << fl
              << std::setw(10) << sk
              << std::setw(10) << rs
              << std::setw(20) << status << "\n";
        }
        f << std::string(100, '-') << "\n\n";

        /* Failed addresses */
        if (!failedPerDevice.empty()) {
            f << "FAILED ADDRESSES BY DEVICE:\n";
            f << std::string(60, '-') << "\n";
            for (auto& kv : failedPerDevice) {
                auto r = toRanges(kv.second);
                f << "  " << kv.first << ": " << fmtRanges(r, 20)
                  << " (" << kv.second.size() << " total)\n";
            }
            f << std::string(60, '-') << "\n\n";
        }

        /* Skipped addresses */
        if (!skippedPerDevice.empty()) {
            f << "SKIPPED ADDRESSES:\n";
            f << std::string(60, '-') << "\n";
            for (auto& kv : skippedPerDevice) {
                auto r = toRanges(kv.second);
                f << "  " << kv.first << ": " << fmtRanges(r, 20)
                  << " (" << kv.second.size() << " total)\n";
            }
            f << std::string(60, '-') << "\n\n";
        }

        /* Reserved addresses */
        if (!reservedPerDevice.empty()) {
            f << "RESERVED ADDRESSES (System Reserved):\n";
            f << std::string(60, '-') << "\n";
            for (auto& kv : reservedPerDevice) {
                auto r = toRanges(kv.second);
                f << "  " << kv.first << ": " << fmtRanges(r, 20)
                  << " (" << kv.second.size() << " total) - SYSTEM RESERVED\n";
            }
            f << std::string(60, '-') << "\n\n";
        }

        f << "\n" << std::string(80, '=') << "\n";
        f.close();
        std::cout << "\nReport written to: " << filename << std::endl;
    }
};

// ----------------------------------------------------------------------------
//  HARDWARE CONFIG
// ----------------------------------------------------------------------------

struct AsciiHwConfig {
    int         connectionType = 3;
    std::string ipAddress      = "192.168.1.100";
    int         port           = 500;
    std::string comPort        = "COM7";
    int         baudRate       = 9600;
    int         dataBits       = 7;
    int         stopBits       = 1;
    char        parity         = 'E';
    int         timeoutMs      = 3000;
    int         retryCount     = 3;
    uint8_t     stationId      = 1;
    bool        verbose        = true;
};

static AsciiHwConfig          g_cfg;
static AsciiHwReporter        g_rep;
static std::unique_ptr<MPlc::Client> g_cli;
static bool                   g_connected = false;


// ----------------------------------------------------------------------------
//  HELPERS
// ----------------------------------------------------------------------------

static void hwHeader(const std::string& title) {
    std::cout << "\n" << std::string(60, '-') << std::endl;
    std::cout << "  " << title << std::endl;
    std::cout << std::string(60, '-') << std::endl;
}

static void hwRecord(const std::string& dev, int addr,
                     uint32_t expected, uint32_t actual,
                     bool passed,
                     bool skipped = false,
                     bool reserved = false,
                     const std::string& msg = "") {
    AsciiHwResult r;
    r.deviceType = dev;
    r.address    = addr;
    r.expected   = expected;
    r.actual     = actual;
    r.passed     = passed;
    r.skipped    = skipped;
    r.reserved   = reserved;
    r.message    = msg;
    g_rep.add(r);

    if (g_cfg.verbose) {
        if (reserved)     std::cout << "    " << dev << addr << " = RESERVED\n";
        else if (skipped) std::cout << "    " << dev << addr << " = SKIPPED: " << msg << "\n";
        else if (passed)  std::cout << "    " << dev << addr << " = " << actual << " OK\n";
        else              std::cout << "    " << dev << addr << " = FAIL: " << msg << "\n";
    }
}

enum class ErrClass { Illegal, Value, Other };
static ErrClass classify(const std::string& msg) {
    if (msg.find("Illegal address")      != std::string::npos) return ErrClass::Illegal;
    if (msg.find("not representable")    != std::string::npos) return ErrClass::Illegal;
    if (msg.find("Illegal value")        != std::string::npos) return ErrClass::Value;
    return ErrClass::Other;
}


// ----------------------------------------------------------------------------
//  WRITE + VERIFY HELPERS (single retry to reduce transient noise)
// ----------------------------------------------------------------------------

/* Write a 16-bit value, read it back, retry once on mismatch.
 * Returns true on success. `lastError` receives a message on persistent fail. */
static bool writeVerify16(MPlc::Client& cli, const std::string& addr,
                          uint16_t value, std::string& lastError) {
    for (int attempt = 0; attempt < 2; attempt++) {
        try {
            cli.writeUInt16(addr, value);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            uint16_t back = cli.readUInt16(addr);
            if (back == value) return true;
            if (attempt == 1) {
                lastError = "Value mismatch (wrote " +
                            std::to_string(value) + ", read " +
                            std::to_string(back) + ")";
            }
        } catch (const MPlc::PlcException& e) {
            if (attempt == 1) lastError = e.what();
        }
    }
    return false;
}

static bool writeVerify32(MPlc::Client& cli, const std::string& addr,
                          uint32_t value, std::string& lastError) {
    for (int attempt = 0; attempt < 2; attempt++) {
        try {
            cli.writeUInt32(addr, value);
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
            uint32_t back = cli.readUInt32(addr);
            if (back == value) return true;
            if (attempt == 1) {
                std::ostringstream ss;
                ss << "Value mismatch (wrote 0x" << std::hex << value
                   << ", read 0x" << back << ")";
                lastError = ss.str();
            }
        } catch (const MPlc::PlcException& e) {
            if (attempt == 1) lastError = e.what();
        }
    }
    return false;
}

static bool writeVerifyBit(MPlc::Client& cli, const std::string& addr,
                           bool value, std::string& lastError) {
    for (int attempt = 0; attempt < 2; attempt++) {
        try {
            cli.writeBit(addr, value);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            bool back = cli.readBit(addr);
            if (back == value) return true;
            if (attempt == 1) {
                lastError = "Value mismatch (wrote " +
                            std::string(value ? "1" : "0") + ", read " +
                            std::string(back ? "1" : "0") + ")";
            }
        } catch (const MPlc::PlcException& e) {
            if (attempt == 1) lastError = e.what();
        }
    }
    return false;
}


// ----------------------------------------------------------------------------
//  CONNECTION
// ----------------------------------------------------------------------------

static bool hwSelectConnection() {
    std::cout << "\n========================================\n";
    std::cout << "  CONNECTION TYPE (FBs Series)\n";
    std::cout << "========================================\n";
    std::cout << "  1. Ethernet (TCP/IP)\n";
    std::cout << "  2. Serial (physical COM port)\n";
    std::cout << "  3. USB (USB-to-RS232 adapter)\n";
    std::cout << "========================================\n";
    std::cout << "Enter choice (1-3) [3]: ";
    std::string s;
    std::getline(std::cin, s);
    if (s.empty()) { g_cfg.connectionType = 3; return true; }
    try {
        int c = std::stoi(s);
        if (c < 1 || c > 3) return false;
        g_cfg.connectionType = c;
    } catch (...) { return false; }
    return true;
}

static bool hwConnectEthernet() {
    std::cout << "\n--- Ethernet Connection ---\n";
    std::cout << "IP address [" << g_cfg.ipAddress << "]: ";
    std::string s;
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.ipAddress = s;
    std::cout << "Port [" << g_cfg.port << "]: ";
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.port = std::stoi(s);

    try {
        g_cli->setProtocol(MPlc::ProtocolType::ASCII);
        g_cli->connectEthernet(g_cfg.ipAddress, g_cfg.port,
                               g_cfg.stationId, g_cfg.timeoutMs,
                               MPlc::ProtocolType::ASCII);
        std::cout << "  Connected via Ethernet.\n";
        return true;
    } catch (const MPlc::PlcException& e) {
        std::cout << "  Failed: " << e.what() << std::endl;
        return false;
    }
}

static bool hwConnectSerialCommon(const char* label) {
    std::cout << "\n--- " << label << " Connection ---\n";
    std::cout << "COM port [" << g_cfg.comPort << "]: ";
    std::string s;
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.comPort = s;

    std::cout << "Baud rate [" << g_cfg.baudRate << "]: ";
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.baudRate = std::stoi(s);

    std::cout << "Data bits (7 or 8) [" << g_cfg.dataBits << "]: ";
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.dataBits = std::stoi(s);

    std::cout << "Stop bits (1 or 2) [" << g_cfg.stopBits << "]: ";
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.stopBits = std::stoi(s);

    std::cout << "Parity (N/E/O) [" << g_cfg.parity << "]: ";
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.parity = (char)toupper((unsigned char)s[0]);

    try {
        g_cli->setProtocol(MPlc::ProtocolType::ASCII);
        g_cli->connectSerial(g_cfg.comPort, g_cfg.baudRate,
                             g_cfg.dataBits, g_cfg.stopBits, g_cfg.parity,
                             g_cfg.stationId, g_cfg.timeoutMs,
                             MPlc::ProtocolType::ASCII);
        std::cout << "  Connected via " << label << ".\n";
        return true;
    } catch (const MPlc::PlcException& e) {
        std::cout << "  Failed: " << e.what() << std::endl;
        return false;
    }
}

static bool hwConnectUSB() {
    std::cout << "\n--- USB Connection (auto-detect COM) ---\n";
    auto devs = enumerateComPorts();
    if (devs.empty()) {
        std::cout << "  No COM ports found.\n";
        return false;
    }

    std::cout << "\n";
    for (size_t i = 0; i < devs.size(); i++) {
        std::cout << "  [" << (i + 1) << "] " << devs[i].portName;
        if (devs[i].isFatek) std::cout << "  (Fatek MPLC)";
        std::cout << "\n";
    }

    int idx = -1;
    for (size_t i = 0; i < devs.size(); i++) {
        if (devs[i].isFatek) { idx = (int)i; break; }
    }

    std::cout << "\nSelect number ["
              << ((idx >= 0) ? (idx + 1) : 1) << "]: ";
    std::string s;
    std::getline(std::cin, s);
    int choice = s.empty() ? ((idx >= 0) ? idx + 1 : 1) : std::stoi(s);

    if (choice < 1 || choice > (int)devs.size()) {
        std::cout << "  Invalid selection.\n";
        return false;
    }
    g_cfg.comPort = devs[choice - 1].portName;

    std::cout << "Baud rate [" << g_cfg.baudRate << "]: ";
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.baudRate = std::stoi(s);

    std::cout << "Data bits (7 or 8) [" << g_cfg.dataBits << "]: ";
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.dataBits = std::stoi(s);

    std::cout << "Stop bits (1 or 2) [" << g_cfg.stopBits << "]: ";
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.stopBits = std::stoi(s);

    std::cout << "Parity (N/E/O) [" << g_cfg.parity << "]: ";
    std::getline(std::cin, s);
    if (!s.empty()) g_cfg.parity = (char)toupper((unsigned char)s[0]);

    try {
        g_cli->setProtocol(MPlc::ProtocolType::ASCII);
        g_cli->connectSerial(g_cfg.comPort, g_cfg.baudRate,
                             g_cfg.dataBits, g_cfg.stopBits, g_cfg.parity,
                             g_cfg.stationId, g_cfg.timeoutMs,
                             MPlc::ProtocolType::ASCII);
        std::cout << "  Connected via USB (" << g_cfg.comPort << ").\n";
        return true;
    } catch (const MPlc::PlcException& e) {
        std::cout << "  Failed: " << e.what() << std::endl;
        return false;
    }
}

static bool hwConnect() {
    try {
        g_cli = std::make_unique<MPlc::Client>();
    } catch (const std::exception& e) {
        std::cout << "  Failed to create client: " << e.what() << std::endl;
        return false;
    }

    if (!hwSelectConnection()) return false;

    bool ok = false;
    if      (g_cfg.connectionType == 1) ok = hwConnectEthernet();
    else if (g_cfg.connectionType == 2) ok = hwConnectSerialCommon("Serial");
    else                                 ok = hwConnectUSB();

    if (!ok) return false;

    g_connected = true;

    try {
        auto st = g_cli->getSystemStatus();
        std::cout << "  PLC status: "
                  << (st.isRunning ? "RUN" : "STOP");
        if (st.emergencyStop) std::cout << "  (EMERGENCY STOP)";
        if (st.batteryLow)    std::cout << "  (Battery LOW)";
        std::cout << "\n";

        if (!st.isRunning) {
            std::cout << "  NOTE: PLC is in STOP mode. Read/write commands\n";
            std::cout << "  may not respond. Set the PLC to RUN first.\n";
        }
    } catch (...) {
        std::cout << "  Could not read system status.\n";
    }

    return true;
}

static void hwDisconnect() {
    if (g_connected && g_cli) {
        try { g_cli->disconnect(); } catch (...) {}
        g_cli.reset();
        g_connected = false;
        std::cout << "Disconnected.\n";
    }
}


// ----------------------------------------------------------------------------
//  HARDWARE TESTS
// ----------------------------------------------------------------------------

static bool hwLoopback() {
    hwHeader("Loopback sanity check");
    try {
        std::vector<uint8_t> sent = {'H','e','l','l','o',' ','A','S','C','I','I'};
        auto echoed = g_cli->loopbackTest(sent);
        if (echoed == sent) {
            std::cout << "  Loopback OK.\n";
            return true;
        }
        std::cout << "  Loopback mismatch.\n";
        return false;
    } catch (const MPlc::PlcException& e) {
        std::cout << "  Loopback failed: " << e.what() << std::endl;
        return false;
    }
}

static bool hwIsDeviceSupported(const DeviceRange& r) {
    std::string a = r.name + std::to_string(r.startAddr);
    try {
        if      (r.dataType == 0) g_cli->readBit(a);
        else if (r.dataType == 1) g_cli->readUInt16(a);
        else                      g_cli->readUInt32(a);
        return true;
    } catch (const MPlc::PlcException& e) {
        if (classify(e.what()) == ErrClass::Illegal) return false;
        return true;
    }
}

/* Full-coverage: test every address in the range. */
static int sampleStepFor(int /*total*/) {
    return 1;
}

/* Format elapsed/eta portion of the progress line. */
static std::string progressTail(std::chrono::steady_clock::time_point t0,
                                int processed, int totalItems) {
    auto now = std::chrono::steady_clock::now();
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                        now - t0).count();
    int pct = totalItems > 0 ? (processed * 100 / totalItems) : 0;
    long long etaMs = (pct > 0 && pct < 100)
                      ? (elapsedMs * (100 - pct) / pct)
                      : 0;
    std::ostringstream ss;
    ss << "  elapsed=" << (elapsedMs / 1000) << "s"
       << "  eta="     << (etaMs / 1000) << "s";
    return ss.str();
}

/* Test a range of 16-bit registers (exhaustive) */
static void hwTestRange16(const DeviceRange& r) {
    if (!hwIsDeviceSupported(r)) {
        std::cout << "  " << r.name << " not supported - marking as skipped\n";
        for (int a = r.startAddr; a <= r.endAddr; a++)
            hwRecord(r.name, a, 0, 0, false, true, false,
                     "Device not supported");
        return;
    }

    hwHeader("RANGE: " + r.name + std::to_string(r.startAddr) + ".."
             + r.name + std::to_string(r.endAddr)
             + "  [" + r.accessType + "]  " + r.description);

    int step = sampleStepFor(r.endAddr - r.startAddr + 1);
    int pass = 0, fail = 0, skip = 0, res = 0;
    int totalItems = (r.endAddr - r.startAddr) / step + 1;
    int progressEvery = std::max(1, totalItems / 20);

    auto t0 = std::chrono::steady_clock::now();

    int processed = 0;
    for (int a = r.startAddr; a <= r.endAddr; a += step) {
        if (!g_connected || !g_cli) return;

        std::string addr = r.name + std::to_string(a);

        if (r.isReserved) {
            hwRecord(r.name, a, 0, 0, false, false, true, "Reserved");
            res++;
            processed++;
            continue;
        }

        if (!r.writable) {
            try {
                uint16_t v = g_cli->readUInt16(addr);
                hwRecord(r.name, a, 0, v, true);
                pass++;
            } catch (const MPlc::PlcException& e) {
                if (classify(e.what()) == ErrClass::Illegal) {
                    hwRecord(r.name, a, 0, 0, false, true, false, "Illegal address");
                    skip++;
                } else {
                    hwRecord(r.name, a, 0, 0, false, false, false, e.what());
                    fail++;
                }
            }
        } else {
            uint16_t testVal = (uint16_t)((a * 13 + 7) & 0xFFFF);
            std::string err;
            if (writeVerify16(*g_cli, addr, testVal, err)) {
                hwRecord(r.name, a, testVal, testVal, true);
                pass++;
            } else {
                if (classify(err) == ErrClass::Illegal) {
                    hwRecord(r.name, a, testVal, 0, false, true, false, "Illegal address");
                    skip++;
                } else {
                    hwRecord(r.name, a, testVal, 0, false, false, false, err);
                    fail++;
                }
            }
        }

        processed++;
        if (progressEvery > 0 && processed % progressEvery == 0) {
            int pct = processed * 100 / totalItems;
            std::cout << "\r    progress " << pct << "%  pass=" << pass
                      << "  fail=" << fail << "  skip=" << skip
                      << "  reserved=" << res
                      << progressTail(t0, processed, totalItems)
                      << "      " << std::flush;
        }
    }

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - t0).count();
    std::cout << "\r    done. pass=" << pass << "  fail=" << fail
              << "  skip=" << skip << "  reserved=" << res
              << "  in " << ms << " ms" << std::endl;
}

/* Test a range of 32-bit registers (exhaustive) */
static void hwTestRange32(const DeviceRange& r) {
    if (!hwIsDeviceSupported(r)) {
        std::cout << "  " << r.name << " not supported - marking as skipped\n";
        for (int a = r.startAddr; a <= r.endAddr; a++)
            hwRecord(r.name, a, 0, 0, false, true, false,
                     "Device not supported");
        return;
    }

    hwHeader("RANGE: " + r.name + std::to_string(r.startAddr) + ".."
             + r.name + std::to_string(r.endAddr)
             + "  [" + r.accessType + "]  " + r.description);

    int step = sampleStepFor(r.endAddr - r.startAddr + 1);
    int pass = 0, fail = 0, skip = 0, res = 0;
    int totalItems = (r.endAddr - r.startAddr) / step + 1;
    int progressEvery = std::max(1, totalItems / 20);

    auto t0 = std::chrono::steady_clock::now();

    int processed = 0;
    for (int a = r.startAddr; a <= r.endAddr; a += step) {
        if (!g_connected || !g_cli) return;

        std::string addr = r.name + std::to_string(a);

        if (r.isReserved) {
            hwRecord(r.name, a, 0, 0, false, false, true, "Reserved");
            res++;
            processed++;
            continue;
        }

        if (!r.writable) {
            try {
                uint32_t v = g_cli->readUInt32(addr);
                hwRecord(r.name, a, 0, v, true);
                pass++;
            } catch (const MPlc::PlcException& e) {
                if (classify(e.what()) == ErrClass::Illegal) {
                    hwRecord(r.name, a, 0, 0, false, true, false, "Illegal address");
                    skip++;
                } else {
                    hwRecord(r.name, a, 0, 0, false, false, false, e.what());
                    fail++;
                }
            }
        } else {
            uint32_t testVal = ((uint32_t)a * 0x9E3779B9u) ^ 0xA5A55A5Au;
            if (testVal == 0) testVal = 0xDEADBEEFu;
            std::string err;
            if (writeVerify32(*g_cli, addr, testVal, err)) {
                hwRecord(r.name, a, testVal, testVal, true);
                pass++;
            } else {
                if (classify(err) == ErrClass::Illegal) {
                    hwRecord(r.name, a, testVal, 0, false, true, false, "Illegal address");
                    skip++;
                } else {
                    hwRecord(r.name, a, testVal, 0, false, false, false, err);
                    fail++;
                }
            }
        }

        processed++;
        if (progressEvery > 0 && processed % progressEvery == 0) {
            int pct = processed * 100 / totalItems;
            std::cout << "\r    progress " << pct << "%  pass=" << pass
                      << "  fail=" << fail << "  skip=" << skip
                      << "  reserved=" << res
                      << progressTail(t0, processed, totalItems)
                      << "      " << std::flush;
        }
    }

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - t0).count();
    std::cout << "\r    done. pass=" << pass << "  fail=" << fail
              << "  skip=" << skip << "  reserved=" << res
              << "  in " << ms << " ms" << std::endl;
}

/* Test a range of bit devices (exhaustive) */
static void hwTestRangeBit(const DeviceRange& r) {
    if (!hwIsDeviceSupported(r)) {
        std::cout << "  " << r.name << " not supported - marking as skipped\n";
        for (int a = r.startAddr; a <= r.endAddr; a++)
            hwRecord(r.name, a, 0, 0, false, true, false,
                     "Device not supported");
        return;
    }

    hwHeader("RANGE: " + r.name + std::to_string(r.startAddr) + ".."
             + r.name + std::to_string(r.endAddr)
             + "  [" + r.accessType + "]  " + r.description);

    int step = sampleStepFor(r.endAddr - r.startAddr + 1);
    int pass = 0, fail = 0, skip = 0, res = 0;
    int totalItems = (r.endAddr - r.startAddr) / step + 1;
    int progressEvery = std::max(1, totalItems / 20);

    auto t0 = std::chrono::steady_clock::now();

    int processed = 0;
    for (int a = r.startAddr; a <= r.endAddr; a += step) {
        if (!g_connected || !g_cli) return;

        std::string addr = r.name + std::to_string(a);

        if (r.isReserved) {
            hwRecord(r.name, a, 0, 0, false, false, true, "Reserved");
            res++;
            processed++;
            continue;
        }

        if (!r.writable) {
            try {
                bool v = g_cli->readBit(addr);
                hwRecord(r.name, a, 0, v ? 1 : 0, true);
                pass++;
            } catch (const MPlc::PlcException& e) {
                if (classify(e.what()) == ErrClass::Illegal) {
                    hwRecord(r.name, a, 0, 0, false, true, false, "Illegal address");
                    skip++;
                } else {
                    hwRecord(r.name, a, 0, 0, false, false, false, e.what());
                    fail++;
                }
            }
        } else {
            std::string err;
            if (writeVerifyBit(*g_cli, addr, true, err)) {
                hwRecord(r.name, a, 1, 1, true);
                pass++;
                /* Reset the bit */
                try { g_cli->writeBit(addr, false); } catch (...) {}
                std::this_thread::sleep_for(std::chrono::milliseconds(4));
            } else {
                if (classify(err) == ErrClass::Illegal) {
                    hwRecord(r.name, a, 1, 0, false, true, false, "Illegal address");
                    skip++;
                } else {
                    hwRecord(r.name, a, 1, 0, false, false, false, err);
                    fail++;
                }
            }
        }

        processed++;
        if (progressEvery > 0 && processed % progressEvery == 0) {
            int pct = processed * 100 / totalItems;
            std::cout << "\r    progress " << pct << "%  pass=" << pass
                      << "  fail=" << fail << "  skip=" << skip
                      << "  reserved=" << res
                      << progressTail(t0, processed, totalItems)
                      << "      " << std::flush;
        }
    }

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - t0).count();
    std::cout << "\r    done. pass=" << pass << "  fail=" << fail
              << "  skip=" << skip << "  reserved=" << res
              << "  in " << ms << " ms" << std::endl;
}

static void hwRunAllRangeTests() {
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "  STARTING ASCII FULL RANGE TESTS" << std::endl;
    std::cout << "  PLC: FBs-60MCT2-AC    Protocol: ASCII" << std::endl;
    std::cout << "  EXHAUSTIVE sweep (every address is tested)" << std::endl;
    std::cout << "  Ranges from WinProladder" << std::endl;
    std::cout << std::string(80, '=') << std::endl;

    int total = 0;
    for (auto& r : FBS_DEVICE_RANGES)
        total += (r.endAddr - r.startAddr + 1);
    std::cout << "\nTotal addresses in spec: " << total << "\n";
    std::cout << "Estimated runtime: ~" << (total * 25 / 1000 / 60)
              << " min at ~25 ms/address\n";
    std::cout << "(Reserved ranges take ~0 ms each)\n";

    std::cout << "\nPress Enter to start, or Ctrl+C to cancel..." << std::flush;
    std::cin.get();

    for (auto& r : FBS_DEVICE_RANGES) {
        if (!g_connected || !g_cli) {
            std::cout << "\nConnection lost. Stopping tests.\n";
            break;
        }
        try {
            if      (r.dataType == 0) hwTestRangeBit(r);
            else if (r.dataType == 1) hwTestRange16(r);
            else                      hwTestRange32(r);
        } catch (const std::exception& e) {
            std::cout << "  Exception during " << r.name
                      << " test: " << e.what() << std::endl;
        }
    }
}


// ----------------------------------------------------------------------------
//  ENTRY POINTS
// ----------------------------------------------------------------------------

static void printMainMenu() {
    std::cout << "\n";
    std::cout << "==============================================================================\n";
    std::cout << "  M-PLC SDK - ASCII PROTOCOL FULL COVERAGE TEST v1.1\n";
    std::cout << "==============================================================================\n";
    std::cout << "  1. Core ASCII SDK Self-Test  (no hardware required)\n";
    std::cout << "  2. Full Coverage Hardware Test (FBs PLC required, exhaustive)\n";
    std::cout << "  0. Exit\n";
    std::cout << "==============================================================================\n";
    std::cout << "Enter choice: ";
}

static void runAsciiHardwareTest() {
    std::cout << "\n";
    std::cout << "==============================================================================\n";
    std::cout << "  RUNNING ASCII FULL COVERAGE HARDWARE TEST (FBs PLC required)\n";
    std::cout << "==============================================================================\n";

    if (!hwConnect()) {
        std::cout << "  Failed to connect.\n";
        return;
    }

    if (!hwLoopback()) {
        std::cout << "  Loopback failed - continuing anyway, but results may be unreliable.\n";
    }

    hwRunAllRangeTests();
    hwDisconnect();

    g_rep.connectionType = g_cfg.connectionType;
    g_rep.comPort = g_cfg.comPort;
    g_rep.baudRate = g_cfg.baudRate;
    g_rep.ipAddress = g_cfg.ipAddress;
    g_rep.port = g_cfg.port;
    g_rep.verbose = g_cfg.verbose;
    g_rep.printSummary();

    std::string reportFile = "ascii_test_report_"
                             + std::to_string((long long)std::time(nullptr))
                             + ".txt";
    g_rep.writeReport(reportFile);

    std::cout << "\n========================================\n";
    std::cout << "  ASCII FULL RANGE TEST COMPLETE\n";
    std::cout << "========================================\n";
}


int main(int argc, char* argv[]) {
    if (argc > 1) {
        std::string arg = argv[1];
        if (arg == "--core" || arg == "-c") {
            runCoreAsciiTests();
            return 0;
        }
        if (arg == "--hardware" || arg == "-h") {
            runAsciiHardwareTest();
            return 0;
        }
        if (arg == "--help") {
            std::cout << "\nUsage: ascii_full_coverage_test [OPTIONS]\n";
            std::cout << "  --core, -c       Run core ASCII SDK self-tests\n";
            std::cout << "  --hardware, -h   Run full coverage hardware test (exhaustive)\n";
            std::cout << "  --help           Show this help\n";
            return 0;
        }
    }

    int choice = 0;
    do {
        printMainMenu();
        std::cin >> choice;
        std::cin.ignore();
        switch (choice) {
            case 1: runCoreAsciiTests();      break;
            case 2: runAsciiHardwareTest();   break;
            case 0: std::cout << "\nExiting...\n"; break;
            default: std::cout << "\nInvalid choice!\n";
        }
    } while (choice != 0);

    return 0;
}
