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

static int mov(uint8_t* dest, uint8_t src, uint16_t* pc) {
    *dest = src;
    *pc += 1;
    return 5;
}

static int mov_m(uint8_t* memory, uint8_t src, registers_t* reg, uint16_t* pc) {
    uint16_t addr = (reg->H << 8) | reg->L;
    mem_write(memory, addr, src);
    *pc += 1;
    return 7;
}

int read_pc(uint8_t* memory, uint16_t* pc, uint16_t* sp, registers_t* reg, status_t* status) {
    if (status->halted == 1) { return 4; }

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

        
        //MOV opcodes
        //MOV A,X
        case 0x7F: return mov(&reg->A, reg->A, pc); //MOV A,A
        case 0x78: return mov(&reg->A, reg->B, pc); //MOV A,B
        case 0x79: return mov(&reg->A, reg->C, pc); //MOV A,C
        case 0x7A: return mov(&reg->A, reg->D, pc); //MOV A,D
        case 0x7B: return mov(&reg->A, reg->E, pc); //MOV A,E
        case 0x7C: return mov(&reg->A, reg->H, pc); //MOV A,H
        case 0x7D: return mov(&reg->A, reg->L, pc); //MOV A,L
        case 0x7E: { //MOV A,M
            uint16_t addr = (reg->H << 8) | reg->L;
            mov(&reg->A, mem_read(memory, addr), pc);
            return 7; 
        }
        
        //MOV B,X 
        case 0x47: return mov(&reg->B, reg->A, pc); //MOV B,A
        case 0x40: return mov(&reg->B, reg->B, pc); //MOV B,B
        case 0x41: return mov(&reg->B, reg->C, pc); //MOV B,C
        case 0x42: return mov(&reg->B, reg->D, pc); //MOV B,D
        case 0x43: return mov(&reg->B, reg->E, pc); //MOV B,E
        case 0x44: return mov(&reg->B, reg->H, pc); //MOV B,H
        case 0x45: return mov(&reg->B, reg->L, pc); //MOV B,L
        case 0x46: { //MOV B,M
            uint16_t addr = (reg->H << 8) | reg->L;
            mov(&reg->B, mem_read(memory, addr), pc);
            return 7;
        }

        //MOV C,X 
        case 0x4F: return mov(&reg->C, reg->A, pc); //MOV C,A
        case 0x48: return mov(&reg->C, reg->B, pc); //MOV C,B
        case 0x49: return mov(&reg->C, reg->C, pc); //MOV C,C
        case 0x4A: return mov(&reg->C, reg->D, pc); //MOV C,D
        case 0x4B: return mov(&reg->C, reg->E, pc); //MOV C,E
        case 0x4C: return mov(&reg->C, reg->H, pc); //MOV C,H
        case 0x4D: return mov(&reg->C, reg->L, pc); //MOV C,L
        case 0x4E: { //MOV C,M
            uint16_t addr = (reg->H << 8) | reg->L;
            mov(&reg->C, mem_read(memory, addr), pc);
            return 7;
        }

        //MOV D,X 
        case 0x57: return mov(&reg->D, reg->A, pc); //MOV D,A
        case 0x50: return mov(&reg->D, reg->B, pc); //MOV D,B
        case 0x51: return mov(&reg->D, reg->C, pc); //MOV D,C
        case 0x52: return mov(&reg->D, reg->D, pc); //MOV D,D
        case 0x53: return mov(&reg->D, reg->E, pc); //MOV D,E
        case 0x54: return mov(&reg->D, reg->H, pc); //MOV D,H
        case 0x55: return mov(&reg->D, reg->L, pc); //MOV D,L
        case 0x56: { //MOV D,M
            uint16_t addr = (reg->H << 8) | reg->L;
            mov(&reg->D, mem_read(memory, addr), pc);
            return 7;
        }

        //MOV E,X 
        case 0x5F: return mov(&reg->E, reg->A, pc); //MOV E,A
        case 0x58: return mov(&reg->E, reg->B, pc); //MOV E,B
        case 0x59: return mov(&reg->E, reg->C, pc); //MOV E,C
        case 0x5A: return mov(&reg->E, reg->D, pc); //MOV E,D
        case 0x5B: return mov(&reg->E, reg->E, pc); //MOV E,E
        case 0x5C: return mov(&reg->E, reg->H, pc); //MOV E,H
        case 0x5D: return mov(&reg->E, reg->L, pc); //MOV E,L
        case 0x5E: { //MOV E,M
            uint16_t addr = (reg->H << 8) | reg->L;
            mov(&reg->E, mem_read(memory, addr), pc);
            return 7;
        }

        //MOV H,X 
        case 0x67: return mov(&reg->H, reg->A, pc); //MOV H,A
        case 0x60: return mov(&reg->H, reg->B, pc); //MOV H,B
        case 0x61: return mov(&reg->H, reg->C, pc); //MOV H,C
        case 0x62: return mov(&reg->H, reg->D, pc); //MOV H,D
        case 0x63: return mov(&reg->H, reg->E, pc); //MOV H,E
        case 0x64: return mov(&reg->H, reg->H, pc); //MOV H,H
        case 0x65: return mov(&reg->H, reg->L, pc); //MOV H,L
        case 0x66: { //MOV H,M
            uint16_t addr = (reg->H << 8) | reg->L;
            mov(&reg->H, mem_read(memory, addr), pc);
            return 7;
        }

        //MOV L,X 
        case 0x6F: return mov(&reg->L, reg->A, pc); //MOV L,A
        case 0x68: return mov(&reg->L, reg->B, pc); //MOV L,B
        case 0x69: return mov(&reg->L, reg->C, pc); //MOV L,C
        case 0x6A: return mov(&reg->L, reg->D, pc); //MOV L,D
        case 0x6B: return mov(&reg->L, reg->E, pc); //MOV L,E
        case 0x6C: return mov(&reg->L, reg->H, pc); //MOV L,H
        case 0x6D: return mov(&reg->L, reg->L, pc); //MOV L,L
        case 0x6E: { //MOV L,M
            uint16_t addr = (reg->H << 8) | reg->L;
            mov(&reg->L, mem_read(memory, addr), pc);
            return 7;
        }

        //MOV M,X
        case 0x77: return mov_m(memory, reg->A, reg, pc); //MOV M,A
        case 0x70: return mov_m(memory, reg->B, reg, pc); //MOV M,B
        case 0x71: return mov_m(memory, reg->C, reg, pc); //MOV M,C
        case 0x72: return mov_m(memory, reg->D, reg, pc); //MOV M,D
        case 0x73: return mov_m(memory, reg->E, reg, pc); //MOV M,E
        case 0x74: return mov_m(memory, reg->H, reg, pc); //MOV M,H
        case 0x75: return mov_m(memory, reg->L, reg, pc); //MOV M,L


        //HLT opcodes
        case 0x76:
            status->halted = 1;
            *pc += 1;
            return 7;

        default:
            printf("Unimplemented opcode %02X at %04X\n", opcode, *pc);
            exit(1);
    }

    return 0;
}