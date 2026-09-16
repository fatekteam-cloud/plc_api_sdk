/*
 * Unit tests for ASCII address parser.
 *
 * Run: test_ascii_address_parser.exe
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fatek_ascii_address_parser.h"

static int g_testsRun    = 0;
static int g_testsPassed = 0;

#define TEST(name) do {                              \
    g_testsRun++;                                    \
    printf("  [%02d] %-55s ... ", g_testsRun, name); \
    fflush(stdout);                                  \
} while (0)

#define PASS() do { g_testsPassed++; printf("PASS\n"); } while (0)
#define FAIL(msg) do { printf("FAIL: %s\n", msg); } while (0)

/* --------------------------------------------------------------------- */
static void check_parse(const char* addr, uint32_t expType,
                        uint16_t expAddr, int expIsBit, const char* label) {
    TEST(label);
    uint32_t t = 0;
    uint16_t a = 0;
    int b = 0;
    int rc = fatek_ascii_parse_address(addr, &t, &a, &b);
    if (rc != 0)                     { FAIL("parse returned non-zero"); return; }
    if (t != expType)                { FAIL("device type mismatch");   return; }
    if (a != expAddr)                { FAIL("address mismatch");       return; }
    if (b != expIsBit)               { FAIL("isBit mismatch");         return; }
    PASS();
}

static void check_parse_fail(const char* addr, const char* label) {
    TEST(label);
    uint32_t t; uint16_t a; int b;
    int rc = fatek_ascii_parse_address(addr, &t, &a, &b);
    if (rc == 0) { FAIL("expected parse failure"); return; }
    PASS();
}

static void check_roundtrip(uint32_t type, uint16_t addr, int isBit,
                            const char* expected, const char* label) {
    TEST(label);
    char buf[16] = {0};
    int rc = fatek_ascii_format_address(buf, sizeof(buf), type, addr, isBit);
    if (rc != 0)                    { FAIL("format returned non-zero"); return; }
    if (strcmp(buf, expected) != 0) {
        char m[80]; sprintf(m, "got '%s', expected '%s'", buf, expected);
        FAIL(m);
        return;
    }

    /* Parse back and compare */
    uint32_t t2; uint16_t a2; int b2;
    if (fatek_ascii_parse_address(buf, &t2, &a2, &b2) != 0) {
        FAIL("re-parse failed"); return;
    }
    if (t2 != type || a2 != addr || b2 != isBit) {
        FAIL("roundtrip mismatch"); return;
    }
    PASS();
}

/* --------------------------------------------------------------------- */
int main(void) {
    printf("==========================================================\n");
    printf("  test_ascii_address_parser - ASCII Address Unit Tests\n");
    printf("==========================================================\n");

    /* --- Bit devices --- */
    check_parse("X0016",   0x58, 16, 1, "parse X0016");
    check_parse("Y0000",   0x59,  0, 1, "parse Y0000");
    check_parse("M0123",   0x4D, 123, 1, "parse M0123");
    check_parse("S9999",   0x53, 9999, 1, "parse S9999");
    check_parse("T0042",   0x54, 42, 1, "parse T0042");
    check_parse("C0100",   0x43, 100, 1, "parse C0100");

    /* --- 16-bit registers --- */
    check_parse("D00012",  0x44, 12, 0, "parse D00012");
    check_parse("R00000",  0x52,  0, 0, "parse R00000");
    check_parse("F65535",  0x46, 65535, 0, "parse F65535");
    check_parse("WX0008",  0x5758, 8, 0, "parse WX0008");
    check_parse("WY0024",  0x5759, 24, 0, "parse WY0024");
    check_parse("WM0400",  0x574D, 400, 0, "parse WM0400");
    check_parse("WS0100",  0x5753, 100, 0, "parse WS0100");
    check_parse("WT0050",  0x5754, 50, 0, "parse WT0050");
    check_parse("WC0007",  0x5743, 7, 0, "parse WC0007");
    check_parse("RT0001",  0x5254, 1, 0, "parse RT0001");
    check_parse("RC0002",  0x5243, 2, 0, "parse RC0002");

    /* --- 32-bit registers --- */
    check_parse("DD00000", 0x4444, 0, 0, "parse DD00000");
    check_parse("DR00010", 0x4452, 10, 0, "parse DR00010");
    check_parse("DF00020", 0x4446, 20, 0, "parse DF00020");
    check_parse("DWX0000", 0x445758, 0, 0, "parse DWX0000");
    check_parse("DWY0008", 0x445759, 8, 0, "parse DWY0008");
    check_parse("DWM0100", 0x44574D, 100, 0, "parse DWM0100");
    check_parse("DWS0100", 0x445753, 100, 0, "parse DWS0100");
    check_parse("DWT0050", 0x445754, 50, 0, "parse DWT0050");
    check_parse("DWC0010", 0x445743, 10, 0, "parse DWC0010");
    check_parse("DRT0100", 0x445254, 100, 0, "parse DRT0100");
    check_parse("DRC0200", 0x445243, 200, 0, "parse DRC0200");

    /* --- Failures --- */
    check_parse_fail("Z0000",   "reject unknown prefix Z");
    check_parse_fail("D",       "reject bare prefix without digits");
    check_parse_fail("DXX",     "reject non-digit after prefix");
    check_parse_fail("D12X",    "reject trailing non-digit");
    check_parse_fail("D99999",  "reject address > 65535 (D max is 65535)");
    check_parse_fail("X10000",  "reject address > X range");
    check_parse_fail("",        "reject empty string");
    check_parse_fail(NULL,      "reject NULL pointer");

    /* --- Format --- */
    check_roundtrip(0x58,    16, 1, "X0016",   "format X0016");
    check_roundtrip(0x44,    12, 0, "D00012",  "format D00012");
    check_roundtrip(0x5758,   8, 0, "WX0008",  "format WX0008");
    check_roundtrip(0x445758, 0, 0, "DWX0000", "format DWX0000");
    check_roundtrip(0x445254, 100, 0, "DRT0100","format DRT0100");

    /* --- Prefix/width helpers --- */
    TEST("fatek_ascii_get_prefix(0x44, 0) == \"D\"");
    if (strcmp(fatek_ascii_get_prefix(0x44, 0), "D") != 0) {
        FAIL("wrong prefix"); 
    } else {
        PASS();
    }

    TEST("fatek_ascii_get_address_width(0x44, 0) == 5");
    if (fatek_ascii_get_address_width(0x44, 0) != 5) {
        FAIL("wrong width"); 
    } else {
        PASS();
    }

    printf("----------------------------------------------------------\n");
    printf("  Result: %d/%d tests passed\n", g_testsPassed, g_testsRun);
    printf("==========================================================\n");

    return (g_testsPassed == g_testsRun) ? 0 : 1;
}