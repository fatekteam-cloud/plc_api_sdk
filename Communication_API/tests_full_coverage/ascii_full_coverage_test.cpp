/*
================================================================================
  Fatek Communication SDK - ASCII PROTOCOL FULL COVERAGE TEST SUITE
  PURPOSE:
    A parallel test for the FATEK ASCII protocol (FBs series) that mirrors
    the structure of the existing Binary full_coverage_test.cpp.

    Two modes:
    1. Core ASCII SDK Self-Test  (No hardware required)
       - includes an in-process FBs emulator that exercises the real
         plc_client.c 32-bit (DD/DR/DF) path and the alignment rule
    2. Full Coverage Hardware Test (FBs PLC required)

    DEVICE RANGES (FBs-60MCT2-AC):
      X, Y        : bit devices
      M           : bit devices, split retentive / non-retentive (special relay NOT tested)
      S, T, C     : bit devices, read-only
      D, R, F     : 16-bit registers
      WM (W-view) : 16-bit overlay, alignment 8
      WX, WY      : 16-bit overlays, alignment 8
      WS, WT, WC  : 16-bit overlays, alignment 8
      DD, DR, DF  : 32-bit registers
      DWM (DW-view): 32-bit overlay, alignment 16
      DWX, DWY    : 32-bit overlays, alignment 16
      DWS, DWT, DWC: 32-bit overlays, alignment 16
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
#include <mutex>
#include <cctype>
#include <cstdio>
#include <filesystem>

#ifdef _WIN32
#include <winsock2.h>   /* must precede windows.h */
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <sys/types.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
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
//  PART 1: CORE ASCII SDK SELF-TEST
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
    {
        uint8_t body[] = { 0x02, 0x30, 0x31, 0x34, 0x30 };
        uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
        ts.assertEqual("LRC CMD40 query = 0xC7", 0xC7, (int)lrc);
    }
    {
        uint8_t body[] = { 0x02, 0x30, 0x31, 0x34, 0x31, 0x31 };
        uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
        ts.assertEqual("LRC CMD41 RUN = 0xF9", 0xF9, (int)lrc);
    }
    {
        uint8_t body[] = { 0x02, 0x30, 0x31, 0x34, 0x45,
                           0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47 };
        uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
        ts.assertEqual("LRC CMD4E loopback = 0xB8", 0xB8, (int)lrc);
    }
    {
        uint8_t frame[] = { 0x02, 0x30, 0x31, 0x34, 0x30, 0x43, 0x37, 0x03 };
        ts.assertEqual("fatek_lrc_verify valid frame", 1,
                       fatek_lrc_verify(frame, sizeof(frame)));
    }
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
#if defined(FATEK_BUILD_COMBINED)
    ts.assertEqual("ProtocolType::BINARY", 0, (int)MPlc::ProtocolType::BINARY);
    ts.assertEqual("ProtocolType::ASCII",  1, (int)MPlc::ProtocolType::ASCII);
#endif
    ts.assertEqualStr("protocol name", "ASCII (FBs Series)", MPLC_PROTOCOL_NAME);
    return true;
}

static bool ascii_test_lrc_format(AsciiTestSuite& ts) {
    uint8_t data[] = { 0x02, 0x30, 0x31, 0x34, 0x30 };
    char buf[8] = {0};
    int rc = fatek_lrc_calculate(data, sizeof(data), buf);
    ts.assertEqual("LRC string rc", 0, rc);
    ts.assertEqualStr("LRC string uppercase", "C7", buf);
    return true;
}

// ============================================================================
//  SECTION 6 SUPPORT: IN-PROCESS FBs PLC EMULATOR (loopback TCP, no hardware)
//
//  Purpose: drive the REAL plc_client.c ASCII code (address parsing, alignment
//  check, frame building, LRC, response parsing) against a tiny fake PLC, so a
//  regression such as the DD/DR "Illegal format" bug is caught WITHOUT a PLC.
// ============================================================================

#ifdef _WIN32
typedef SOCKET emu_sock_t;
#  define EMU_BAD_SOCK   INVALID_SOCKET
#  define EMU_CLOSE(s)   closesocket(s)
#else
typedef int emu_sock_t;
#  define EMU_BAD_SOCK   (-1)
#  define EMU_CLOSE(s)   close(s)
#endif

class FakeFbsPlc {
public:
    ~FakeFbsPlc() { stop(); }

    bool start() {
#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
        m_wsa = true;
#endif
        m_listen = socket(AF_INET, SOCK_STREAM, 0);
        if (m_listen == EMU_BAD_SOCK) return false;

        sockaddr_in addr;
        std::memset(&addr, 0, sizeof(addr));
        addr.sin_family      = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port        = 0;   /* let the OS pick a free port */
        if (bind(m_listen, (sockaddr*)&addr, sizeof(addr)) != 0) return false;

#ifdef _WIN32
        int len = (int)sizeof(addr);
#else
        socklen_t len = (socklen_t)sizeof(addr);
#endif
        if (getsockname(m_listen, (sockaddr*)&addr, &len) != 0) return false;
        m_port = (int)ntohs(addr.sin_port);
        if (listen(m_listen, 1) != 0) return false;

        m_stop   = false;
        m_thread = std::thread(&FakeFbsPlc::serve, this);
        return true;
    }

    void stop() {
        m_stop = true;
        if (m_thread.joinable()) m_thread.join();
        if (m_listen != EMU_BAD_SOCK) { EMU_CLOSE(m_listen); m_listen = EMU_BAD_SOCK; }
#ifdef _WIN32
        if (m_wsa) { WSACleanup(); m_wsa = false; }
#endif
    }

    int port() const { return m_port; }

    /* Every request the PLC received, as "CMD:DATA" (e.g. "47:01DD00000A5A55A5A"). */
    std::vector<std::string> requests() {
        std::lock_guard<std::mutex> lk(m_mtx);
        return m_requests;
    }
    int illegalFormatCount() {
        std::lock_guard<std::mutex> lk(m_mtx);
        return m_illegalFormat;
    }
    bool sawRequest(const std::string& cmdColonData) {
        std::lock_guard<std::mutex> lk(m_mtx);
        return std::find(m_requests.begin(), m_requests.end(), cmdColonData)
               != m_requests.end();
    }

private:
    emu_sock_t  m_listen = EMU_BAD_SOCK;
    int         m_port   = 0;
    std::thread m_thread;
    std::atomic<bool> m_stop{false};
#ifdef _WIN32
    bool        m_wsa = false;
#endif
    std::mutex  m_mtx;
    std::vector<std::string> m_requests;
    int         m_illegalFormat = 0;
    std::map<std::pair<char,int>, uint16_t> m_reg16;   /* (file, addr) */
    std::map<std::pair<char,int>, uint32_t> m_reg32;   /* (file, addr) */

    static bool readable(emu_sock_t s, int ms) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(s, &fds);
        timeval tv;
        tv.tv_sec  = ms / 1000;
        tv.tv_usec = (ms % 1000) * 1000;
#ifdef _WIN32
        int r = select(0, &fds, NULL, NULL, &tv);
#else
        int r = select(s + 1, &fds, NULL, NULL, &tv);
#endif
        return r > 0;
    }

    static bool hexField(const std::string& s, size_t pos, size_t n, unsigned& out) {
        if (pos + n > s.size()) return false;
        out = 0;
        for (size_t i = 0; i < n; i++) {
            char c = s[pos + i];
            unsigned d;
            if      (c >= '0' && c <= '9') d = (unsigned)(c - '0');
            else if (c >= 'A' && c <= 'F') d = (unsigned)(c - 'A') + 10;
            else if (c >= 'a' && c <= 'f') d = (unsigned)(c - 'a') + 10;
            else return false;
            out = (out << 4) | d;
        }
        return true;
    }

    /* Returns ERR char + response payload. */
    std::string handle(const std::string& cmd, const std::string& data) {
        const std::string illegalFormat = "4";
        auto fail = [&]() {
            std::lock_guard<std::mutex> lk(m_mtx);
            m_illegalFormat++;
            return illegalFormat;
        };

        if (cmd != "46" && cmd != "47") return fail();

        unsigned num = 0;
        if (!hexField(data, 0, 2, num) || num == 0) return fail();

        const std::string reg = data.substr(2);
        bool   wide = false;
        char   file = 0;
        size_t nameLen = 0;

        if (reg.size() >= 7 && reg[0] == 'D' &&
            (reg[1] == 'D' || reg[1] == 'R' || reg[1] == 'F')) {
            wide = true;  file = reg[1];  nameLen = 7;       /* DD00000 */
        } else if (reg.size() >= 6 &&
                   (reg[0] == 'D' || reg[0] == 'R' || reg[0] == 'F') &&
                   std::isdigit((unsigned char)reg[1])) {
            wide = false; file = reg[0];  nameLen = 6;       /* D00000  */
        } else {
            return fail();
        }

        const std::string digits = reg.substr(wide ? 2 : 1, 5);
        for (char c : digits)
            if (!std::isdigit((unsigned char)c)) return fail();
        const int addr = std::atoi(digits.c_str());

        const size_t elemChars = wide ? 8 : 4;
        const bool isWrite = (cmd == "47");
        const size_t expected = nameLen + (isWrite ? num * elemChars : 0);
        if (reg.size() != expected) return fail();   /* <-- NUM vs data length */

        if (addr + (int)num > 65535) return std::string("A");   /* illegal address */

        char buf[16];
        if (isWrite) {
            for (unsigned i = 0; i < num; i++) {
                std::string chunk = reg.substr(nameLen + i * elemChars, elemChars);
                unsigned hi = 0, lo = 0;
                if (wide) {
                    if (!hexField(chunk, 0, 4, hi) || !hexField(chunk, 4, 4, lo))
                        return fail();
                    m_reg32[std::make_pair(file, addr + (int)i)] =
                        ((uint32_t)hi << 16) | lo;
                } else {
                    if (!hexField(chunk, 0, 4, lo)) return fail();
                    m_reg16[std::make_pair(file, addr + (int)i)] = (uint16_t)lo;
                }
            }
            return "0";
        }

        std::string out = "0";
        for (unsigned i = 0; i < num; i++) {
            auto key = std::make_pair(file, addr + (int)i);
            if (wide) {
                uint32_t v = m_reg32.count(key) ? m_reg32[key] : 0u;
                std::snprintf(buf, sizeof(buf), "%08X", (unsigned)v);
            } else {
                uint16_t v = m_reg16.count(key) ? m_reg16[key] : (uint16_t)0;
                std::snprintf(buf, sizeof(buf), "%04X", (unsigned)v);
            }
            out += buf;
        }
        return out;
    }

    void process(emu_sock_t conn, const std::string& frame) {
        if (frame.size() < 8) return;
        if (fatek_ascii_verify_frame((const uint8_t*)frame.data(), frame.size()) != 1)
            return;                                   /* bad LRC: stay silent */

        const std::string stn  = frame.substr(1, 2);
        const std::string cmd  = frame.substr(3, 2);
        const std::string data = frame.substr(5, frame.size() - 5 - 3);
        {
            std::lock_guard<std::mutex> lk(m_mtx);
            m_requests.push_back(cmd + ":" + data);
        }

        std::string resp = handle(cmd, data);

        unsigned stnNum = 1;
        hexField(stn, 0, 2, stnNum);
        uint8_t* out = nullptr;
        size_t   outLen = 0;
        if (fatek_ascii_build_query((uint8_t)stnNum, cmd.c_str(), resp.c_str(),
                                    &out, &outLen) == 0) {
            send(conn, (const char*)out, (int)outLen, 0);
            free(out);
        }
    }

    void serve() {
        while (!m_stop) {
            if (!readable(m_listen, 100)) continue;
            emu_sock_t conn = accept(m_listen, NULL, NULL);
            if (conn == EMU_BAD_SOCK) continue;

            std::string rx;
            while (!m_stop) {
                if (!readable(conn, 100)) continue;
                char tmp[512];
                int n = (int)recv(conn, tmp, sizeof(tmp), 0);
                if (n <= 0) break;                    /* client disconnected */
                rx.append(tmp, (size_t)n);

                size_t etx;
                while ((etx = rx.find('\x03')) != std::string::npos) {
                    std::string frame = rx.substr(0, etx + 1);
                    rx.erase(0, etx + 1);
                    size_t stx = frame.find('\x02');
                    if (stx != std::string::npos) process(conn, frame.substr(stx));
                }
            }
            EMU_CLOSE(conn);
        }
    }
};

struct ScopeExit {
    std::function<void()> fn;
    explicit ScopeExit(std::function<void()> f) : fn(std::move(f)) {}
    ~ScopeExit() { if (fn) fn(); }
};


// ----------------------------------------------------------------------------
//  SECTION 6 TESTS: 32-bit registers (DD / DR / DF)
// ----------------------------------------------------------------------------

/* 6a. Pure protocol level: address text, exact frame bytes, error signature. */
static bool ascii_test_32bit_frames(AsciiTestSuite& ts) {
    char buf[16];

    ts.assertEqual("format DD00000 rc", 0,
                   fatek_ascii_format_address(buf, sizeof(buf), 0x4444, 0, 0));
    ts.assertEqualStr("format DD00000", "DD00000", buf);
    fatek_ascii_format_address(buf, sizeof(buf), 0x4444, 2047, 0);
    ts.assertEqualStr("format DD02047", "DD02047", buf);
    fatek_ascii_format_address(buf, sizeof(buf), 0x4452, 4035, 0);
    ts.assertEqualStr("format DR04035", "DR04035", buf);
    fatek_ascii_format_address(buf, sizeof(buf), 0x4446, 4035, 0);
    ts.assertEqualStr("format DF04035", "DF04035", buf);

    /* One 32-bit write element: NUM=01 + DD00000 + 8 hex chars. */
    const std::string wdata = "01DD00000A5A55A5A";
    uint8_t* f = nullptr;
    size_t   len = 0;
    ts.assertEqual("build 32-bit write rc", 0,
                   fatek_ascii_build_query(1, "47", wdata.c_str(), &f, &len));
    ts.assertEqual("32-bit write frame length (STX+STN+CMD+17+LRC+ETX)",
                   (size_t)25, len);
    ts.assertEqual("32-bit write frame LRC valid", 1,
                   fatek_ascii_verify_frame(f, len));
    ts.assertEqualStr("32-bit write frame data field", wdata,
                      std::string((const char*)f + 5, 17));
    free(f);

    /* The PLC's answer to a malformed 32-bit transfer must decode as
     * "Illegal format" - this is the exact signature seen on hardware. */
    uint8_t* r = nullptr;
    size_t   rlen = 0;
    ts.assertEqual("build error response rc", 0,
                   fatek_ascii_build_query(1, "47", "4", &r, &rlen));
    uint8_t stn = 0;
    char cmd[3] = {0};
    char err = '?';
    char* d = nullptr;
    size_t dl = 0;
    ts.assertEqual("parse error response rc", 0,
                   fatek_ascii_parse_response(r, rlen, &stn, cmd, &err, &d, &dl));
    ts.assertEqual("error char is '4'", '4', err);
    ts.assertTrue("error text says Illegal format",
                  std::string(fatek_ascii_error_string(err)).find("Illegal format")
                  != std::string::npos);
    if (d) free(d);
    free(r);
    return true;
}

/* 6b. End to end: real plc_client.c  <->  emulated PLC over loopback TCP. */
static bool ascii_test_32bit_emulated_plc(AsciiTestSuite& ts) {
    FakeFbsPlc plc;
    ts.assertTrue("emulator started", plc.start());

    PlcClient* c = plc_client_create();
    ts.assertTrue("client created", c != nullptr);
    ScopeExit cleanup([&]() {
        if (c) { plc_client_disconnect(c); plc_client_destroy(c); c = nullptr; }
        plc.stop();
    });

#if FATEK_HAS_BOTH_PROTOCOLS
    int rc = plc_client_connect_ethernet(c, "127.0.0.1", plc.port(), 1, 500,
                                         PROTOCOL_ASCII);
#else
    int rc = plc_client_connect_ethernet(c, "127.0.0.1", plc.port(), 1, 500);
#endif
    ts.assertEqual("connect to emulator", 0, rc);

    struct Case { const char* addr; uint32_t value; const char* expectData; };
    const Case cases[] = {
        { "DD0",    0xA5A55A5Au, "01DD00000A5A55A5A" },
        { "DD1",    0x3B9223E3u, "01DD000013B9223E3" },   /* odd address: no alignment on DD */
        { "DD2047", 0x00000001u, "01DD0204700000001" },
        { "DR0",    0xFFFFFFFFu, "01DR00000FFFFFFFF" },
        { "DR1500", 0x80000000u, "01DR0150080000000" },
        { "DR4035", 0x12345678u, "01DR0403512345678" },
        { "DF0",    0xDEADBEEFu, "01DF00000DEADBEEF" },
        { "DF4035", 0x00FF00FFu, "01DF0403500FF00FF" },
    };

    for (const Case& k : cases) {
        std::string tag = k.addr;

        int wrc = plc_client_write_string(c, k.addr, k.value);
        if (wrc != 0)
            throw std::runtime_error("write " + tag + " failed: " +
                                     plc_client_get_last_error_string(c));

        ts.assertTrue(tag + " write frame is NUM=01 + 8 hex",
                      plc.sawRequest(std::string("47:") + k.expectData));

        uint32_t back = 0;
        int rrc = plc_client_read_string(c, k.addr, &back);
        if (rrc != 0)
            throw std::runtime_error("read " + tag + " failed: " +
                                     plc_client_get_last_error_string(c));

        std::ostringstream ss;
        ss << tag << " round-trip: wrote 0x" << std::hex << k.value
           << " read 0x" << back;
        ts.assertTrue(ss.str(), back == k.value);

        char fmt[16];
        uint32_t t; uint16_t a; int bit;
        fatek_ascii_parse_address(k.addr, &t, &a, &bit);
        fatek_ascii_format_address(fmt, sizeof(fmt), t, a, 0);
        ts.assertTrue(tag + " read frame is NUM=01",
                      plc.sawRequest(std::string("46:01") + fmt));
    }

    /* 16-bit registers must be untouched by the 32-bit fix: NUM=01 + 4 hex. */
    ts.assertEqual("write D100", 0, plc_client_write_string(c, "D100", 0x1234));
    ts.assertTrue("D100 write frame", plc.sawRequest("47:01D001001234"));
    uint32_t d100 = 0;
    ts.assertEqual("read D100", 0, plc_client_read_string(c, "D100", &d100));
    ts.assertEqual("D100 value", 0x1234u, d100);

    ts.assertEqual("emulator saw no Illegal-format request",
                   0, plc.illegalFormatCount());
    return true;
}

/* 6c. The senior's alignment rule is enforced by the client and the rejected
 *     call never reaches the wire. DD/DR/DF are exempt (tested above). */
static bool ascii_test_alignment_rule(AsciiTestSuite& ts) {
    FakeFbsPlc plc;
    ts.assertTrue("emulator started", plc.start());

    PlcClient* c = plc_client_create();
    ts.assertTrue("client created", c != nullptr);
    ScopeExit cleanup([&]() {
        if (c) { plc_client_disconnect(c); plc_client_destroy(c); c = nullptr; }
        plc.stop();
    });

#if FATEK_HAS_BOTH_PROTOCOLS
    int rc = plc_client_connect_ethernet(c, "127.0.0.1", plc.port(), 1, 500,
                                         PROTOCOL_ASCII);
#else
    int rc = plc_client_connect_ethernet(c, "127.0.0.1", plc.port(), 1, 500);
#endif
    ts.assertEqual("connect to emulator", 0, rc);

    const size_t before = plc.requests().size();
    uint32_t v = 0;
    ts.assertTrue("WM1 rejected (ASCII stride 8)",
                  plc_client_read_string(c, "WM1", &v) != 0);
    ts.assertTrue("WM9 rejected (ASCII stride 8)",
                  plc_client_write_string(c, "WM9", 1) != 0);
    ts.assertTrue("DWM8 rejected (ASCII stride 16)",
                  plc_client_read_string(c, "DWM8", &v) != 0);
    ts.assertTrue("DWX24 rejected (ASCII stride 16)",
                  plc_client_read_string(c, "DWX24", &v) != 0);
    ts.assertEqual("rejected calls sent nothing to the PLC",
                   before, plc.requests().size());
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

    std::cout << "\n--- SECTION 6: 32-bit registers DD/DR/DF + alignment rule (emulated PLC) ---\n";
    ts.test("32-bit address text + frame bytes",     [&]() { return ascii_test_32bit_frames(ts); });
    ts.test("32-bit DD/DR/DF write/read via client", [&]() { return ascii_test_32bit_emulated_plc(ts); });
    ts.test("Alignment rule (WM/DWM) blocked in client", [&]() { return ascii_test_alignment_rule(ts); });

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
//  PART 2: FULL COVERAGE HARDWARE TEST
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

struct DeviceRange {
    std::string name;
    uint32_t    type;
    uint8_t     dataType;      /* 0 = bit, 1 = 16-bit, 2 = 32-bit */
    bool        writable;
    bool        isReserved;    /* documented as system area (information only) */
    int         startAddr;
    int         endAddr;
    std::string description;
    std::string accessType;
    int         alignment = 1; /* 1, 8, or 16 */
    int         cls = 0;       /* probe class, see above */
};

static std::vector<DeviceRange> FBS_DEVICE_RANGES = {

    /* ================= BIT DEVICES ================= */
    {"X", 0x58, 0, false, false,    0,  255, "Input Contact",                    "READ-ONLY",  1, 2},
    {"Y", 0x59, 0, true,  false,    0,  255, "Output Relay",                     "READ/WRITE", 1, 1},

    {"M", 0x4D, 0, true,  false,    0,  799, "Internal Relay (Non-Retentive)",   "READ/WRITE", 1, 0},
    {"M", 0x4D, 0, true,  false,  800, 1399, "Internal Relay (Retentive)",       "READ/WRITE", 1, 0},
    {"M", 0x4D, 0, true,  false, 1400, 1911, "Internal Relay (Non-Retentive)",   "READ/WRITE", 1, 0},
    // M1912 - M2001  Special Relay: NOT TESTED (PLC special-function area)

    {"S", 0x53, 0, true,  false,    0,  499, "Step Relay (Non-Retentive)",       "UNVERIFIED", 1, 2},
    {"S", 0x53, 0, true,  false,  500,  999, "Step Relay (Retentive)",           "UNVERIFIED", 1, 2},

    {"T", 0x54, 0, true,  false,    0,   49, "Timer 0.01s",                      "UNVERIFIED", 1, 2},
    {"T", 0x54, 0, true,  false,   50,  199, "Timer 0.1s",                       "UNVERIFIED", 1, 2},
    {"T", 0x54, 0, true,  false,  200,  255, "Timer 1s",                         "UNVERIFIED", 1, 2},

    {"C", 0x43, 0, true,  false,    0,  139, "Counter 16-bit (Retentive)",       "UNVERIFIED", 1, 2},
    {"C", 0x43, 0, true,  false,  140,  199, "Counter 16-bit (Non-Retentive)",   "UNVERIFIED", 1, 2},
    {"C", 0x43, 0, true,  false,  200,  239, "Counter 32-bit (Retentive)",       "UNVERIFIED", 1, 2},
    {"C", 0x43, 0, true,  false,  240,  255, "Counter 32-bit (Non-Retentive)",   "UNVERIFIED", 1, 2},

    /* ================= 16-BIT REGISTERS ================= */
    {"D", 0x44, 1, true,  false,    0, 4095, "Data Register (Retentive)",        "READ/WRITE", 1, 0},

    {"R", 0x52, 1, true,  false,    0, 2999, "Data Register (Retentive)",        "READ/WRITE", 1, 0},
    {"R", 0x52, 1, true,  false, 3000, 3839, "Data Register (Non-Retentive)",    "READ/WRITE", 1, 0},
    {"R", 0x52, 1, false, true,  3840, 3903, "Input Register",                   "SYSTEM",     1, 2},
    {"R", 0x52, 1, false, true,  3904, 3967, "Output Register",                  "SYSTEM",     1, 2},
    // R3968 - R4167  Special Register: NOT TESTED
    // R4168 - R4999  Unallocated (not in WinProladder): NOT TESTED
    {"R", 0x52, 1, true,  false, 5000, 8071, "Data Register (Retentive)",        "READ/WRITE", 1, 0},

    {"F", 0x46, 1, true,  false,    0, 8071, "File Register (Retentive)",        "READ/WRITE", 1, 0},

    /* ================= 16-BIT WORD OVERLAYS (alignment = 8) ================= */
    {"WX", 0x5758, 1, false, false,    0,  248, "Word Input",                    "READ-ONLY",  8, 2},
    {"WY", 0x5759, 1, true,  false,    0,  248, "Word Output",                   "READ/WRITE", 8, 1},

    {"WM", 0x574D, 1, true,  false,    0,  799, "Word Internal (Non-Retentive)", "READ/WRITE", 8, 0},
    {"WM", 0x574D, 1, true,  false,  800, 1399, "Word Internal (Retentive)",     "READ/WRITE", 8, 0},
    {"WM", 0x574D, 1, true,  false, 1400, 1911, "Word Internal (Non-Retentive)", "READ/WRITE", 8, 0},
    // WM1912 - WM2001 (word view of Special Relay): NOT TESTED

    {"WS", 0x5753, 1, true,  false,    0,  992, "Word Step",                     "UNVERIFIED", 8, 2},
    {"WT", 0x5754, 1, true,  false,    0,  248, "Word Timer",                    "UNVERIFIED", 8, 2},
    {"WC", 0x5743, 1, true,  false,    0,  248, "Word Counter",                  "UNVERIFIED", 8, 2},

    /* ================= 32-BIT REGISTERS (word addressed: DRn = Rn + R(n+1)) ================= */
    {"DD", 0x4444, 2, true,  false,    0, 4094, "Double Data (D pairs)",         "READ/WRITE", 1, 0},
    {"DF", 0x4446, 2, true,  false,    0, 8070, "Double File (F pairs)",         "READ/WRITE", 1, 0},

    {"DR", 0x4452, 2, true,  false,    0, 2999, "Double Register (Retentive)",    "READ/WRITE", 1, 0},
    {"DR", 0x4452, 2, true,  false, 3000, 3838, "Double Register (Non-Retentive)", "READ/WRITE", 1, 0},
    {"DR", 0x4452, 2, false, true,  3839, 3903, "Double over Input Register",   "SYSTEM", 1, 2},
    {"DR", 0x4452, 2, false, true,  3904, 3966, "Double over Output Register", "SYSTEM", 1, 2},
    // DR3967 - DR4167 (double view of Special Register R3968-4167): NOT TESTED
    // DR4168 - DR4999 (double over unallocated R4168-4999): NOT TESTED
    {"DR", 0x4452, 2, true,  false, 5000, 8070, "Double Register (R5000-R8071)", "READ/WRITE", 1, 0},

    /* ================= 32-BIT OVERLAYS (alignment = 16) ================= */
    {"DWX", 0x445758, 2, false, false,    0,  240, "Double Word Input",          "READ-ONLY",  16, 2},
    {"DWY", 0x445759, 2, true,  false,    0,  240, "Double Word Output",         "READ/WRITE", 16, 1},

    {"DWM", 0x44574D, 2, true,  false,    0,  799, "Double Word Internal (Non-Retentive)", "READ/WRITE", 16, 0},
    {"DWM", 0x44574D, 2, true,  false,  800, 1399, "Double Word Internal (Retentive)",     "READ/WRITE", 16, 0},
    {"DWM", 0x44574D, 2, true,  false, 1400, 1911, "Double Word Internal (Non-Retentive)", "READ/WRITE", 16, 0},
    // DWM1912 - DWM2001 (double-word view of Special Relay): NOT TESTED

    {"DWS", 0x445753, 2, true,  false,    0,  984, "Double Word Step",           "UNVERIFIED", 16, 2},
    {"DWT", 0x445754, 2, true,  false,    0,  240, "Double Word Timer",          "UNVERIFIED", 16, 2},
    {"DWC", 0x445743, 2, true,  false,    0,  240, "Double Word Counter",        "UNVERIFIED", 16, 2},
};


// ----------------------------------------------------------------------------
//  REPORTING
// ----------------------------------------------------------------------------

struct AsciiHwResult {
    std::string deviceType;
    int         address = 0;
    uint32_t    expected = 0;
    uint32_t    actual = 0;
    bool        passed = false;
    bool        skipped = false;
    bool        reserved = false;      /* detected at RUN TIME (read-only/protected/volatile) */
    std::string message;               /* detailed reason                               */
    std::string status;                /* PASS / FAIL / READ-ONLY / PROTECTED / ...     */
    std::string key;                   /* short stable reason, used for grouping        */
    std::string location;              /* memory location the address maps to           */
    std::string rangeLabel;            /* "R3840-3903  Input Register"                  */
    std::string docAccess;             /* what the documentation says                   */
    int         stride = 1;            /* address step (alignment)                      */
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
    std::string sdkVersion = "V1.2.0";
    int connectionType = 3;
    std::string comPort = "COM7";
    int baudRate = 9600;
    std::string ipAddress = "192.168.2.3";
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

    /* "12-18, 24" for sorted addresses that advance by `stride`. */
    static std::string fmtStrideRanges(const std::vector<int>& v, int stride,
                                       int maxRanges = 12) {
        std::ostringstream ss;
        size_t i = 0;
        int shown = 0;
        while (i < v.size()) {
            if (shown == maxRanges) { ss << ", ..."; break; }
            size_t j = i;
            while (j + 1 < v.size() && v[j + 1] == v[j] + stride) j++;
            if (shown++) ss << ", ";
            if (i == j) ss << v[i];
            else        ss << v[i] << "-" << v[j];
            i = j + 1;
        }
        return ss.str();
    }
    
    void writeDetails(std::ostream& os) {
        /* ---------- A) FAILURES ---------- */
        std::map<std::string, std::vector<const AsciiHwResult*>> failed;
        for (const auto& r : results)
            if (r.status == "FAIL") failed[r.deviceType].push_back(&r);

        if (!failed.empty()) {
            os << "\nFAILED ADDRESSES (memory location, expected / actual, reason):\n";
            os << std::string(80, '-') << "\n";
            for (const auto& kv : failed) {
                os << "  " << kv.first << "  (" << kv.second.size() << " total):\n";
                int printed = 0;
                for (const AsciiHwResult* r : kv.second) {
                    if (printed >= 100) break;
                    os << "    " << r->deviceType << r->address
                       << "   location: " << r->location << "\n"
                       << "        expected=0x" << std::hex << std::uppercase
                       << r->expected << "  actual=0x" << r->actual
                       << std::dec << std::nouppercase << "\n"
                       << "        reason: " << r->message << "\n";
                    printed++;
                }
                if ((int)kv.second.size() > printed) {
                    os << "    ... " << (kv.second.size() - printed)
                       << " more failures in " << kv.first << ":\n";
                    std::map<std::string, std::vector<int>> byKey;
                    int stride = 1;
                    for (size_t i = printed; i < kv.second.size(); i++) {
                        byKey[kv.second[i]->key].push_back(kv.second[i]->address);
                        stride = kv.second[i]->stride;
                    }
                    for (auto& g : byKey)
                        os << "      " << g.first << ": "
                           << fmtStrideRanges(g.second, stride) << " ("
                           << g.second.size() << ")\n";
                }
            }
            os << std::string(80, '-') << "\n";
        }

        /* ---------- B) / C) grouped runtime classifications ---------- */
        auto emitGroups = [&](const char* title,
                              const std::vector<std::string>& statuses) {
            /* device -> (status, key) -> addresses */
            std::map<std::string,
                     std::map<std::pair<std::string, std::string>,
                              std::pair<std::vector<int>, int>>> g;
            bool any = false;
            for (const auto& r : results) {
                if (std::find(statuses.begin(), statuses.end(), r.status) == statuses.end())
                    continue;
                auto& slot = g[r.deviceType][{r.status, r.key}];
                slot.first.push_back(r.address);
                slot.second = r.stride;
                any = true;
            }
            if (!any) return;
            os << "\n" << title << "\n" << std::string(80, '-') << "\n";
            for (auto& dev : g) {
                for (auto& grp : dev.second) {
                    auto addrs = grp.second.first;
                    std::sort(addrs.begin(), addrs.end());
                    os << "  " << std::left << std::setw(5) << dev.first
                       << std::setw(18) << grp.first.first
                       << fmtStrideRanges(addrs, grp.second.second)
                       << "  (" << addrs.size() << ")\n"
                       << "         reason: " << grp.first.second << "\n";
                }
            }
            os << std::string(80, '-') << "\n";
        };

        emitGroups("RESERVED / PROTECTED - DETECTED AT RUN TIME "
                   "(the PLC itself refused, ignored or changed the write):",
                   { "READ-ONLY", "PROTECTED", "VOLATILE" });
        emitGroups("ABSENT / NOT ALLOCATED (PLC rejects the address):",
                   { "ABSENT" });

        /* ---------- D) documentation vs. observed ---------- */
        std::vector<std::string> order;
        std::map<std::string, std::map<std::string, int>> cnt;
        std::map<std::string, std::string> doc;
        for (const auto& r : results) {
            if (r.rangeLabel.empty()) continue;
            if (!cnt.count(r.rangeLabel)) order.push_back(r.rangeLabel);
            cnt[r.rangeLabel][r.status]++;
            doc[r.rangeLabel] = r.docAccess;
        }
        bool header = false;
        for (const auto& label : order) {
            const auto& c = cnt[label];
            bool allPass = (c.size() == 1 && c.count("PASS"));
            if (doc[label] == "READ/WRITE" && allPass) continue;
            if (!header) {
                os << "\nDOCUMENTED vs OBSERVED (ranges that are not plain read/write;\n"
                      "READ-OK = readable, write probe was not enabled):\n"
                   << std::string(80, '-') << "\n";
                header = true;
            }
            os << "  " << label << "\n      documented: " << doc[label]
               << "   observed:";
            for (const auto& kv : c) os << "  " << kv.first << "=" << kv.second;
            os << "\n";
        }
        if (header) os << std::string(80, '-') << "\n";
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

        writeDetails(std::cout);
    }

    void writeReport(const std::string& filename) {
        std::ofstream f(filename);
        if (!f.is_open()) return;

        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - startTime).count();
        auto totalSeconds = ms / 1000;
        auto minutes = totalSeconds / 60;
        auto seconds = totalSeconds % 60;

        f << "\n";
        f << "==============================================================================\n";
        f << "  Fatek Communication SDK - ASCII PROTOCOL FULL RANGE TEST REPORT\n";
        f << "==============================================================================\n";
        f << "  PLC Model:    " << plcModel << "\n";
        f << "  SDK Version:  " << sdkVersion << "\n";
        f << "  Protocol:     ASCII (FBs Series)\n";
        f << "==============================================================================\n\n";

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

        writeDetails(f);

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
    std::string ipAddress      = "192.168.2.3";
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
//  WRITE + VERIFY HELPERS
// ----------------------------------------------------------------------------

static bool writeVerify16(MPlc::Client& cli, const std::string& addr,
                          uint16_t value, std::string& lastError) {
    for (int attempt = 0; attempt < 2; attempt++) {
        try {
            cli.writeUInt16(addr, value);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            uint16_t back = cli.readUInt16(addr);
            if (back == value) return true;
            if (attempt == 1) {
                std::ostringstream ss;
                ss << "Value mismatch: wrote 0x" << std::hex << value
                   << " read 0x" << back;
                lastError = ss.str();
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
                ss << "Value mismatch: wrote 0x" << std::hex << value
                   << " read 0x" << back;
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
                std::ostringstream ss;
                ss << "Value mismatch: wrote " << (value ? 1 : 0)
                   << " read " << (back ? 1 : 0);
                lastError = ss.str();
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
        g_cli->connectEthernet(g_cfg.ipAddress, g_cfg.port,
                            g_cfg.stationId, g_cfg.timeoutMs);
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
        g_cli->connectSerial(g_cfg.comPort, g_cfg.baudRate,
                            g_cfg.dataBits, g_cfg.stopBits, g_cfg.parity,
                            g_cfg.stationId, g_cfg.timeoutMs);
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
        g_cli->connectSerial(g_cfg.comPort, g_cfg.baudRate,
                            g_cfg.dataBits, g_cfg.stopBits, g_cfg.parity,
                            g_cfg.stationId, g_cfg.timeoutMs);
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

/* Optional device filter:  --hardware --only DD,DR   (names as in the table).
 * Empty = run everything. Handy for bisecting which sweep disturbs another. */
static std::vector<std::string> g_onlyDevices;

static bool hwDeviceSelected(const DeviceRange& r) {
    if (g_onlyDevices.empty()) return true;
    return std::find(g_onlyDevices.begin(), g_onlyDevices.end(), r.name)
           != g_onlyDevices.end();
}

/* Set by the user prompt: write-probe documented SYSTEM / UNVERIFIED areas? */
static bool g_probeSystemWrites = false;

/* Set by the user prompt: also write the inverted pattern into normal memory,
 * so every bit is proven in both polarities (about 2x slower). */
static bool g_deepNormal = false;

/* First address of the range that satisfies the alignment rule. */
static int hwFirstAligned(const DeviceRange& r) {
    int step = (r.alignment > 0) ? r.alignment : 1;
    int start = r.startAddr;
    if (step > 1 && (start % step) != 0) start = ((start / step) + 1) * step;
    return start;
}

/* The table lists the real last START address of every range. */
static int hwEffectiveEnd(const DeviceRange& r) { return r.endAddr; }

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


// ============================================================================
//  RUNTIME PROBE ENGINE
//
//  Every address is probed on the PLC and classified from what the PLC really
//  does - nothing is skipped because a table says "reserved".
// ============================================================================

enum class PStatus { Pass, Fail, ReadOnly, Protected, Volatile, Absent, NotWriteProbed };

static const char* pstatusName(PStatus s) {
    switch (s) {
        case PStatus::Pass:           return "PASS";
        case PStatus::Fail:           return "FAIL";
        case PStatus::ReadOnly:       return "READ-ONLY";
        case PStatus::Protected:      return "PROTECTED";
        case PStatus::Volatile:       return "VOLATILE";
        case PStatus::Absent:         return "ABSENT";
        case PStatus::NotWriteProbed: return "READ-OK";
    }
    return "?";
}

struct ProbeOutcome {
    PStatus     st       = PStatus::Pass;
    uint32_t    expected = 0;     /* value the PLC was asked to hold            */
    uint32_t    actual   = 0;     /* value the PLC really returned              */
    std::string key;              /* short, stable reason (used for grouping)   */
    std::string reason;           /* detailed reason incl. values / bits        */
    std::string location;         /* memory location                            */
};

static int hwBitsOf(const DeviceRange& r) {
    return r.dataType == 0 ? 1 : (r.dataType == 1 ? 16 : 32);
}
static uint32_t hwMaskOf(int bits) {
    return bits >= 32 ? 0xFFFFFFFFu : ((1u << bits) - 1u);
}

/* Name of the single PLC memory bit that bit `bit` of the test value maps to. */
static std::string hwBitName(const DeviceRange& r, int a, int bit) {
    const std::string& n = r.name;
    if (r.dataType == 0) return n + std::to_string(a);
    if (n == "D" || n == "R" || n == "F")
        return n + std::to_string(a) + ".b" + std::to_string(bit);
    if (n == "DD" || n == "DR" || n == "DF")
        return std::string(1, n[1]) + std::to_string(a + bit / 16)
               + ".b" + std::to_string(bit % 16);
    if (n.size() == 2 && n[0] == 'W')
        return std::string(1, n[1]) + std::to_string(a + bit);
    if (n.size() == 3 && n.compare(0, 2, "DW") == 0)
        return std::string(1, n[2]) + std::to_string(a + bit);
    return n + std::to_string(a) + ".b" + std::to_string(bit);
}

/* Which physical memory the test address covers. */
static std::string hwLocationOf(const DeviceRange& r, int a) {
    const std::string& n = r.name;
    auto S = [](int v) { return std::to_string(v); };
    if (r.dataType == 0) return n + S(a);
    if (n == "D" || n == "R" || n == "F") return n + S(a);
    if (n == "DD" || n == "DR" || n == "DF") {
        std::string b(1, n[1]);
        return b + S(a) + " (low word) + " + b + S(a + 1) + " (high word)";
    }
    if (n.size() == 2 && n[0] == 'W') {
        std::string b(1, n[1]);
        return b + S(a) + ".." + b + S(a + 15) + " (16 bits)";
    }
    if (n.size() == 3 && n.compare(0, 2, "DW") == 0) {
        std::string b(1, n[2]);
        return b + S(a) + ".." + b + S(a + 31) + " (32 bits)";
    }
    return n + S(a);
}

/* "R4019.b0 (wrote 1, read 0), R4019.b4 (wrote 1, read 0)" */
static std::string hwBitList(const DeviceRange& r, int a, uint32_t mask,
                             uint32_t wrote, uint32_t got) {
    std::ostringstream ss;
    int n = 0;
    for (int b = 0; b < 32; b++) {
        if (!((mask >> b) & 1u)) continue;
        if (n == 8) { ss << ", ..."; break; }
        if (n++) ss << ", ";
        ss << hwBitName(r, a, b) << " (wrote " << ((wrote >> b) & 1u)
           << ", read " << ((got >> b) & 1u) << ")";
    }
    return ss.str();
}

static std::string hwHex(uint32_t v, int bits) {
    std::ostringstream ss;
    ss << "0x" << std::uppercase << std::hex
       << std::setw(bits >= 32 ? 8 : (bits >= 16 ? 4 : 1)) << std::setfill('0') << v;
    return ss.str();
}

struct IoResult {
    enum Kind { Ok, Absent, Rejected, Comm } k = Ok;
    uint32_t    v = 0;
    std::string err;
};

/* PLC answered with a protocol error (as opposed to a communication fault). */
/* "Read DR4168 failed: Illegal format" -> "Illegal format" (no address, so that
 * identical reasons for neighbouring addresses can be grouped into ranges). */
static std::string shortErr(const std::string& m) {
    size_t p = m.find("failed: ");
    return (p == std::string::npos) ? m : m.substr(p + 8);
}

static bool isProtocolReject(const std::string& m) {
    return m.find("Illegal")       != std::string::npos ||
           m.find("not supported") != std::string::npos ||
           m.find("Cannot run")    != std::string::npos;
}

static IoResult hwRead(const DeviceRange& r, const std::string& addr) {
    IoResult o;
    for (int attempt = 0; attempt < 2; attempt++) {
        try {
            if      (r.dataType == 0) o.v = g_cli->readBit(addr) ? 1u : 0u;
            else if (r.dataType == 1) o.v = g_cli->readUInt16(addr);
            else                      o.v = g_cli->readUInt32(addr);
            o.k = IoResult::Ok;
            return o;
        } catch (const MPlc::PlcException& e) {
            o.err = e.what();
            if (classify(o.err) == ErrClass::Illegal) { o.k = IoResult::Absent;   return o; }
            if (isProtocolReject(o.err))              { o.k = IoResult::Rejected; return o; }
            o.k = IoResult::Comm;                      /* retry once */
        }
    }
    return o;
}

static IoResult hwWrite(const DeviceRange& r, const std::string& addr, uint32_t v) {
    IoResult o;
    for (int attempt = 0; attempt < 2; attempt++) {
        try {
            if      (r.dataType == 0) g_cli->writeBit(addr, v != 0);
            else if (r.dataType == 1) g_cli->writeUInt16(addr, (uint16_t)v);
            else                      g_cli->writeUInt32(addr, v);
            o.k = IoResult::Ok;
            return o;
        } catch (const MPlc::PlcException& e) {
            o.err = e.what();
            /* A write the PLC refuses (even "Illegal address" on an address it
             * can read) means the location is protected. */
            if (isProtocolReject(o.err)) { o.k = IoResult::Rejected; return o; }
            o.k = IoResult::Comm;                      /* retry once */
        }
    }
    return o;
}

static void hwSettle(int bits) {
    std::this_thread::sleep_for(std::chrono::milliseconds(bits == 1 ? 10 : 15));
}

static uint32_t hwPattern(const DeviceRange& r, int a, int bits) {
    if (bits == 1) return 1u;
    uint32_t x = (uint32_t)a * 2654435761u ^ (uint32_t)r.type ^ 0xA5A55A5Au;
    x ^= x >> 13;  x *= 0x85EBCA6Bu;  x ^= x >> 16;
    const uint32_t mask = hwMaskOf(bits);
    x &= mask;
    if (x == 0)    x = 0x5A5A5A5Au & mask;
    if (x == mask) x ^= 1u;
    return x;
}

/* Reads that fail are classified once, the same way, for every step. */
static bool hwReadStep(const DeviceRange& r, const std::string& addr,
                       const char* step, ProbeOutcome& P, uint32_t& out) {
    IoResult io = hwRead(r, addr);
    if (io.k == IoResult::Ok) { out = io.v; return true; }
    if (io.k == IoResult::Absent) {
        P.st = PStatus::Absent;  P.key = "PLC reports illegal address";
        P.reason = P.key;
    } else if (io.k == IoResult::Rejected) {
        P.st = PStatus::Absent;
        P.key = "PLC rejects reads here (" + shortErr(io.err) + ") - not allocated";
        P.reason = P.key;
    } else {
        P.st = PStatus::Fail;  P.key = std::string("communication error (") + step + ")";
        P.reason = P.key + ": " + io.err;
    }
    return false;
}

static ProbeOutcome hwProbeAddress(const DeviceRange& r, int a) {
    ProbeOutcome P;
    const int      bits = hwBitsOf(r);
    const uint32_t mask = hwMaskOf(bits);
    const std::string addr = r.name + std::to_string(a);
    P.location = hwLocationOf(r, a);

    auto writeFailed = [&](const IoResult& w, const char* step) {
        if (w.k == IoResult::Rejected) {
            P.st = PStatus::Protected;
            P.key = "write rejected by PLC: " + shortErr(w.err);
            P.reason = P.key;
        } else {
            P.st = PStatus::Fail;
            P.key = std::string("communication error (") + step + ")";
            P.reason = P.key + ": " + w.err;
        }
    };

    /* ===================== class 0: normal memory ===================== */
    if (r.cls == 0) {
        const uint32_t p1 = hwPattern(r, a, bits);
        const uint32_t p2 = (~p1) & mask;
        P.expected = p1;

        uint32_t rb = 0;
        for (int attempt = 0; attempt < 2; attempt++) {
            IoResult w = hwWrite(r, addr, p1);
            if (w.k != IoResult::Ok) { writeFailed(w, "write"); return P; }
            hwSettle(bits);
            if (!hwReadStep(r, addr, "read-back", P, rb)) return P;
            P.actual = rb;
            if (rb == p1) {
                if (attempt == 1) P.reason = "passed after 1 retry";
                break;
            }
            if (attempt == 1) goto analyse;
        }

        /* bit devices: also prove the other polarity */
        if (bits == 1) {
            IoResult w = hwWrite(r, addr, 0);
            if (w.k != IoResult::Ok) { writeFailed(w, "write"); return P; }
            hwSettle(bits);
            if (!hwReadStep(r, addr, "read-back", P, rb)) return P;
            if (rb != 0) {
                P.st = PStatus::Fail;  P.actual = rb;  P.expected = 0;
                P.key = "bit stuck at 1";
                P.reason = hwBitName(r, a, 0) + " stuck at 1 (wrote 0, read 1)";
                return P;
            }
        }
        if (bits > 1 && g_deepNormal) {
            IoResult wi = hwWrite(r, addr, p2);
            if (wi.k != IoResult::Ok) { writeFailed(wi, "write (inverted)"); return P; }
            hwSettle(bits);
            if (!hwReadStep(r, addr, "read-back (inverted)", P, rb)) return P;
            if (rb != p2) {
                const uint32_t bad = (rb ^ p2) & mask;
                P.st = PStatus::Fail;  P.actual = rb;  P.expected = p2;
                P.key = "bits did not follow the write";
                P.reason = "wrote " + hwHex(p2, bits) + " read " + hwHex(rb, bits)
                           + "; bits: " + hwBitList(r, a, bad, p2, rb);
                return P;
            }
        }
        P.st = PStatus::Pass;
        return P;

    analyse:
        /* The write did not read back. Find out WHY with a second, inverted
         * write: ignored? only some bits? changing by itself? */
        uint32_t rb1 = P.actual, rb2 = 0, rb3 = 0;
        IoResult w2 = hwWrite(r, addr, p2);
        if (w2.k != IoResult::Ok) { writeFailed(w2, "write (inverted)"); return P; }
        hwSettle(bits);
        if (!hwReadStep(r, addr, "read-back (inverted)", P, rb2)) return P;
        hwSettle(bits);
        if (!hwReadStep(r, addr, "re-read", P, rb3)) return P;

        P.actual = rb1;
        if (rb3 != rb2) {
            P.st = PStatus::Volatile;
            P.key = "value changes by itself (system-updated)";
            P.reason = "reads " + hwHex(rb2, bits) + " then " + hwHex(rb3, bits)
                       + " with no write in between";
            return P;
        }
        if (rb1 == rb2) {
            P.st = PStatus::ReadOnly;
            P.key = "write ignored (value does not change)";
            P.reason = "wrote " + hwHex(p1, bits) + " then " + hwHex(p2, bits)
                       + ", PLC kept returning " + hwHex(rb1, bits);
            return P;
        }
        const uint32_t bad1 = (rb1 ^ p1) & mask;
        const uint32_t bad2 = (rb2 ^ p2) & mask;
        P.st = PStatus::Fail;
        if (bad1) {
            P.key = "bits did not follow the write";
            P.reason = "wrote " + hwHex(p1, bits) + " read " + hwHex(rb1, bits)
                       + "; bits: " + hwBitList(r, a, bad1, p1, rb1);
        } else {
            P.key = "bits did not follow the write";
            P.reason = "wrote " + hwHex(p2, bits) + " read " + hwHex(rb2, bits)
                       + "; bits: " + hwBitList(r, a, bad2, p2, rb2);
        }
        return P;
    }

    /* ============ class 1 / 2: outputs and system areas ============
     * read -> (volatility check) -> flip -> verify -> RESTORE -> verify */
    uint32_t o1 = 0, o2 = 0;
    if (!hwReadStep(r, addr, "read", P, o1)) return P;
    hwSettle(bits);
    if (!hwReadStep(r, addr, "re-read", P, o2)) return P;
    P.actual = o1;
    P.expected = o1;
    if (o2 != o1) {
        P.st = PStatus::Volatile;
        P.key = "value changes by itself (system-updated)";
        P.reason = "reads " + hwHex(o1, bits) + " then " + hwHex(o2, bits)
                   + " with no write in between";
        return P;
    }

    if (r.cls == 2 && !g_probeSystemWrites) {
        P.st = PStatus::NotWriteProbed;
        P.key = "read OK; write probe not enabled";
        P.reason = "reads " + hwHex(o1, bits) + " (write probe disabled by user)";
        return P;
    }

    const uint32_t nv = (~o1) & mask;
    P.expected = nv;
    IoResult w = hwWrite(r, addr, nv);
    if (w.k != IoResult::Ok) { writeFailed(w, "write"); return P; }
    hwSettle(bits);

    uint32_t rb = 0;
    if (!hwReadStep(r, addr, "read-back", P, rb)) {
        hwWrite(r, addr, o1);                   /* best-effort restore */
        return P;
    }
    P.actual = rb;

    if (rb == o1) {                              /* nothing changed */
        P.st = PStatus::ReadOnly;
        P.key = "write ignored (value does not change)";
        P.reason = "wrote " + hwHex(nv, bits) + ", PLC kept returning "
                   + hwHex(o1, bits);
        return P;
    }

    std::string issue;
    if (rb != nv) {
        const uint32_t bad = (rb ^ nv) & mask;
        issue = "wrote " + hwHex(nv, bits) + " read " + hwHex(rb, bits)
                + "; bits: " + hwBitList(r, a, bad, nv, rb);
    }

    /* restore the original value and prove the other polarity */
    IoResult wr = hwWrite(r, addr, o1);
    uint32_t rr = 0;
    if (wr.k != IoResult::Ok) {
        P.st = PStatus::Fail;
        P.key = "RESTORE FAILED";
        P.reason = "could not write original " + hwHex(o1, bits)
                   + " back: " + wr.err + "  (location left at "
                   + hwHex(rb, bits) + ")";
        return P;
    }
    hwSettle(bits);
    IoResult rrio = hwRead(r, addr);
    if (rrio.k == IoResult::Ok) rr = rrio.v;
    if (rrio.k != IoResult::Ok || rr != o1) {
        const uint32_t bad = ((rrio.k == IoResult::Ok ? rr : ~o1) ^ o1) & mask;
        if (!issue.empty()) issue += "; ";
        issue += "restoring " + hwHex(o1, bits) + " read "
                 + (rrio.k == IoResult::Ok ? hwHex(rr, bits) : std::string("<error>"))
                 + "; bits: " + hwBitList(r, a, bad, o1, rr);
    }

    if (!issue.empty()) {
        P.st = PStatus::Fail;
        P.key = "bits did not follow the write";
        P.reason = issue;
        return P;
    }
    P.st = PStatus::Pass;
    P.key = "writable";
    P.reason = "flip verified, original " + hwHex(o1, bits) + " restored";
    return P;
}

static void hwRecordProbe(const DeviceRange& r, int a, const ProbeOutcome& P) {
    AsciiHwResult res;
    res.deviceType = r.name;
    res.address    = a;
    res.expected   = P.expected;
    res.actual     = P.actual;
    res.status     = pstatusName(P.st);
    res.key        = P.key;
    res.location   = P.location;
    res.message    = P.reason;
    res.stride     = (r.alignment > 0) ? r.alignment : 1;
    res.docAccess  = r.accessType;
    res.rangeLabel = r.name + std::to_string(r.startAddr) + "-"
                     + std::to_string(r.endAddr) + "  " + r.description;
    res.passed   = (P.st == PStatus::Pass || P.st == PStatus::NotWriteProbed);
    res.reserved = (P.st == PStatus::ReadOnly || P.st == PStatus::Protected ||
                    P.st == PStatus::Volatile);
    res.skipped  = (P.st == PStatus::Absent);
    g_rep.add(res);

    if (!g_cfg.verbose) return;
    const int bits = hwBitsOf(r);
    std::cout << "    " << r.name << a << " = ";
    switch (P.st) {
        case PStatus::Pass:
            std::cout << hwHex(P.actual, bits) << " RW OK";
            if (!P.reason.empty()) std::cout << "  (" << P.reason << ")";
            break;
        case PStatus::NotWriteProbed:
            std::cout << hwHex(P.actual, bits) << " READ OK  (read-only probe, write probe off)";
            break;
        case PStatus::Absent:
            std::cout << "ABSENT (illegal address)";
            break;
        case PStatus::Fail:
            std::cout << "FAIL: " << P.reason << "  [" << P.location << "]";
            break;
        default:
            std::cout << "RESERVED/" << pstatusName(P.st) << ": " << P.key
                      << "  [" << P.location << "]";
            break;
    }
    std::cout << "\n";
}

static void hwProbeRange(const DeviceRange& r) {
    static const char* clsName[] = { "normal", "output (restore)", "system (opt-in write probe)" };
    hwHeader("RANGE: " + r.name + std::to_string(r.startAddr) + ".."
             + r.name + std::to_string(r.endAddr)
             + "  [documented: " + r.accessType + "]  " + r.description
             + "  {" + clsName[r.cls < 3 ? r.cls : 0] + "}");

    const int step = (r.alignment > 0) ? r.alignment : 1;
    const int start = hwFirstAligned(r);
    const int endA = hwEffectiveEnd(r);
    const int totalItems = (start > endA) ? 0 : ((endA - start) / step + 1);
    if (totalItems == 0) {
        std::cout << "  No aligned addresses in range. Skipping.\n";
        return;
    }
    const int progressEvery = std::max(1, totalItems / 20);
    auto t0 = std::chrono::steady_clock::now();

    int cPass = 0, cFail = 0, cRes = 0, cAbs = 0, cNp = 0, processed = 0;
    for (int a = start; a <= endA; a += step) {
        if (!g_connected || !g_cli) return;

        ProbeOutcome P;
        try {
            P = hwProbeAddress(r, a);
        } catch (const std::exception& e) {
            P.st = PStatus::Fail;  P.key = "unexpected exception";
            P.reason = e.what();   P.location = hwLocationOf(r, a);
        }
        hwRecordProbe(r, a, P);

        switch (P.st) {
            case PStatus::Pass:           cPass++; break;
            case PStatus::Fail:           cFail++; break;
            case PStatus::Absent:         cAbs++;  break;
            case PStatus::NotWriteProbed: cNp++;   cPass++; break;
            default:                      cRes++;  break;
        }

        processed++;
        if (progressEvery > 0 && processed % progressEvery == 0) {
            std::cout << "\r    progress " << (processed * 100 / totalItems)
                      << "%  pass=" << cPass << "  fail=" << cFail
                      << "  reserved=" << cRes << "  absent=" << cAbs
                      << "  (read-only=" << cNp << ")"
                      << progressTail(t0, processed, totalItems)
                      << "      " << std::flush;
        }
    }
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - t0).count();
    std::cout << "\r    done. pass=" << cPass << "  fail=" << cFail
              << "  reserved=" << cRes << "  absent=" << cAbs
              << "  (read-only=" << cNp << " of pass)  in " << ms << " ms" << std::endl;
}


// ----------------------------------------------------------------------------
//  HARDWARE PRE-FLIGHT: 32-bit registers (DD / DR / DF)
//
//  Runs ONCE before the long range sweep. A broken 32-bit path used to burn
//  ~1 hour of "Illegal format" / "read 0x0" failures before anyone noticed.
//  Part 1 (pass/fail): write/read round-trip on DD10, DR10, DF10.
//  Part 2 (info only): shows how DDn overlays the 16-bit D registers
//                      (word mapping and word order) on THIS PLC.
// ----------------------------------------------------------------------------
static bool hwPreflight32() {
    std::cout << "\n" << std::string(78, '-') << "\n"
              << "  PRE-FLIGHT: 32-bit registers (DD / DR / DF)\n"
              << std::string(78, '-') << std::endl;

    bool ok = true;
    const char* names[] = { "DD10", "DR10", "DF10" };
    for (const char* name : names) {
        try {
            const uint32_t pattern  = 0xA5A55A5Au;
            const uint32_t original = g_cli->readUInt32(name);
            g_cli->writeUInt32(name, pattern);
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
            const uint32_t back = g_cli->readUInt32(name);
            g_cli->writeUInt32(name, original);       /* restore */

            std::ostringstream ss;
            ss << "    " << name << ": wrote 0x" << std::hex << pattern
               << " read 0x" << back << std::dec;
            if (back == pattern) {
                std::cout << ss.str() << "  PASS\n";
            } else {
                std::cout << ss.str() << "  FAIL\n";
                ok = false;
            }
        } catch (const std::exception& e) {
            std::cout << "    " << name << ": FAIL (" << e.what() << ")\n";
            ok = false;
        }
    }

    /* Part 2: informational overlay probe on D50.. and D100.. */
    try {
        const char* w[6] = { "D50", "D51", "D52", "D53", "D100", "D101" };
        const uint16_t pat[6] = { 0x1111, 0x2222, 0x3333, 0x4444, 0x5555, 0x6666 };
        uint16_t saved[6];
        for (int i = 0; i < 6; i++) saved[i] = g_cli->readUInt16(w[i]);
        for (int i = 0; i < 6; i++) g_cli->writeUInt16(w[i], pat[i]);
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
        const uint32_t dd = g_cli->readUInt32("DD50");
        for (int i = 0; i < 6; i++) g_cli->writeUInt16(w[i], saved[i]);   /* restore */

        std::cout << "    Overlay probe: D50=1111 D51=2222 D100=5555 D101=6666 -> DD50 = 0x"
                  << std::hex << std::uppercase << dd << std::dec << std::nouppercase << "\n      => ";
        if      (dd == 0x22221111u) std::cout << "DDn = D(n) low word + D(n+1) high word (word-addressed)\n";
        else if (dd == 0x11112222u) std::cout << "DDn = D(n),D(n+1) but HIGH word first on the wire/storage\n";
        else if (dd == 0x66665555u) std::cout << "DDn = D(2n) low word + D(2n+1) high word (pair-addressed)\n";
        else if (dd == 0x55556666u) std::cout << "DDn = D(2n),D(2n+1) with HIGH word first\n";
        else                        std::cout << "unrecognised mapping - report this value\n";
    } catch (const std::exception& e) {
        std::cout << "    Overlay probe skipped: " << e.what() << "\n";
    }

    std::cout << (ok ? "  Pre-flight PASSED\n" : "  Pre-flight FAILED\n")
              << std::string(78, '-') << std::endl;
    return ok;
}

static void hwRunAllRangeTests() {
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "  STARTING ASCII FULL RANGE TESTS" << std::endl;
    std::cout << "  PLC: FBs-40MAT2-AC    Protocol: ASCII" << std::endl;
    std::cout << "  Alignment-aware: WM/WX/WY step=8, DWM/DWX/DWY step=16" << std::endl;
    std::cout << "  Ranges from WinProladder - WHOLE address space, runtime classification" << std::endl;
    std::cout << std::string(80, '=') << std::endl;

    int total = 0, totalProbe = 0;
    for (auto& r : FBS_DEVICE_RANGES) {
        if (!hwDeviceSelected(r)) continue;
        int step = (r.alignment > 0) ? r.alignment : 1;
        int start = hwFirstAligned(r);
        const int endA = hwEffectiveEnd(r);
        if (start > endA) continue;
        int n = (endA - start) / step + 1;
        total += n;
        if (r.cls != 0) totalProbe += n;
    }
    std::cout << "\nTotal addresses to test: " << total
              << "   (of which " << totalProbe
              << " are output/system areas probed with save+restore)\n";
    {
        /* rough: ~0.33 s per normal address, ~0.9 s per probe-class address */
        long long secs = (long long)((total - totalProbe) * 0.33 + totalProbe * 0.9);
        std::cout << "Estimated runtime: ~" << (secs / 60) << " min at 9600 baud\n";
    }
    std::cout << "Whole address space is tested - nothing is skipped as 'reserved'\n"
                 "(except the Special Relay / Special Register areas, which are excluded).\n"
                 "Every address is classified from what the PLC really does:\n"
                 "  PASS / READ-ONLY / PROTECTED / VOLATILE / ABSENT / FAIL\n";

    std::cout << "\nPress Enter to start, or Ctrl+C to cancel..." << std::flush;
    std::cin.get();

    bool run32 = true;
    std::string lastGroup32;
    if (!hwPreflight32()) {
        std::cout << "\n  *** 32-bit pre-flight FAILED - the DD/DR/DF sweep would fail on every address.\n"
                     "      Run the 32-bit ranges anyway? (y/N): " << std::flush;
        std::string ans;
        std::getline(std::cin, ans);
        if (ans.empty()) std::getline(std::cin, ans);   /* swallow leftover newline */
        run32 = (!ans.empty() && (ans[0] == 'y' || ans[0] == 'Y'));
    }

    std::cout << "\n  System / status areas (X, S, T, C, R3840-3967 input/output registers,\n"
                 "  R4168-4999 and their word / double-word overlays) can be WRITE-probed to\n"
                 "  find out whether they are really reserved. Each address is read, inverted,\n"
                 "  verified and then RESTORED to its original value.\n"
                 "  Special Relay (M1912-2001) and Special Register (R3968-4167) are NOT tested.\n"
                 "  RISK: writing system areas can change PLC behaviour.\n"
                 "  Write-probe the system areas? (y/N): " << std::flush;
    {
        std::string ans;
        std::getline(std::cin, ans);
        g_probeSystemWrites = (!ans.empty() && (ans[0] == 'y' || ans[0] == 'Y'));
        std::cout << "  System-area write probe: "
                  << (g_probeSystemWrites ? "ENABLED" : "disabled (read-only probe)") << "\n";
    }
    std::cout << "\n  Deep test of normal memory? Writes the inverted pattern too, so every bit\n"
                 "  is proven in BOTH polarities (finds stuck bits; about 2x slower).\n"
                 "  Deep test? (y/N): " << std::flush;
    {
        std::string ans;
        std::getline(std::cin, ans);
        g_deepNormal = (!ans.empty() && (ans[0] == 'y' || ans[0] == 'Y'));
        std::cout << "  Deep test: " << (g_deepNormal ? "ENABLED" : "disabled") << "\n";
    }

    for (auto& r : FBS_DEVICE_RANGES) {
        if (!g_connected || !g_cli) {
            std::cout << "\nConnection lost. Stopping tests.\n";
            break;
        }
        if (!hwDeviceSelected(r)) continue;

        /* Re-run the 32-bit health check when a new DD/DR/DF group starts.
         * If the first pre-flight passed but this one fails, the sweep that ran
         * in between changed the PLC state - that is the bisect point. */
        if (run32 && (r.name == "DD" || r.name == "DR" || r.name == "DF") &&
            r.name != lastGroup32) {
            std::cout << "\n  [re-check before " << r.name << " sweep]";
            if (!hwPreflight32())
                std::cout << "  *** 32-bit path is NOT healthy at this point of the run ***\n";
            lastGroup32 = r.name;
        }
        if (!run32 && r.dataType >= 2) {
            std::cout << "  Skipping " << r.name << " " << r.startAddr << ".." << r.endAddr
                      << " (32-bit pre-flight failed)\n";
            continue;
        }
        try {
            hwProbeRange(r);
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
    std::cout << "  M-PLC SDK - ASCII PROTOCOL FULL COVERAGE TEST v1.4\n";
    std::cout << "==============================================================================\n";
    std::cout << "  1. Core ASCII SDK Self-Test  (no hardware required)\n";
    std::cout << "  2. Full Coverage Hardware Test (FBs PLC required, alignment-aware)\n";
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

    std::string reportFile = "ascii_test_report_" + g_rep.plcModel + "_" + std::to_string(std::time(nullptr)) + ".txt";
    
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
    g_rep.writeReport(fullReportPath.string());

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
            for (int i = 2; i + 1 < argc; i++) {
                if (std::string(argv[i]) == "--only") {
                    std::stringstream list(argv[i + 1]);
                    std::string item;
                    while (std::getline(list, item, ','))
                        if (!item.empty()) g_onlyDevices.push_back(item);
                }
            }
            runAsciiHardwareTest();
            return 0;
        }
        if (arg == "--help") {
            std::cout << "\nUsage: ascii_full_coverage_test [OPTIONS]\n";
            std::cout << "  --core, -c       Run core ASCII SDK self-tests\n";
            std::cout << "  --hardware, -h   Run full coverage hardware test\n";
            std::cout << "      --only A,B   restrict to devices, e.g. --hardware --only D,DD,DR\n";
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