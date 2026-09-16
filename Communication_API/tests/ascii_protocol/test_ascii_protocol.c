#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fatek_ascii_protocol.h"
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

/* Build a helper: build a query, then re-verify LRC from the frame. */
static void test_build_with_data(void) {
    TEST("build query: stn=1, cmd=46, data=\"01D00000\"");
    uint8_t* frame = NULL;
    size_t   len = 0;

    int rc = fatek_ascii_build_query(1, "46", "01D00000", &frame, &len);
    if (rc != 0) { FAIL("build returned non-zero"); return; }

    /* Expected: STX(1)+STN(2)+CMD(2)+DATA(8)+LRC(2)+ETX(1) = 16 */
    if (len != 16) {
        char m[64]; sprintf(m, "expected 16 bytes, got %zu", len);
        free(frame); FAIL(m); return;
    }
    if (frame[0] != 0x02)                     { free(frame); FAIL("no STX");  return; }
    if (frame[1] != '0' || frame[2] != '1')   { free(frame); FAIL("bad STN"); return; }
    if (frame[3] != '4' || frame[4] != '6')   { free(frame); FAIL("bad CMD"); return; }
    if (memcmp(frame + 5, "01D00000", 8) != 0){ free(frame); FAIL("bad DATA");return; }
    if (frame[15] != 0x03)                    { free(frame); FAIL("no ETX");  return; }

    int v = fatek_lrc_verify(frame, len);
    if (v != 1) { free(frame); FAIL("LRC verify failed"); return; }

    free(frame);
    PASS();
}

static void test_build_no_data(void) {
    TEST("build query: stn=1, cmd=40, no data");
    uint8_t* frame = NULL;
    size_t   len = 0;

    int rc = fatek_ascii_build_query(1, "40", NULL, &frame, &len);
    if (rc != 0) { FAIL("build returned non-zero"); return; }

    if (len != 8) {
        char m[64]; sprintf(m, "expected 8 bytes, got %zu", len);
        free(frame); FAIL(m); return;
    }
    if (frame[0] != 0x02) { free(frame); FAIL("no STX"); return; }
    if (frame[7] != 0x03) { free(frame); FAIL("no ETX"); return; }

    /* Verify this matches Appendix 1 CMD40 reference frame exactly */
    static const uint8_t expected[] = { 0x02, 0x30, 0x31, 0x34, 0x30, 0x43, 0x37, 0x03 };
    if (memcmp(frame, expected, 8) != 0) {
        free(frame); FAIL("byte-for-byte mismatch with Appendix 1"); return;
    }

    free(frame);
    PASS();
}

static void test_build_bad_command(void) {
    TEST("build rejects bad command 'ZZ'");
    uint8_t* frame = NULL;
    size_t   len = 0;
    int rc = fatek_ascii_build_query(1, "ZZ", NULL, &frame, &len);
    if (rc == 0) { free(frame); FAIL("expected failure"); return; }
    PASS();
}

static void test_build_bad_station(void) {
    uint8_t* frame = NULL;
    size_t   len = 0;

    TEST("build rejects station ID 0");
    frame = NULL; len = 0;
    int rc = fatek_ascii_build_query(0, "40", NULL, &frame, &len);
    if (rc == 0) {
        free(frame);
        FAIL("expected failure for stn=0");
    } else {
        PASS();
    }

    TEST("build rejects station ID 255");
    frame = NULL; len = 0;
    rc = fatek_ascii_build_query(255, "40", NULL, &frame, &len);
    if (rc == 0) {
        free(frame);
        FAIL("expected failure for stn=255");
    } else {
        PASS();
    }
}

static void test_parse_response(void) {
    TEST("parse response: stn=1, cmd=46, err=0, data=\"10A5\"");

    /* Build a valid response frame.
     * Layout: STX STN(2) CMD(2) ERR(1) DATA LRC(2) ETX */
    uint8_t body[] = { 0x02, '0','1','4','6','0','1','0','A','5' };
    uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
    char lrcStr[3]; sprintf(lrcStr, "%02X", lrc);

    uint8_t frame[32];
    size_t pos = 0;
    memcpy(frame, body, sizeof(body));
    pos = sizeof(body);
    frame[pos++] = (uint8_t)lrcStr[0];
    frame[pos++] = (uint8_t)lrcStr[1];
    frame[pos++] = 0x03;
    size_t frameLen = pos;

    uint8_t stn = 0;
    char cmd[3] = {0};
    char err = '?';
    char* data = NULL;
    size_t dataLen = 0;

    int rc = fatek_ascii_parse_response(frame, frameLen,
                                        &stn, cmd, &err, &data, &dataLen);
    if (rc != 0)  { if (data) free(data); FAIL("parse returned non-zero"); return; }
    if (stn != 1) { if (data) free(data); FAIL("bad station"); return; }
    if (strcmp(cmd, "46") != 0) { if (data) free(data); FAIL("bad cmd"); return; }
    if (err != '0')             { if (data) free(data); FAIL("bad err"); return; }
    if (!data || dataLen != 4 || memcmp(data, "10A5", 4) != 0) {
        if (data) free(data); FAIL("bad data"); return;
    }
    free(data);
    PASS();
}

static void test_parse_error_response(void) {
    TEST("parse error response: err='A' (illegal address)");

    uint8_t body[] = { 0x02, '0','1','4','6','A' };
    uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
    char lrcStr[3]; sprintf(lrcStr, "%02X", lrc);

    uint8_t frame[16];
    size_t pos = 0;
    memcpy(frame, body, sizeof(body));
    pos = sizeof(body);
    frame[pos++] = (uint8_t)lrcStr[0];
    frame[pos++] = (uint8_t)lrcStr[1];
    frame[pos++] = 0x03;

    uint8_t stn = 0;
    char cmd[3] = {0};
    char err = '?';
    char* data = NULL;
    size_t dataLen = 0;

    int rc = fatek_ascii_parse_response(frame, pos,
                                        &stn, cmd, &err, &data, &dataLen);
    if (rc != 0)  { FAIL("parse failed"); return; }
    if (err != 'A') { FAIL("wrong err code"); return; }
    if (data != NULL) { free(data); FAIL("data should be NULL"); return; }
    PASS();
}

static void test_parse_corrupted(void) {
    TEST("reject corrupted frame (bad LRC)");
    /* Frame with clearly wrong LRC "FF" */
    uint8_t frame[] = { 0x02, '0','1','4','0','0','0','F','F', 0x03 };
    uint8_t stn; char cmd[3]; char err; char* data = NULL; size_t dl = 0;
    int rc = fatek_ascii_parse_response(frame, sizeof(frame),
                                        &stn, cmd, &err, &data, &dl);
    if (rc == 0) { if (data) free(data); FAIL("expected failure"); return; }
    PASS();
}

static void test_parse_too_short(void) {
    TEST("reject too-short frame");
    uint8_t frame[] = { 0x02, '0','1', 0x03 };
    uint8_t stn; char cmd[3]; char err; char* data = NULL; size_t dl = 0;
    int rc = fatek_ascii_parse_response(frame, sizeof(frame),
                                        &stn, cmd, &err, &data, &dl);
    if (rc == 0) { if (data) free(data); FAIL("expected failure"); return; }
    PASS();
}

static void test_verify_frame(void) {
    TEST("fatek_ascii_verify_frame on valid frame");
    uint8_t* frame = NULL;
    size_t len = 0;
    if (fatek_ascii_build_query(1, "46", "01D00000", &frame, &len) != 0) {
        FAIL("build failed"); return;
    }
    int v = fatek_ascii_verify_frame(frame, len);
    if (v != 1) { free(frame); FAIL("expected 1"); return; }

    /* Corrupt one byte in the data area */
    frame[5] ^= 0x01;
    v = fatek_ascii_verify_frame(frame, len);
    if (v == 1) { free(frame); FAIL("should reject corrupted"); return; }
    free(frame);
    PASS();
}

static void test_station_roundtrip(void) {
    TEST("station ID format/parse roundtrip");
    for (int s = 1; s <= 254; s += 17) {
        char buf[3];
        if (fatek_ascii_format_station((uint8_t)s, buf) != 0) {
            FAIL("format failed"); return;
        }
        uint8_t back = 0;
        if (fatek_ascii_parse_station(buf, &back) != 0) {
            FAIL("parse failed"); return;
        }
        if (back != (uint8_t)s) { FAIL("mismatch"); return; }
    }
    PASS();
}

/* --------------------------------------------------------------------- */
int main(void) {
    printf("==========================================================\n");
    printf("  test_ascii_protocol - ASCII Frame Unit Tests\n");
    printf("==========================================================\n");

    test_build_with_data();
    test_build_no_data();
    test_build_bad_command();
    test_build_bad_station();
    test_parse_response();
    test_parse_error_response();
    test_parse_corrupted();
    test_parse_too_short();
    test_verify_frame();
    test_station_roundtrip();

    printf("----------------------------------------------------------\n");
    printf("  Result: %d/%d tests passed\n", g_testsPassed, g_testsRun);
    printf("==========================================================\n");

    return (g_testsPassed == g_testsRun) ? 0 : 1;
}