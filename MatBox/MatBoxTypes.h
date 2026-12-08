#pragma once
#include <stdint.h>

// Types are kept in a header so Arduino's automatic prototype generator
// sees them before generating prototypes for MatBox.ino.
struct RGB { uint8_t r, g, b; };
struct Ball { float x, y, vx, vy, r; uint16_t col; bool on; };
struct Glit { float x, y, vx, vy, ph; uint16_t col; bool on; };
