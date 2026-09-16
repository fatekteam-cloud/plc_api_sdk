#include "fatek_lrc.h"
#include <stdio.h>
#include <ctype.h>

uint8_t fatek_lrc_calculate_raw(const uint8_t* data, size_t len) {
    if (!data || len == 0) return 0;

    uint8_t sum = 0;
    for (size_t i = 0; i < len; i++) {
        sum = (uint8_t)(sum + data[i]);
    }
    return sum;
}

int fatek_lrc_calculate(const uint8_t* data, size_t len, char* outLrc) {
    if (!data || !outLrc) return -1;

    uint8_t lrc = fatek_lrc_calculate_raw(data, len);
    sprintf(outLrc, "%02X", lrc);
    return 0;
}

int fatek_lrc_verify(const uint8_t* frame, size_t frameLen) {
    if (!frame || frameLen < 5) return -1;    /* STX + 1 byte + LRC(2) + ETX */

    if (frame[0] != 0x02) return 0;
    if (frame[frameLen - 1] != 0x03) return 0;

    /* LRC is the two bytes just before ETX */
    size_t lrcPos = frameLen - 3;

    char lrcStr[3] = { (char)frame[lrcPos], (char)frame[lrcPos + 1], '\0' };

    if (!isxdigit((unsigned char)lrcStr[0]) ||
        !isxdigit((unsigned char)lrcStr[1])) {
        return 0;
    }

    unsigned int receivedLrcTmp = 0;
    if (sscanf(lrcStr, "%2x", &receivedLrcTmp) != 1) {
        return 0;
    }
    uint8_t receivedLrc = (uint8_t)(receivedLrcTmp & 0xFF);

    /* Compute checksum over bytes [0 .. lrcPos-1] — includes STX. */
    uint8_t calculated = fatek_lrc_calculate_raw(frame, lrcPos);

    return (receivedLrc == calculated) ? 1 : 0;
}