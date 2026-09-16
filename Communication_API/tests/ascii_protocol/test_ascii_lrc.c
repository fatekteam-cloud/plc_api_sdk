#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fatek_lrc.h"

static int g_testsRun    = 0;
static int g_testsPassed = 0;

#define TEST(name) do {                              \
    g_testsRun++;                                    \
    printf("  [%02d] %-58s ... ", g_testsRun, name); \
    fflush(stdout);                                  \
} while (0)

#define PASS() do { g_testsPassed++; printf("PASS\n"); } while (0)
#define FAIL(msg) do { printf("FAIL: %s\n", msg); } while (0)

/* Reference: FATEK ASCII checksum is a PLAIN 8-bit sum, including STX. */
static uint8_t ref_lrc(const uint8_t* data, size_t len) {
    uint8_t sum = 0;
    for (size_t i = 0; i < len; i++) sum = (uint8_t)(sum + data[i]);
    return sum;
}

/* --------------------------------------------------------------------- */
static void test_lrc_single_byte(void) {
    TEST("LRC of single byte 0x01");
    uint8_t data[] = { 0x01 };
    uint8_t expected = ref_lrc(data, 1);
    uint8_t got = fatek_lrc_calculate_raw(data, 1);
    if (got != expected) {
        char m[64]; sprintf(m, "got 0x%02X, expected 0x%02X", got, expected);
        FAIL(m); return;
    }
    PASS();
}

static void test_lrc_multi_byte(void) {
    TEST("LRC of \"0140\" (Appendix 1 example)");
    /* STX + '0' '1' '4' '0' */
    uint8_t data[] = { 0x02, 0x30, 0x31, 0x34, 0x30 };
    uint8_t expected = ref_lrc(data, 5);
    uint8_t got = fatek_lrc_calculate_raw(data, 5);
    if (got != expected) {
        char m[64]; sprintf(m, "got 0x%02X, expected 0x%02X", got, expected);
        FAIL(m); return;
    }
    PASS();
}

static void test_lrc_known_vector_cmd40(void) {
    TEST("LRC of CMD40 query matches Appendix 1: 0xC7");
    /* Reference frame: 02 30 31 34 30 C7 03 */
    uint8_t data[] = { 0x02, 0x30, 0x31, 0x34, 0x30 };
    uint8_t got = fatek_lrc_calculate_raw(data, 5);
    if (got != 0xC7) {
        char m[64]; sprintf(m, "got 0x%02X, expected 0xC7", got);
        FAIL(m); return;
    }
    PASS();
}

static void test_lrc_known_vector_cmd41_run(void) {
    TEST("LRC of CMD41 RUN matches Appendix 1: 0xF9");
    /* Reference frame: 02 30 31 34 31 31 F9 03 */
    uint8_t data[] = { 0x02, 0x30, 0x31, 0x34, 0x31, 0x31 };
    uint8_t got = fatek_lrc_calculate_raw(data, 6);
    if (got != 0xF9) {
        char m[64]; sprintf(m, "got 0x%02X, expected 0xF9", got);
        FAIL(m); return;
    }
    PASS();
}

static void test_lrc_known_vector_cmd4e(void) {
    TEST("LRC of CMD4E loopback \"ABCDEFG\" matches: 0xB8");
    /* Reference frame: 02 30 31 34 45 41 42 43 44 45 46 47 B8 03 */
    uint8_t data[] = { 0x02, 0x30, 0x31, 0x34, 0x45,
                       0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47 };
    uint8_t got = fatek_lrc_calculate_raw(data, sizeof(data));
    if (got != 0xB8) {
        char m[64]; sprintf(m, "got 0x%02X, expected 0xB8", got);
        FAIL(m); return;
    }
    PASS();
}

static void test_lrc_format(void) {
    TEST("LRC string format (2 uppercase hex chars)");
    uint8_t data[] = { 0x02, 0x30, 0x31, 0x34, 0x30 };
    char lrcStr[3] = {0};
    int rc = fatek_lrc_calculate(data, sizeof(data), lrcStr);
    if (rc != 0) { FAIL("calculate returned non-zero"); return; }
    if (strlen(lrcStr) != 2) { FAIL("string length != 2"); return; }
    for (int i = 0; i < 2; i++) {
        char c = lrcStr[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) {
            FAIL("non-uppercase-hex char in output"); return;
        }
    }
    PASS();
}

static void test_verify_valid_frame(void) {
    TEST("Verify valid CMD40 frame (LRC computed from STX)");
    uint8_t frame[] = { 0x02, '0', '1', '4', '0', 'C', '7', 0x03 };
    int r = fatek_lrc_verify(frame, sizeof(frame));
    if (r != 1) { FAIL("expected 1 (valid)"); return; }
    PASS();
}

static void test_verify_lowercase_lrc(void) {
    TEST("Verify lowercase LRC accepted");
    /* Same frame but LRC "c7" instead of "C7" */
    uint8_t frame[] = { 0x02, '0', '1', '4', '0', 'c', '7', 0x03 };
    int r = fatek_lrc_verify(frame, sizeof(frame));
    if (r != 1) { FAIL("expected 1 (valid)"); return; }
    PASS();
}

static void test_verify_bad_lrc(void) {
    TEST("Reject frame with corrupted LRC");
    uint8_t frame[] = { 0x02, '0', '1', '4', '0', 'F', 'F', 0x03 };
    int r = fatek_lrc_verify(frame, sizeof(frame));
    if (r == 1) { FAIL("expected 0 (invalid)"); return; }
    PASS();
}

static void test_verify_bad_stx(void) {
    TEST("Reject frame with wrong STX");
    uint8_t frame[] = { 0x03, '0', '1', '4', '0', 'C', '7', 0x03 };
    int r = fatek_lrc_verify(frame, sizeof(frame));
    if (r == 1) { FAIL("expected 0 (invalid)"); return; }
    PASS();
}

static void test_verify_bad_etx(void) {
    TEST("Reject frame with wrong ETX");
    uint8_t frame[] = { 0x02, '0', '1', '4', '0', 'C', '7', 0x04 };
    int r = fatek_lrc_verify(frame, sizeof(frame));
    if (r == 1) { FAIL("expected 0 (invalid)"); return; }
    PASS();
}

static void test_null_safety(void) {
    TEST("NULL pointer handling");
    uint8_t d = 0x01;
    char out[4];
    if (fatek_lrc_calculate(NULL, 1, out) != -1) { FAIL("NULL data should return -1"); return; }
    if (fatek_lrc_calculate(&d, 1, NULL) != -1) { FAIL("NULL out should return -1"); return; }
    if (fatek_lrc_verify(NULL, 5) != -1) { FAIL("NULL frame should return -1"); return; }
    if (fatek_lrc_calculate_raw(NULL, 5) != 0) { FAIL("NULL raw should return 0"); return; }
    PASS();
}

static void test_empty_data(void) {
    TEST("Zero-length data returns 0");
    uint8_t got = fatek_lrc_calculate_raw((const uint8_t*)"", 0);
    if (got != 0) { FAIL("expected 0 for empty data"); return; }
    PASS();
}

static void test_stx_included_in_lrc(void) {
    TEST("STX contributes to checksum (FATEK behavior)");
    uint8_t bodyWithStx[]    = { 0x02, 0x30, 0x31, 0x34, 0x30 };
    uint8_t bodyWithoutStx[] = {        0x30, 0x31, 0x34, 0x30 };
    uint8_t a = fatek_lrc_calculate_raw(bodyWithStx, sizeof(bodyWithStx));
    uint8_t b = fatek_lrc_calculate_raw(bodyWithoutStx, sizeof(bodyWithoutStx));
    if (a == b) { FAIL("STX must contribute to checksum"); return; }
    if ((uint8_t)(a - b) != 0x02) {
        FAIL("STX difference should be exactly 0x02"); return;
    }
    PASS();
}

/* --------------------------------------------------------------------- */
int main(void) {
    printf("==========================================================\n");
    printf("  test_ascii_lrc - FATEK ASCII Protocol Checksum Unit Tests\n");
    printf("==========================================================\n");

    test_lrc_single_byte();
    test_lrc_multi_byte();
    test_lrc_known_vector_cmd40();
    test_lrc_known_vector_cmd41_run();
    test_lrc_known_vector_cmd4e();
    test_lrc_format();
    test_verify_valid_frame();
    test_verify_lowercase_lrc();
    test_verify_bad_lrc();
    test_verify_bad_stx();
    test_verify_bad_etx();
    test_null_safety();
    test_empty_data();
    test_stx_included_in_lrc();

    printf("----------------------------------------------------------\n");
    printf("  Result: %d/%d tests passed\n", g_testsPassed, g_testsRun);
    printf("==========================================================\n");

    return (g_testsPassed == g_testsRun) ? 0 : 1;
}