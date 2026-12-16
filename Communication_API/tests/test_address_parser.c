/* ============================================================================
 * Address parser tests — M series
 *
 * The ranges asserted here are the real M-series allocation, not a generic
 * FATEK one. Each "max" was confirmed on the bench PLC at 192.168.0.9: reading
 * one element past the documented last address makes the PLC answer 0x0A
 * (illegal address), reading the last one answers 0x00.
 *
 * The alignment cases matter because the PLC does NOT reject an unaligned
 * address: it silently returns the containing 16/32-bit group, so an
 * unaligned read or write touches the wrong bits. The parser has to be the
 * component that refuses it.
 * ========================================================================== */

#include <stdio.h>
#include <assert.h>
#include <string.h>

#include "address_parser.h"

static ParsedAddress g;

static void expect_ok(const char* addr, uint32_t type, uint16_t value,
                      bool isBit, bool is32) {
    if (parse_plc_address(addr, &g) != 0 || !g.isValid) {
        fprintf(stderr, "FAIL %s: expected a valid address, got '%s'\n",
                addr, g.errorMsg);
        assert(0);
    }
    if (g.deviceType != type) {
        fprintf(stderr, "FAIL %s: deviceType 0x%X != 0x%X\n", addr, g.deviceType, type);
        assert(0);
    }
    if (g.address != value) {
        fprintf(stderr, "FAIL %s: address %u != %u\n", addr, g.address, value);
        assert(0);
    }
    assert(g.isBitDevice == isBit);
    assert(g.is32Bit == is32);
}

static void expect_fail(const char* addr) {
    if (parse_plc_address(addr, &g) == 0) {
        fprintf(stderr, "FAIL %s: expected rejection but parsed as %s%u\n",
               addr, get_device_type_name(g.deviceType), g.address);
        assert(0);
    }
    assert(!g.isValid);
    assert(g.errorMsg[0] != '\0');
}

/* ---------------------------------------------------------------- bit ---- */
static void test_bit_devices(void) {
    expect_ok("X0",    DEVICE_TYPE_X, 0,    true, false);
    expect_ok("X1023", DEVICE_TYPE_X, 1023, true, false);
    expect_ok("Y10",   DEVICE_TYPE_Y, 10,   true, false);
    expect_ok("M100",  DEVICE_TYPE_M, 100,  true, false);
    expect_ok("S50",   DEVICE_TYPE_S, 50,   true, false);
    expect_ok("T30",   DEVICE_TYPE_T, 30,   true, false);
    expect_ok("C20",   DEVICE_TYPE_C, 20,   true, false);

    /* The old table stopped at X/Y 255, T 255, C 255, M 4095 and S 1023 -
     * every one of those is a real address on this CPU. */
    expect_ok("X255",   DEVICE_TYPE_X, 255,   true, false);
    expect_fail("X1024");
    expect_fail("X65535");
    expect_ok("M25599", DEVICE_TYPE_M, 25599, true, false);
    expect_fail("M25600");
    expect_ok("S3103",  DEVICE_TYPE_S, 3103,  true, false);
    expect_fail("S3104");
    expect_ok("T1023",  DEVICE_TYPE_T, 1023,  true, false);
    expect_fail("T1024");
    expect_ok("C1279",  DEVICE_TYPE_C, 1279,  true, false);
    expect_fail("C1280");

    printf("  bit devices                ok\n");
}

/* ----------------------------------------------------------- registers ---- */
static void test_register_devices(void) {
    expect_ok("D100", DEVICE_TYPE_D, 100, false, false);
    expect_ok("R200", DEVICE_TYPE_R, 200, false, false);
    expect_ok("F50",  DEVICE_TYPE_F, 50,  false, false);

    expect_ok("D7999",  DEVICE_TYPE_D, 7999,  false, false);
    expect_fail("D8000");
    expect_ok("R47319", DEVICE_TYPE_R, 47319, false, false);
    expect_fail("R47320");
    expect_ok("F32767", DEVICE_TYPE_F, 32767, false, false);
    expect_fail("F32768");

    /* Type-code aliasing. The PLC encodes a device type as its ASCII letters,
     * so for R (0x52) an address whose high byte is another device letter is
     * consumed as part of the type code and the address shifts by one byte.
     *
     * Only the high bytes that complete a REAL two-letter code starting with
     * the same letter are dangerous, because only those build a valid type:
     *
     *   0x43 'C' -> "RC", R17152 reads RC63 (the CRC low byte became the
     *               address) and answers 0x00 with the wrong data.
     *   0x54 'T' -> "RT", same silent misread.
     *
     * The other eight letters (D, F, M, R, S, W, X, Y) form no "R?" code, so
     * the PLC rejects them itself with 0x04. Those are ordinary out-of-range
     * addresses and the parser does not need to special-case them - the PLC
     * error is already surfaced as PlcException. The guard is deliberately
     * narrow: it covers exactly the silent-misread cases. */
    expect_fail("R17152");      /* 0x4300: 'C' -> would read RC63 */
    expect_fail("R17153");      /* 0x4301: 'C' -> would read RC510 */
    expect_fail("R17155");      /* 0x4303: last one that answers 0x00 */
    expect_fail("R17156");      /* 0x4304: answers 0x0A */
    expect_fail("R21504");      /* 0x5400: 'T' -> would read RT */
    expect_fail("R21507");      /* 0x5403: last one that answers 0x00 */

    /* The rest of the letter blocks are left to the PLC: it answers 0x04 and
     * that already reaches the caller as an error, so the parser accepts the
     * address (it is inside the R allocation) and the PLC call fails. */
    expect_ok("R17920", DEVICE_TYPE_R, 17920, false, false);   /* 0x4600 'F' */
    expect_ok("R19712", DEVICE_TYPE_R, 19712, false, false);   /* 0x4D00 'M' */
    expect_ok("R20992", DEVICE_TYPE_R, 20992, false, false);   /* 0x5200 'R' */
    expect_ok("R21248", DEVICE_TYPE_R, 21248, false, false);   /* 0x5300 'S' */
    expect_ok("R22272", DEVICE_TYPE_R, 22272, false, false);   /* 0x5700 'W' */
    expect_ok("R22528", DEVICE_TYPE_R, 22528, false, false);   /* 0x5800 'X' */
    expect_ok("R22784", DEVICE_TYPE_R, 22784, false, false);   /* 0x5900 'Y' */

    /* ... and the addresses just outside a blocked block stay valid. Note the
     * block is a whole 256-address page (0x5400-0x54FF), so R21508 is still
     * inside it; the first free address is R21760 (0x5500, 'U'). */
    expect_ok("R17151", DEVICE_TYPE_R, 17151, false, false);   /* 0x42FF 'B' */
    expect_ok("R17664", DEVICE_TYPE_R, 17664, false, false);   /* 0x4500 'E' */
    expect_ok("R21503", DEVICE_TYPE_R, 21503, false, false);   /* 0x53FF 'S' */
    expect_fail("R21508");                                     /* still 0x54xx */
    expect_ok("R21760", DEVICE_TYPE_R, 21760, false, false);   /* 0x5500 'U' */
    expect_ok("R43224", DEVICE_TYPE_R, 43224, false, false);

    /* F and the 32-bit file registers are wide enough to reach a letter high
     * byte as well, but there is no "F?" two-letter code, so the PLC rejects
     * those blocks itself with 0x04. The parser accepts them (they are inside
     * the allocation) and the PLC error is surfaced by the call. */
    expect_ok("F17152", DEVICE_TYPE_F, 17152, false, false);   /* 0x4300 'C' */
    expect_ok("F21504", DEVICE_TYPE_F, 21504, false, false);   /* 0x5400 'T' */
    expect_ok("DR17152", DEVICE_TYPE_DR, 17152, false, true);  /* 0x4300 'C' */
    expect_ok("DF21504", DEVICE_TYPE_DF, 21504, false, true);  /* 0x5400 'T' */
    expect_ok("F17151", DEVICE_TYPE_F, 17151, false, false);
    expect_ok("F17664", DEVICE_TYPE_F, 17664, false, false);

    printf("  register devices           ok\n");
    printf("  type-code aliasing         ok\n");
}

/* ------------------------------------------------------- word devices ---- */
static void test_word_devices(void) {
    expect_ok("WX16",  DEVICE_TYPE_WX, 16,  false, false);
    expect_ok("WY32",  DEVICE_TYPE_WY, 32,  false, false);
    expect_ok("WM48",  DEVICE_TYPE_WM, 48,  false, false);
    expect_ok("WS64",  DEVICE_TYPE_WS, 64,  false, false);
    expect_ok("WT80",  DEVICE_TYPE_WT, 80,  false, false);
    expect_ok("WC96",  DEVICE_TYPE_WC, 96,  false, false);
    expect_ok("RT10",  DEVICE_TYPE_RT, 10,  false, false);
    expect_ok("RC11",  DEVICE_TYPE_RC, 11,  false, false);

    /* WX/WY/WM/WS/WT/WC address a group of 16 bit devices: only multiples of
     * 16 are meaningful. The PLC accepts WX1 and returns the group that holds
     * X16..X31, which is never what the caller meant. */
    expect_ok("WX0", DEVICE_TYPE_WX, 0, false, false);
    expect_fail("WX1");
    expect_fail("WX15");
    expect_fail("WX1009");
    expect_ok("WX1008", DEVICE_TYPE_WX, 1008, false, false);

    /* RT/RC are 16-bit and carry no alignment constraint. */
    expect_fail("RT1025");
    expect_fail("RC1025");

    printf("  word devices + alignment   ok\n");
}

/* ------------------------------------------------------ 32-bit devices ---- */
static void test_double_word_devices(void) {
    expect_ok("DD0",   DEVICE_TYPE_DD, 0,   false, true);
    expect_ok("DD100", DEVICE_TYPE_DD, 100, false, true);
    expect_ok("DR200", DEVICE_TYPE_DR, 200, false, true);
    expect_ok("DF300", DEVICE_TYPE_DF, 300, false, true);

    /* A 32-bit device overlays two 16-bit words, so an odd address would
     * straddle two elements and overwrite half of each. */
    expect_fail("DD1");
    expect_fail("DR3");
    expect_fail("DF301");
    expect_ok("DR2", DEVICE_TYPE_DR, 2, false, true);

    expect_ok("DD7998",  DEVICE_TYPE_DD, 7998,  false, true);
    expect_fail("DD8000");
    expect_ok("DR47318", DEVICE_TYPE_DR, 47318, false, true);
    expect_fail("DR47320");
    expect_ok("DF32766", DEVICE_TYPE_DF, 32766, false, true);
    expect_fail("DF32768");

    printf("  32-bit devices             ok\n");
}

static void test_double_word_extended_devices(void) {
    expect_ok("DWX32",   DEVICE_TYPE_DWX, 32,   false, true);
    expect_ok("DWY64",   DEVICE_TYPE_DWY, 64,   false, true);
    expect_ok("DWM128",  DEVICE_TYPE_DWM, 128,  false, true);
    expect_ok("DWS256",  DEVICE_TYPE_DWS, 256,  false, true);
    expect_ok("DWT320",  DEVICE_TYPE_DWT, 320,  false, true);
    expect_ok("DWC384",  DEVICE_TYPE_DWC, 384,  false, true);
    expect_ok("DRT10",   DEVICE_TYPE_DRT, 10,   false, true);
    expect_ok("DRC20",   DEVICE_TYPE_DRC, 20,   false, true);

    /* DW* address a group of 32 bit devices: multiple of 32 only. */
    expect_ok("DWX0",   DEVICE_TYPE_DWX, 0,   false, true);
    expect_ok("DWX992", DEVICE_TYPE_DWX, 992, false, true);   /* last group */
    expect_fail("DWX16");      /* not a multiple of 32               */
    expect_fail("DWM16");
    expect_fail("DWX1024");    /* past the last X group              */

    printf("  extended 32-bit devices    ok\n");
}

/* -------------------------------------------------- malformed addresses --- */
static void test_invalid_addresses(void) {
    expect_fail("");          /* empty                                   */
    expect_fail("Z100");      /* unknown prefix                          */
    expect_fail("D");         /* no number                               */
    expect_fail("WX");        /* no number after a 2-char prefix         */
    expect_fail("DWX");       /* no number after a 3-char prefix         */
    expect_fail("D10A");      /* trailing garbage                        */
    expect_fail("D10 0");     /* embedded space, not "D10"               */
    expect_fail("-D10");      /* sign is not part of the syntax          */
    expect_fail("D-10");
    expect_fail("D99999999999999999999");  /* overflows the accumulator   */

    /* The old parser used strtol, which happily accepts a leading '+' or
     * whitespace and then wrapped the result into uint16_t. "D70000" used to
     * become D4464 - a completely different register - so this case is the
     * one that actually corrupted data. */
    expect_fail("D70000");

    printf("  invalid addresses          ok\n");
}

/* ------------------------------------------------------------- helpers --- */
static void test_helpers(void) {
    assert(strcmp(get_device_type_name(DEVICE_TYPE_X),   "X")   == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_D),   "D")   == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_WX),  "WX")  == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DD),  "DD")  == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DWX), "DWX") == 0);
    assert(strcmp(get_device_type_name(DEVICE_TYPE_DRC), "DRC") == 0);
    assert(strcmp(get_device_type_name(0x1234), "Unknown") == 0);

    assert(!is_32bit_device_type(DEVICE_TYPE_D));
    assert(is_32bit_device_type(DEVICE_TYPE_DR));
    assert(is_32bit_device_type(DEVICE_TYPE_DWM));

    assert(get_device_type_alignment(DEVICE_TYPE_D)   == 1);
    assert(get_device_type_alignment(DEVICE_TYPE_DD)  == 2);
    assert(get_device_type_alignment(DEVICE_TYPE_WX)  == 16);
    assert(get_device_type_alignment(DEVICE_TYPE_DWX) == 32);

    assert(get_device_type_max_address(DEVICE_TYPE_X)   == 1023);
    assert(get_device_type_max_address(DEVICE_TYPE_M)   == 25599);
    assert(get_device_type_max_address(DEVICE_TYPE_R)   == 47319);
    assert(get_device_type_max_address(DEVICE_TYPE_DWX) == 992);

    assert(is_valid_plc_address("D100"));
    assert(!is_valid_plc_address("D8000"));
    assert(!is_valid_plc_address(NULL));

    printf("  helper accessors           ok\n");
}

/* --------------------------------------------- prefix precedence check --- */
static void test_prefix_precedence(void) {
    /* Every longer prefix must win over its own first character, otherwise
     * "DR100" is read as D followed by a number and the R is swallowed -
     * the classic way this table goes wrong. */
    expect_ok("DR100",  DEVICE_TYPE_DR,  100,  false, true);
    expect_ok("DD100",  DEVICE_TYPE_DD,  100,  false, true);
    expect_ok("DF100",  DEVICE_TYPE_DF,  100,  false, true);
    expect_ok("D100",   DEVICE_TYPE_D,   100,  false, false);
    expect_ok("DWX32",  DEVICE_TYPE_DWX, 32,   false, true);
    expect_ok("DWM32",  DEVICE_TYPE_DWM, 32,   false, true);
    expect_ok("DRT2",   DEVICE_TYPE_DRT, 2,    false, true);
    expect_ok("DRC2",   DEVICE_TYPE_DRC, 2,    false, true);
    expect_ok("RT2",    DEVICE_TYPE_RT,  2,    false, false);
    expect_ok("RC2",    DEVICE_TYPE_RC,  2,    false, false);
    expect_ok("R2",     DEVICE_TYPE_R,   2,    false, false);
    expect_ok("WM16",   DEVICE_TYPE_WM,  16,   false, false);
    expect_ok("WX16",   DEVICE_TYPE_WX,  16,   false, false);
    expect_ok("WS16",   DEVICE_TYPE_WS,  16,   false, false);

    printf("  prefix precedence          ok\n");
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("========================================\n");
    printf("Address Parser Tests - M series (Binary)\n");
    printf("========================================\n");

    test_bit_devices();
    test_register_devices();
    test_word_devices();
    test_double_word_devices();
    test_double_word_extended_devices();
    test_invalid_addresses();
    test_prefix_precedence();
    test_helpers();

    printf("\nAll address parser tests passed.\n");
    return 0;
}
