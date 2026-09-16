#ifndef FATEK_LRC_H
#define FATEK_LRC_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int fatek_lrc_calculate(const uint8_t* data, size_t len, char* outLrc);
uint8_t fatek_lrc_calculate_raw(const uint8_t* data, size_t len);
int fatek_lrc_verify(const uint8_t* frame, size_t frameLen);

#ifdef __cplusplus
}
#endif

#endif /* FATEK_LRC_H */