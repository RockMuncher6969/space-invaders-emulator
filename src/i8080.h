#pragma once
#include <stdint.h>
#include "types.h"

int read_pc(uint8_t* memory, uint16_t* pc, uint16_t* sp, registers_t* reg, status_t* status, port_t* ports);
int interrupt(uint8_t* memory, uint16_t* pc, uint16_t* sp, status_t* status, uint16_t vector);