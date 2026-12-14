#include <stdio.h>
#include <string.h>
#include "fatek_protocol.h"

/* ============================================================================
 * CRC16-Modbus conformance test
 *
 * The CRC is transmitted LOW byte first. Verified against Binary_Protocol.pdf
 * and confirmed on a real M PLC: for cmd 40 the frame with A1 84 is accepted
 * and answered, while 84 A1 gets no reply at all.
 *
 * All vectors below are copied from the manual's worked examples.
 * ========================================================================== */

typedef struct {
    const char* name;
    uint8_t     data[16];
    int         len;
    uint8_t     wireLow;    /* byte sent first  */
    uint8_t     wireHigh;   /* byte sent second */
} Vector;

static const Vector vectors[] = {
    /* cmd 40 read system status */
    { "cmd 40 (status)",  { 0x00, 0x02, 0x01, 0x40 }, 4, 0xA1, 0x84 },
    /* cmd 41 control RUN/STOP */
    { "cmd 41 (run)",     { 0x00, 0x03, 0x01, 0x41, 0x00 }, 5, 0x45, 0xD4 },
    /* cmd 42 single discrete control */
    { "cmd 42 (discrete)",{ 0x00, 0x06, 0x01, 0x42, 0x03, 0x59, 0x00, 0x64 },
      8, 0x8E, 0x69 },
    /* cmd 46 read registers R0~R1 */
    { "cmd 46 (read regs)",{ 0x00, 0x06, 0x01, 0x46, 0x02, 0x52, 0x00, 0x00 },
      8, 0x0E, 0x7C },
};

int main(void) {
    printf("=== CRC16-Modbus Test ===\n\n");

    int failures = 0;
    int n = (int)(sizeof(vectors) / sizeof(vectors[0]));

    for (int i = 0; i < n; i++) {
        const Vector* v = &vectors[i];
        uint16_t crc = fatek_calculate_crc(v->data, (size_t)v->len);
        uint8_t  lo  = (uint8_t)(crc & 0xFF);
        uint8_t  hi  = (uint8_t)((crc >> 8) & 0xFF);

        printf("%-20s CRC=0x%04X  wire=%02X %02X  expected=%02X %02X  ",
               v->name, crc, lo, hi, v->wireLow, v->wireHigh);

        if (lo == v->wireLow && hi == v->wireHigh) {
            printf("PASS\n");
        } else if (lo == v->wireHigh && hi == v->wireLow) {
            printf("FAIL (bytes swapped - frame must send LOW byte first)\n");
            failures++;
        } else {
            printf("FAIL (wrong CRC)\n");
            failures++;
        }
    }

    printf("\n");
    if (failures == 0) {
        printf("All %d vectors PASSED. CRC is correct and transmitted low byte first.\n", n);
        return 0;
    }
    printf("%d of %d vectors FAILED.\n", failures, n);
    return 1;
}
