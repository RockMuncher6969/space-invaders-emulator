#pragma once
#include <stdint.h>

typedef struct registers_s {
    uint8_t A;
    uint8_t B;
    uint8_t C;
    uint8_t D;
    uint8_t E;
    uint8_t H;
    uint8_t L;
} registers_t;

typedef struct status_s {
    uint8_t Z;
    uint8_t S;
    uint8_t A;
    uint8_t P;
    uint8_t C;
    uint8_t halted;
    uint8_t interrupt;
} status_t;

typedef struct port_s {
    uint16_t out4;
    uint8_t out2;
    uint8_t out3;
    uint8_t out5;
    uint8_t in1;
    uint8_t in2;
} port_t;