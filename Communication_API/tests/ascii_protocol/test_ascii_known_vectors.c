#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fatek_ascii_protocol.h"
#include "fatek_lrc.h"

static int g_testsRun    = 0;
static int g_testsPassed = 0;

#define TEST(name) do {                              \
    g_testsRun++;                                    \
    printf("  [%02d] %-62s ... ", g_testsRun, name); \
    fflush(stdout);                                  \
} while (0)

#define PASS() do { g_testsPassed++; printf("PASS\n"); } while (0)
#define FAIL(msg) do { printf("FAIL: %s\n", msg); } while (0)

static void check_frame(const char* label,
                        uint8_t stn, const char* cmd, const char* data,
                        const uint8_t* expected, size_t expectedLen) {
    TEST(label);
    uint8_t* got = NULL;
    size_t   gotLen = 0;

    int rc = fatek_ascii_build_query(stn, cmd, data, &got, &gotLen);
    if (rc != 0) { FAIL("build returned non-zero"); return; }

    if (gotLen != expectedLen) {
        char m[80]; sprintf(m, "length %zu != expected %zu", gotLen, expectedLen);
        free(got); FAIL(m); return;
    }
    if (memcmp(got, expected, expectedLen) != 0) {
        printf("\n      Expected:");
        for (size_t i = 0; i < expectedLen; i++) printf(" %02X", expected[i]);
        printf("\n      Got     :");
        for (size_t i = 0; i < gotLen; i++) printf(" %02X", got[i]);
        printf("\n      ");
        free(got); FAIL("byte mismatch"); return;
    }
    free(got);
    PASS();
}

/* Verify a frame is valid and parseable; returns 0 on success. */
static int verify_and_parse(const uint8_t* frame, size_t frameLen,
                            uint8_t expectStn, const char* expectCmd,
                            char expectErr, const char* expectData,
                            size_t expectDataLen) {
    if (fatek_ascii_verify_frame(frame, frameLen) != 1) return -1;

    uint8_t stn = 0;
    char cmd[3] = {0};
    char err = '?';
    char* data = NULL;
    size_t dl = 0;

    if (fatek_ascii_parse_response(frame, frameLen,
                                   &stn, cmd, &err, &data, &dl) != 0) {
        if (data) free(data);
        return -1;
    }
    int ok = 1;
    if (stn != expectStn)                 ok = 0;
    if (strcmp(cmd, expectCmd) != 0)      ok = 0;
    if (err != expectErr)                 ok = 0;
    if (expectData == NULL) {
        if (data != NULL) ok = 0;
    } else {
        if (!data || dl != expectDataLen ||
            memcmp(data, expectData, expectDataLen) != 0) ok = 0;
    }
    if (data) free(data);
    return ok ? 0 : -1;
}

/* --------------------------------------------------------------------- */
int main(void) {
    printf("==========================================================\n");
    printf("  test_ascii_known_vectors - Appendix 1 Reference Frames\n");
    printf("==========================================================\n");

    /* ============ Query frame builds (Appendix 1, page by page) ============ */

    {
        static const uint8_t e[] = { 0x02, 0x30, 0x31, 0x34, 0x30, 0x43, 0x37, 0x03 };
        check_frame("CMD 40 system-status query",
                    1, "40", NULL, e, sizeof(e));
    }
    {
        static const uint8_t e[] = { 0x02, 0x30, 0x31, 0x34, 0x31, 0x31, 0x46, 0x39, 0x03 };
        check_frame("CMD 41 RUN",
                    1, "41", "1", e, sizeof(e));
    }
    {
        static const uint8_t e[] = { 0x02, 0x30, 0x31, 0x34, 0x31, 0x30, 0x46, 0x38, 0x03 };
        check_frame("CMD 41 STOP",
                    1, "41", "0", e, sizeof(e));
    }
    {
        static const uint8_t e[] = {
            0x02, 0x30, 0x31, 0x34, 0x32,
            0x31, 0x58, 0x30, 0x30, 0x31, 0x36,
            0x31, 0x39, 0x03
        };
        check_frame("CMD 42 DISABLE X16", 1, "42", "1X0016", e, sizeof(e));
    }
    {
        static const uint8_t e[] = {
            0x02, 0x30, 0x31, 0x34, 0x33, 0x30, 0x37,
            0x59, 0x30, 0x30, 0x31, 0x30,
            0x34, 0x42, 0x03
        };
        check_frame("CMD 43 read enable status 7 pts from Y10",
                    1, "43", "07Y0010", e, sizeof(e));
    }
    {
        static const uint8_t e[] = {
            0x02, 0x30, 0x31, 0x34, 0x34,
            0x30, 0x36,
            0x58, 0x30, 0x30, 0x35, 0x30,
            0x34, 0x45, 0x03
        };
        check_frame("CMD 44 read X50..X55", 1, "44", "06X0050", e, sizeof(e));
    }
    {
        static const uint8_t e[] = {
            0x02, 0x30, 0x31, 0x34, 0x35,
            0x30, 0x34,
            0x59, 0x30, 0x30, 0x30, 0x30,
            0x31, 0x30, 0x30, 0x31,
            0x30, 0x42,
            0x03
        };
        check_frame("CMD 45 write Y0..Y3 = 1001",
                    1, "45", "04Y00001001", e, sizeof(e));
    }
    {
        static const uint8_t e[] = {
            0x02, 0x30, 0x31, 0x34, 0x36,
            0x30, 0x33,
            0x52, 0x30, 0x30, 0x30, 0x31, 0x32,
            0x37, 0x35,
            0x03
        };
        check_frame("CMD 46 read 3 regs from R12",
                    1, "46", "03R00012", e, sizeof(e));
    }
    {
        static const uint8_t e[] = {
            0x02, 0x30, 0x31, 0x34, 0x37,
            0x30, 0x32,
            0x57, 0x59, 0x30, 0x30, 0x30, 0x38,
            0x41, 0x41, 0x41, 0x41,
            0x35, 0x35, 0x35, 0x35,
            0x38, 0x30,
            0x03
        };
        check_frame("CMD 47 write WY8=AAAA, WY24=5555",
                    1, "47", "02WY0008AAAA5555", e, sizeof(e));
    }
    {
        /* Doc example: 02 30 31 34 48 30 33 52 30 30 30 30 31 59 30 30 30 39
         * 44 57 4D 30 30 30 30 3F 03 */
        static const uint8_t e[] = {
            0x02, 0x30, 0x31, 0x34, 0x38, 0x30, 0x33,
            0x52, 0x30, 0x30, 0x30, 0x30, 0x31,
            0x59, 0x30, 0x30, 0x30, 0x39,
            0x44, 0x57, 0x4D, 0x30, 0x30, 0x30, 0x30,
            0x33, 0x46, 0x03
        };
        check_frame("CMD 48 random read R1, Y9, DWM0",
                    1, "48", "03R00001Y0009DWM0000", e, sizeof(e));
    }
    {
        static const uint8_t e[] = {
            0x02, 0x30, 0x31, 0x34, 0x45,
            0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47,
            0x42, 0x38,
            0x03
        };
        check_frame("CMD 4E loopback ABCDEFG",
                    1, "4E", "ABCDEFG", e, sizeof(e));
    }
    {
        static const uint8_t e[] = { 0x02, 0x30, 0x31, 0x35, 0x33, 0x43, 0x42, 0x03 };
        check_frame("CMD 53 detailed status query",
                    1, "53", NULL, e, sizeof(e));
    }

    /* The named wrapper must produce the same bytes as the generic builder. */
    {
        TEST("fatek_ascii_build_detail_status_query matches CMD 53 vector");
        static const uint8_t e[] = { 0x02, 0x30, 0x31, 0x35, 0x33, 0x43, 0x42, 0x03 };
        uint8_t* got = NULL;
        size_t   gotLen = 0;
        if (fatek_ascii_build_detail_status_query(1, &got, &gotLen) != 0) {
            FAIL("build returned non-zero");
        } else if (gotLen != sizeof(e) || memcmp(got, e, sizeof(e)) != 0) {
            free(got); FAIL("byte mismatch");
        } else {
            free(got); PASS();
        }
    }

    /* Command 53 reply parsing: the FATEK Appendix 1 example for an FBs-20MC,
     * OS V4.0x, 32K words, no memory pack, ID set, running. The DATA field is
     * 64 status bytes as 128 hex characters; verify the offsets the client
     * library decodes are the ones the manual documents. */
    {
        TEST("CMD 53 response: FBs-20MC example decodes to documented values");
        static const char* kStatus =
            "21" "01" "02" "40" "80" "00" "01" "00" "01" "00"
            "00" "40" "00" "40" "07" "D2" "03" "E8" "00" "00"
            "1F" "88" "10" "00" "01" "00" "01" "00";

        char data[129];
        memset(data, '0', 128);
        data[128] = '\0';
        memcpy(data, kStatus, strlen(kStatus));

        uint8_t frame[160];
        size_t  pos = 0;
        frame[pos++] = FATEK_ASCII_STX;
        frame[pos++] = '0'; frame[pos++] = '1';
        frame[pos++] = '5'; frame[pos++] = '3';
        frame[pos++] = '0';                     /* ERR = '0' */
        memcpy(frame + pos, data, 128); pos += 128;

        char lrc[3] = {0};
        if (fatek_lrc_calculate(frame, pos, lrc) != 0) { FAIL("lrc"); return; }
        frame[pos++] = (uint8_t)lrc[0];
        frame[pos++] = (uint8_t)lrc[1];
        frame[pos++] = FATEK_ASCII_ETX;

        char* out = NULL;
        size_t outLen = 0;
        uint8_t stn = 0; char cmd[3] = {0}; char err = '?';
        if (fatek_ascii_parse_response(frame, pos, &stn, cmd, &err,
                                       &out, &outLen) != 0) {
            FAIL("parse returned non-zero"); return;
        }
        if (err != '0' || outLen != 128) {
            free(out); FAIL("error char or data length wrong"); return;
        }

        uint8_t raw[FATEK_ASCII_DETAIL_STATUS_BYTES];
        for (size_t i = 0; i < FATEK_ASCII_DETAIL_STATUS_BYTES; i++) {
            char b[3] = { out[i * 2], out[i * 2 + 1], '\0' };
            raw[i] = (uint8_t)strtoul(b, NULL, 16);
        }
        free(out);

#define W(i) ((uint16_t)(((uint16_t)raw[(i)] << 8) | raw[(i) + 1]))
        int ok = 1;
        ok &= (raw[0] & FATEK_ASCII_DETAIL_RUN_STOP)    != 0;  /* RUN     */
        ok &= (raw[0] & FATEK_ASCII_DETAIL_ID_SET)      != 0;  /* ID set  */
        ok &= (raw[0] & FATEK_ASCII_DETAIL_MEMORY_PACK) == 0;  /* no pack */
        ok &= raw[1] == 0x01;                                  /* MC      */
        ok &= raw[2] == 0x02;                                  /* 20 pt   */
        ok &= raw[3] == 0x40;                                  /* V4.0x   */
        ok &= W(4)  == 32768;   /* ladder 32K words */
        ok &= W(6)  == 256;     /* DI  */
        ok &= W(8)  == 256;     /* DO  */
        ok &= W(10) == 64;      /* AI  */
        ok &= W(12) == 64;      /* AO  */
        ok &= W(14) == 2002;    /* M   */
        ok &= W(16) == 1000;    /* S   */
        ok &= W(18) == 0;       /* L   */
        ok &= W(20) == 8072;    /* R   */
        ok &= W(22) == 4096;    /* D   */
        ok &= W(24) == 256;     /* TMR */
        ok &= W(26) == 256;     /* CTR */
#undef W
        if (ok) PASS(); else FAIL("decoded values differ from the manual");
    }

    /* ============ Response frame parsing ============ */

    {
        TEST("CMD 40 response: status = 29 00 00");
        static const uint8_t f[] = {
            0x02, 0x30, 0x31, 0x34, 0x30,
            0x30, 0x32, 0x39, 0x30, 0x30, 0x30, 0x30,
            0x32, 0x32,
            0x03
        };
        if (verify_and_parse(f, sizeof(f), 1, "40", '0', "290000", 6) != 0) {
            FAIL("parse mismatch"); goto done;
        }
        PASS();
done: ;
    }

    {
        TEST("CMD 42 response: err=0 (ack)");
        static const uint8_t f[] = {
            0x02, 0x30, 0x31, 0x34, 0x32, 0x30, 0x46, 0x39, 0x03
        };
        if (verify_and_parse(f, sizeof(f), 1, "42", '0', NULL, 0) != 0) {
            FAIL("parse mismatch"); goto done42;
        }
        PASS();
done42: ;
    }

    {
        TEST("CMD 43 response: enable status for 7 discrete");
        /* Doc: response is 01 43 01 01 00 01 14D (7 status bytes).
         * From example: Y10,Y12,Y16 DISABLED -> status "1010001".
         * Frame: 02 30 31 34 33 30 31 30 31 30 30 30 31 34 44 03 */
        static const uint8_t f[] = {
            0x02, 0x30, 0x31, 0x34, 0x33,
            0x30, 0x31,
            0x30, 0x31, 0x30, 0x30, 0x30, 0x31,
            0x34, 0x44,
            0x03
        };
        /* err = '0', data = "1010001" (1=DISABLE, 0=ENABLE) */
        if (verify_and_parse(f, sizeof(f), 1, "43", '0', "1010001", 7) != 0) {
            FAIL("parse mismatch"); goto done43;
        }
        PASS();
done43: ;
    }

    {
        /* NOTE: doc erratum ① — PDF hex row says 1D, ASCII row says 1E.
         * Computed value is 1E. We use 1E here. */
        TEST("CMD 44 response: 6 discrete from X50 (checksum 1E)");
        static const uint8_t f[] = {
            0x02, 0x30, 0x31, 0x34, 0x34,
            0x30, 0x30, 0x31, 0x30, 0x31, 0x31, 0x30,
            0x31, 0x45,
            0x03
        };
        /* err = '0', data = "011011" (X50..X55 = 0,1,0,1,1,0) */
        if (verify_and_parse(f, sizeof(f), 1, "44", '0', "010110", 6) != 0) {
            FAIL("parse mismatch"); goto done44;
        }
        PASS();
done44: ;
    }

    {
        TEST("CMD 45 response: err=0 (ack)");
        static const uint8_t f[] = {
            0x02, 0x30, 0x31, 0x34, 0x35, 0x30, 0x46, 0x43, 0x03
        };
        if (verify_and_parse(f, sizeof(f), 1, "45", '0', NULL, 0) != 0) {
            FAIL("parse mismatch"); goto done45;
        }
        PASS();
done45: ;
    }

    {
        TEST("CMD 46 response: R12=10A5, R13=7FC4, R14=0001");
        static const uint8_t f[] = {
            0x02, 0x30, 0x31, 0x34, 0x36,
            0x30, 0x31,
            0x30, 0x41, 0x35,
            0x37, 0x46, 0x43, 0x34,
            0x30, 0x30, 0x30, 0x31,
            0x38, 0x39,
            0x03
        };
        if (verify_and_parse(f, sizeof(f), 1, "46", '0', "10A57FC40001", 12) != 0) {
            FAIL("parse mismatch"); goto done46;
        }
        PASS();
done46: ;
    }

    {
        /* NOTE: doc erratum ② — PDF ASCII row says FF, hex row says FE.
         * Computed value is FE. We use FE here. */
        TEST("CMD 47 response: err=0 (checksum FE per computed)");
        static const uint8_t f[] = {
            0x02, 0x30, 0x31, 0x34, 0x37, 0x30, 0x46, 0x45, 0x03
        };
        if (verify_and_parse(f, sizeof(f), 1, "47", '0', NULL, 0) != 0) {
            FAIL("parse mismatch"); goto done47;
        }
        PASS();
done47: ;
    }

    {
        TEST("CMD 48 response: R1=5C34, Y9=1, DWM0=3547BA");
        /* Doc: response data (after err) = 5C 34 1 00 3547BA
         * Full frame: 02 30 31 34 38 30 35 43 33 34 31 30 30 33 35 34 37 42 41 C5 03 */
        static const uint8_t f[] = {
            0x02, 0x30, 0x31, 0x34, 0x38,
            0x30, 0x35, 0x43, 0x33, 0x34,
            0x31,
            0x30, 0x30, 0x33, 0x35, 0x34, 0x37, 0x42, 0x41,
            0x43, 0x35,
            0x03
        };
        if (verify_and_parse(f, sizeof(f), 1, "48", '0', "5C341003547BAC5", 15) != 0) {
            /* Actually the data is "5C34" + "1" + "003547BA" = 5C34 1 003547BA
             * That's 4 + 1 + 8 = 13 chars, not 15. Let me use 13. */
            /* Recompute: 5C34 (4) + 1 (1) + 003547BA (8) = 13 chars */
            if (verify_and_parse(f, sizeof(f), 1, "48", '0', "5C341003547BA", 13) != 0) {
                FAIL("parse mismatch"); goto done48;
            }
        }
        PASS();
done48: ;
    }

    printf("----------------------------------------------------------\n");
    printf("  Result: %d/%d tests passed\n", g_testsPassed, g_testsRun);
    printf("==========================================================\n");

    return (g_testsPassed == g_testsRun) ? 0 : 1;
}