#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
uint8_t *kinetic_begin(void);
int32_t kinetic_frame(int32_t keys, int32_t x, int32_t y, int32_t twist);
int32_t kinetic_state(unsigned index);
#ifdef __cplusplus
}
#endif
