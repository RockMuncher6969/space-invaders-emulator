#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "types.h"

static int check_parity(uint8_t num) {
    int count = 0;
    for (int i = 0; i < 8; i++) {
        if ((num & 0x1) == 1) { count++; }
        num >>= 1;
    }
    return count % 2 == 0;
}

static void mem_write(uint8_t* memory, uint16_t location, uint8_t value) {
    if (location <= 0x1FFF) { return; }
    if (location >= 0x4000) { location = 0x2000 | (location & 0x1FFF); }
    memory[location] = value;
}

static uint8_t mem_read(uint8_t* memory, uint16_t location) {
    if (location >= 0x4000) { location = 0x2000 | (location & 0x1FFF); }
    return memory[location];
}

static uint16_t fetch_16(uint8_t* memory, uint16_t pc) {
    uint8_t low = mem_read(memory, pc + 1);
    uint8_t high = mem_read(memory, pc + 2);
    return (high << 8) | low;
}

static void inr(uint8_t* value, status_t* status) {
    *value += 1;
    status->S = (*value & 0x80) != 0;
    status->Z = *value == 0;
    status->A = (*value & 0x0F) == 0;
    status->P = check_parity(*value);
}

static void dcr(uint8_t* value, status_t* status) {
    *value -= 1;
    status->S = (*value & 0x80) != 0;
    status->Z = *value == 0;
    status->A = (*value & 0x0F) != 0x0F;
    status->P = check_parity(*value);
}

int read_pc(uint8_t* memory, uint16_t* pc, uint16_t* sp, registers_t* reg, status_t* status) {
    uint8_t opcode = memory[*pc];
    switch(opcode) {
        //NOP opcodes
        case 0x00: case 0x08: case 0x10: case 0x18:
        case 0x20: case 0x28: case 0x30: case 0x38:
            *pc += 1;
            return 4;

        //LXI opcodes
        case 0x01: { //LXI B
            uint16_t value = fetch_16(memory, *pc);
            reg->C = value & 0xFF;
            reg->B = value >> 8;
            *pc += 3;
            return 10;
        }
        case 0x11: { //LXI D
            uint16_t value = fetch_16(memory, *pc);
            reg->E = value & 0xFF;
            reg->D = value >> 8;
            *pc += 3;
            return 10;
        }
        case 0x21: { //LXI H
            uint16_t value = fetch_16(memory, *pc);
            reg->L = value & 0xFF;
            reg->H = value >> 8;
            *pc += 3;
            return 10;
        }
        case 0x31: //LXI SP
            *sp = fetch_16(memory, *pc);
            *pc += 3;
            return 10;

        
        //STAX opcodes
        case 0x02: { //STAX B
            uint16_t bc = reg->B << 8 | reg->C;
            mem_write(memory, bc, reg->A);
            *pc += 1;
            return 7;
        }
        case 0x12: { //STAX D
            uint16_t de = reg->D << 8 | reg->E;
            mem_write(memory, de, reg->A);
            *pc += 1;
            return 7;
        }

        
        //SHLD opcodes
        case 0x22: {
            uint16_t addr = fetch_16(memory, *pc);
            mem_write(memory, addr, reg->L);
            mem_write(memory, (uint16_t) addr + 1, reg->H);
            *pc += 3;
            return 16;
        }


        //STA opcodes
        case 0x32: {
            uint16_t addr = fetch_16(memory, *pc);
            mem_write(memory, addr, reg->A);
            *pc += 3;
            return 13;
        }

        
        //INX opcodes
        case 0x03: { //INX B
            uint16_t bc = (reg->B << 8 | reg->C) + 1;
            reg->B = bc >> 8;
            reg->C = bc & 0xFF;
            *pc += 1;
            return 5;
        }
        case 0x13: { //INX D
            uint16_t de = (reg->D << 8 | reg->E) + 1;
            reg->D = de >> 8;
            reg->E = de & 0xFF;
            *pc += 1;
            return 5;
        }
        case 0x23: { //INX H
            uint16_t hl = (reg->H << 8 | reg->L) + 1;
            reg->H = hl >> 8;
            reg->L = hl & 0xFF;
            *pc += 1;
            return 5;
        }
        case 0x33: { //INX SP
            *sp += 1;
            *pc += 1;
            return 5;
        }

        
        //INR opcodes
        case 0x3C: //INR A
            inr(&reg->A, status);
            *pc += 1;
            return 5;
        case 0x04: //INR B
            inr(&reg->B, status);
            *pc += 1;
            return 5;
        case 0x0C: //INR C
            inr(&reg->C, status);
            *pc += 1;
            return 5;
        case 0x14: //INR D
            inr(&reg->D, status);
            *pc += 1;
            return 5;
        case 0x1C: //INR E
            inr(&reg->E, status);
            *pc += 1;
            return 5;
        case 0x24: //INR H
            inr(&reg->H, status);
            *pc += 1;
            return 5;
        case 0x2C: //INR L
            inr(&reg->L, status);
            *pc += 1;
            return 5;
        case 0x34: { //INR M
            uint16_t addr = (reg->H << 8) | reg->L;
            uint8_t result = mem_read(memory, addr);
            inr(&result, status);
            mem_write(memory, addr, result);
            *pc += 1;
            return 10;
        }
        

        //DCR opcodes
        case 0x3D: //DCR A
            dcr(&reg->A, status);
            *pc += 1;
            return 5;
        case 0x05: //DCR B
            dcr(&reg->B, status);
            *pc += 1;
            return 5;
        case 0x0D: //DCR C
            dcr(&reg->C, status);
            *pc += 1;
            return 5;
        case 0x15: //DCR D
            dcr(&reg->D, status);
            *pc += 1;
            return 5;
        case 0x1D: //DCR E
            dcr(&reg->E, status);
            *pc += 1;
            return 5;
        case 0x25: //DCR H
            dcr(&reg->H, status);
            *pc += 1;
            return 5;
        case 0x2D: //DCR L
            dcr(&reg->L, status);
            *pc += 1;
            return 5;
        case 0x35: { //DCR M
            uint16_t addr = (reg->H << 8) | reg->L;
            uint8_t result = mem_read(memory, addr);
            dcr(&result, status);
            mem_write(memory, addr, result);
            *pc += 1;
            return 10;
        }


        //MVI opcodes
        case 0x3E: //MVI A
            reg->A = memory[*pc + 1];
            *pc += 2;
            return 7;
        case 0x06: //MVI B
            reg->B = memory[*pc + 1];
            *pc += 2;
            return 7;
        case 0x0E: //MVI C
            reg->C = memory[*pc + 1];
            *pc += 2;
            return 7;
        case 0x16: //MVI D
            reg->D = memory[*pc + 1];
            *pc += 2;
            return 7;
        case 0x1E: //MVI E
            reg->E = memory[*pc + 1];
            *pc += 2;
            return 7;
        case 0x26: //MVI H
            reg->H = memory[*pc + 1];
            *pc += 2;
            return 7;
        case 0x2E: //MVI L
            reg->L = memory[*pc + 1];
            *pc += 2;
            return 7;
        case 0x36: { //MVI M
            uint16_t addr = (reg->H << 8) | reg->L;
            mem_write(memory, addr, memory[*pc + 1]);
            *pc += 2;
            return 10;
        }


        //RLC opcodes
        case 0x07: {
            uint8_t carry = (reg->A >> 7);
            reg->A <<= 1;
            reg->A |= carry;
            status->C = carry;
            *pc += 1;
            return 4;
        }


        //RAL opcodes
        case 0x17: {
            uint8_t hold = status->C;
            status->C = reg->A >> 7;
            reg->A <<= 1;
            reg->A |= hold;
            *pc += 1;
            return 4;
        }


        //DAA opcodes
        case 0x27: {
            uint8_t low = reg->A & 0x0F;
            uint8_t overflow = 0;
            if (low > 9 || status->A == 1) { 
                overflow = reg->A > 0xF9;
                reg->A += 6;
            }
            status->A = low > 9;

            uint8_t high = reg->A >> 4;
            if (high > 9 || status->C == 1 || overflow) {
                reg->A += 0x60;
                status->C = 1;
            }

            status->S = (reg->A & 0x80) != 0;
            status->Z = reg->A == 0;
            status->P = check_parity(reg->A);

            *pc += 1;
            return 4;
        }


        //STC opcodes
        case 0x37:
            status->C = 1;
            *pc += 1;
            return 4;

        
        //DAD opcodes
        case 0x09: { //DAD B
            uint16_t bc = (reg->B << 8) | reg->C;
            uint16_t hl = (reg->H << 8) | reg->L;
            uint32_t total = bc + hl;
            reg->H = total >> 8;
            reg->L = total & 0xFF;
            status->C = total > 0xFFFF;
            *pc += 1;
            return 10;
        }
        case 0x19: { //DAD D
            uint16_t de = (reg->D << 8) | reg->E;
            uint16_t hl = (reg->H << 8) | reg->L;
            uint32_t total = de + hl;
            reg->H = total >> 8;
            reg->L = total & 0xFF;
            status->C = total > 0xFFFF;
            *pc += 1;
            return 10;
        }
        case 0x29: { //DAD H
            uint16_t hl = (reg->H << 8) | reg->L;
            uint32_t total = hl + hl;
            reg->H = total >> 8;
            reg->L = total & 0xFF;
            status->C = total > 0xFFFF;
            *pc += 1;
            return 10;
        }
        case 0x39: { //DAD SP
            uint16_t hl = (reg->H << 8) | reg->L;
            uint32_t total = *sp + hl;
            reg->H = total >> 8;
            reg->L = total & 0xFF;
            status->C = total > 0xFFFF;
            *pc += 1;
            return 10;
        }
        

        //LDAX opcodes
        case 0x0A: { //LDAX B
            uint16_t location = (reg->B << 8) | reg->C;
            reg->A = mem_read(memory, location);
            *pc += 1;
            return 7;
        }
        case 0x1A: { //LDAX D
            uint16_t location = (reg->D << 8) | reg->E;
            reg->A = mem_read(memory, location);
            *pc += 1;
            return 7;
        }


        //LHLD opcodes
        case 0x2A: {
            uint16_t addr = fetch_16(memory, *pc);
            reg->L = mem_read(memory, addr);
            reg->H = mem_read(memory, addr + 1);
            *pc += 3;
            return 16;
        }


        //LDA opcodes
        case 0x3A: {
            uint16_t addr = fetch_16(memory, *pc);
            reg->A = mem_read(memory, addr);
            *pc += 3;
            return 13;
        }

        
        //DCX opcodes
        case 0x0B: { //DCX B
            uint16_t bc = ((reg->B << 8) | reg->C) - 1;
            reg->B = bc >> 8;
            reg->C = bc & 0xFF;
            *pc += 1;
            return 5;
        }
        case 0x1B: { //DCX D
            uint16_t de = ((reg->D << 8) | reg->E) - 1;
            reg->D = de >> 8;
            reg->E = de & 0xFF;
            *pc += 1;
            return 5;
        }
        case 0x2B: { //DCX H
            uint16_t hl = ((reg->H << 8) | reg->L) - 1;
            reg->H = hl >> 8;
            reg->L = hl & 0xFF;
            *pc += 1;
            return 5;
        }
        case 0x3B: { //DCX SP
            *sp -= 1;
            *pc += 1;
            return 5;
        }
        
        
        //RRC opcodes
        case 0x0F: {
            uint8_t carry = reg->A & 0x01;
            reg->A >>= 1;
            reg->A |= carry << 7;
            status->C = carry;
            *pc += 1;
            return 4;
        }


        //RAR opcodes
        case 0x1F: {
            uint8_t hold = reg->A & 0x01;
            reg->A >>= 1;
            reg->A |= status->C << 7;
            status->C = hold;
            *pc += 1;
            return 4;
        }


        //CMA opcodes
        case 0x2f:
            reg->A = ~reg->A;
            *pc += 1;
            return 4;
        

        //CMC opcodes
        case 0x3f:
            status->C = !status->C;
            *pc += 1;
            return 4;


        default:
            printf("Unimplemented opcode %02X at %04X\n", opcode, *pc);
            exit(1);
    }

    return 0;
}