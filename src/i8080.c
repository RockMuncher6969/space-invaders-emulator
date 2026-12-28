#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

#include "types.h"
#include "i8080.h"

static bool test_mode = false;

/**
 * @brief Checks the number of bits switched on, and returns based on whether they are odd or even
 * @param num The number to check
 * @return int: 1 for even, 0 for odd
 */
static int check_parity(uint8_t num) {
    int count = 0;
    for (int i = 0; i < 8; i++) {
        if ((num & 0x1) == 1) { count++; }
        num >>= 1;
    }
    return count % 2 == 0;
}

/**
 * @brief Writes a value to memory at a given location
 * @param memory The memory to write to
 * @param location The location in memory
 * @param value The value to write
 * @return void
 */
static void mem_write(uint8_t* memory, uint16_t location, uint8_t value) {
    if (location <= 0x1FFF && !test_mode) { return; }
    if (location >= 0x4000 && !test_mode) { location = 0x2000 | (location & 0x1FFF); }
    memory[location] = value;
}

/**
 * @brief Reads memory at a given location, and wraps if specified location is too large
 * @param memory The memory to read from
 * @param location The location in memory
 * @return uint8_t: The value read
 */
static uint8_t mem_read(uint8_t* memory, uint16_t location) {
    if (location >= 0x4000 && !test_mode) { location = 0x2000 | (location & 0x1FFF); }
    return memory[location];
}

/**
 * @brief Returns a 16 bit value from memory in little endian order
 * e.g. If the bytes being read are 08 and 5F, it will return 5F08
 * @param memory The memory to read from
 * @param pc The program counter
 * @return uint16_t: The 16 bit value
 */
static uint16_t fetch_16(uint8_t* memory, uint16_t pc) {
    uint8_t low = mem_read(memory, pc + 1);
    uint8_t high = mem_read(memory, pc + 2);
    return (high << 8) | low;
}

/**
 * @brief Pushes a 16 bit value to the stack, and decreases the stack pointer by two bytes
 * @param memory The memory to write to
 * @param value The value to push
 * @param sp The stack pointer
 * @return void
 */
static void push_16(uint8_t* memory, uint16_t value, uint16_t* sp) {
    *sp -= 2;
    mem_write(memory, *sp + 1, (value >> 8));
    mem_write(memory, *sp, (value & 0xFF));
}

/**
 * @brief Pops a 16 bit value from the stack and increases the stack pointer by two bytes
 * @param memory The memory to read from
 * @param sp The stack pointer
 * @return uint16_t: The 16 bit value
 */
static uint16_t pop_16(uint8_t* memory, uint16_t* sp) {
    uint8_t low = mem_read(memory, *sp);
    uint8_t high = mem_read(memory, *sp+1);
    *sp += 2;
    return (high << 8) | low;
}

/**
 * @brief Opcode that increments a value
 * @param value The value to increment
 * @param status The status to set
 * @return void
 */
static void inr(uint8_t* value, status_t* status) {
    *value += 1;
    status->S = (*value & 0x80) != 0;
    status->Z = *value == 0;
    status->A = (*value & 0x0F) == 0;
    status->P = check_parity(*value);
}

/**
 * @brief Opcode that decrements a value
 * @param value The value to decrement
 * @param status The status to set
 * @return void
 */
static void dcr(uint8_t* value, status_t* status) {
    *value -= 1;
    status->S = (*value & 0x80) != 0;
    status->Z = *value == 0;
    status->A = (*value & 0x0F) != 0x0F;
    status->P = check_parity(*value);
}

/**
 * @brief Opcode that moves the value of src into dest
 * @param dest The destination value
 * @param src The source value
 * @param pc The program counter
 * @return int: The number of clock cycles
 */
static int mov(uint8_t* dest, uint8_t src, uint16_t* pc) {
    *dest = src;
    *pc += 1;
    return 5;
}

/**
 * @brief Opcode helper specifically for MOV M,X, that moves a value into a location in memory
 * @param memory The memory to write into
 * @param src The value to write to memory
 * @param reg The list of registers
 * @param pc The program counter
 * @return int: The number of clock cycles
 */
static int mov_m(uint8_t* memory, uint8_t src, registers_t* reg, uint16_t* pc) {
    uint16_t addr = (reg->H << 8) | reg->L;
    mem_write(memory, addr, src);
    *pc += 1;
    return 7;
}

/**
 * @brief Opcode that adds register A with a value and a carry, and sets a status depending on the result
 * @param value The value to compare with
 * @param carry The carry value
 * @param pc The program counter
 * @param reg The list of registers
 * @param status The status to set
 * @return int: The number of clock cycles
 */
static int add(uint8_t value, uint8_t carry, uint16_t* pc, registers_t* reg, status_t* status) {
    uint16_t result = reg->A + value + carry;
    status->A = ((reg->A & 0x0F) + (value & 0x0F) + carry) > 0x0F;
    status->C = result > 0xFF;
    reg->A = result & 0xFF;
    status->S = (reg->A & 0x80) != 0;
    status->Z = reg->A == 0;
    status->P = check_parity(reg->A);
    *pc += 1;
    return 4;
}

/**
 * @brief Opcode that subtracts register A with a value and a borrow, and sets a status depending on the result
 * @param value The value to compare with
 * @param borrow The borrow value
 * @param pc The program counter
 * @param reg The list of registers
 * @param status The status to set
 * @return int: The number of clock cycles
 */
static int sub(uint8_t value, uint8_t borrow, uint16_t* pc, registers_t* reg, status_t* status) {
    uint16_t result = reg->A - value - borrow;
    status->A = (reg->A & 0x0F) >= (value & 0x0F) + borrow;
    status->C = result > reg->A;
    reg->A = result & 0xFF;
    status->S = (reg->A & 0x80) != 0;
    status->Z = reg->A == 0;
    status->P = check_parity(reg->A);
    *pc += 1;
    return 4;
}

/**
 * @brief Opcode that and's register A with a value and sets the status based on the result
 * @param value The value to compare with
 * @param status The status to set
 * @param reg The list of registers
 * @param pc The program counter
 * @return int: The number of clock cycles
 */
static int and(uint8_t value, status_t* status, registers_t* reg, uint16_t* pc) {
    status->A = ((reg->A | value) & 0x08) != 0;
    reg->A &= value;
    status->S = (reg->A & 0x80) != 0;
    status->Z = reg->A == 0;
    status->P = check_parity(reg->A);
    status->C = 0;
    *pc += 1;
    return 4;
}

/**
 * @brief Opcode that xor's register A with a value and sets the status based on the result
 * @param value The value to compare with
 * @param status The status to set
 * @param reg The list of registers
 * @param pc The program counter
 * @return int: The number of clock cycles
 */
static int xor(uint8_t value, status_t* status, registers_t* reg, uint16_t* pc) {
    reg->A ^= value;
    status->S = (reg->A & 0x80) != 0;
    status->Z = reg->A == 0;
    status->P = check_parity(reg->A);
    status->C = 0;
    status->A = 0;
    *pc += 1;
    return 4;
}

/**
 * @brief Opcode that or's register A with a value and sets the status based on the result
 * @param value The value to compare with
 * @param status The status to set
 * @param reg The list of registers
 * @param pc The program counter
 * @return int: The number of clock cycles
 */
static int or(uint8_t value, status_t* status, registers_t* reg, uint16_t* pc) {
    reg->A |= value;
    status->S = (reg->A & 0x80) != 0;
    status->Z = reg->A == 0;
    status->P = check_parity(reg->A);
    status->C = 0;
    status->A = 0;
    *pc += 1;
    return 4;
}

/**
 * @brief Opcode that compares a value with the A register and sets the status depending on the result
 * @param value The value to compare with
 * @param Status The status to set
 * @param reg The list of registers
 * @param pc The program counter
 * @return int: The number of clock cycles
 */
static int cmp(uint8_t value, status_t* status, registers_t* reg, uint16_t* pc) {
    uint8_t comparison = reg->A - value;
    status->S = (comparison & 0x80) != 0;
    status->Z = comparison == 0;
    status->A = (reg->A & 0x0F) >= (value & 0x0F);
    status->P = check_parity(comparison);
    status->C = reg->A < value;
    *pc += 1;
    return 4;
}

/**
 * @brief Used to handle the interrupt logic present in the i8080
 * should be called twice per frame
 * @param memory The memory to read from
 * @param pc The program counter
 * @param sp The stack pointer
 * @param status The status struct
 * @param vector The location for pc to jump to
 * @return int: The number of cycles the interrupt takes
 */
int interrupt(uint8_t* memory, uint16_t* pc, uint16_t* sp, status_t* status, uint16_t vector) {
    if (status->interrupt == 0) { return 0; }

    status->interrupt = 0;
    status->halted = 0;
    push_16(memory, *pc, sp);
    *pc = vector;
    return 11;
}

/**
 * @brief Read the program counter, run an opcode, and increase the program counter
 * @param memory The memory to read from
 * @param pc The program counter
 * @param sp The stack pointer
 * @param reg The list of registers
 * @param status The different flags and the halted variable
 * @param ports The list of ports
 * @return int: The number of cycles an opcode takes
 */
int read_pc(uint8_t* memory, uint16_t* pc, uint16_t* sp, registers_t* reg, status_t* status, port_t* ports) {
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

        
        //ADD opcodes
        case 0x87: return add(reg->A, 0, pc, reg, status); //ADD A
        case 0x80: return add(reg->B, 0, pc, reg, status); //ADD B
        case 0x81: return add(reg->C, 0, pc, reg, status); //ADD C
        case 0x82: return add(reg->D, 0, pc, reg, status); //ADD D
        case 0x83: return add(reg->E, 0, pc, reg, status); //ADD E
        case 0x84: return add(reg->H, 0, pc, reg, status); //ADD H
        case 0x85: return add(reg->L, 0, pc, reg, status); //ADD L
        case 0x86: { //ADD M
            uint16_t addr = (reg->H << 8) | reg->L;
            add(mem_read(memory, addr), 0, pc, reg, status);
            return 7;
        }

        
        //ADC opcodes
        case 0x8F: return add(reg->A, status->C, pc, reg, status); //ADC A
        case 0x88: return add(reg->B, status->C, pc, reg, status); //ADC B
        case 0x89: return add(reg->C, status->C, pc, reg, status); //ADC C
        case 0x8A: return add(reg->D, status->C, pc, reg, status); //ADC D
        case 0x8B: return add(reg->E, status->C, pc, reg, status); //ADC E
        case 0x8C: return add(reg->H, status->C, pc, reg, status); //ADC H
        case 0x8D: return add(reg->L, status->C, pc, reg, status); //ADC L
        case 0x8E: { //ADC M
            uint16_t addr = (reg->H << 8) | reg->L;
            add(mem_read(memory, addr), status->C, pc, reg, status);
            return 7;
        }


        //SUB opcodes
        case 0x97: return sub(reg->A, 0, pc, reg, status); //SUB A
        case 0x90: return sub(reg->B, 0, pc, reg, status); //SUB B
        case 0x91: return sub(reg->C, 0, pc, reg, status); //SUB C
        case 0x92: return sub(reg->D, 0, pc, reg, status); //SUB D
        case 0x93: return sub(reg->E, 0, pc, reg, status); //SUB E
        case 0x94: return sub(reg->H, 0, pc, reg, status); //SUB H
        case 0x95: return sub(reg->L, 0, pc, reg, status); //SUB L
        case 0x96: { //SUB M
            uint16_t addr = (reg->H << 8) | reg->L;
            sub(mem_read(memory, addr), 0, pc, reg, status);
            return 7;
        }

        //SBB opcodes
        case 0x9F: return sub(reg->A, status->C, pc, reg, status); //SBB A
        case 0x98: return sub(reg->B, status->C, pc, reg, status); //SBB B
        case 0x99: return sub(reg->C, status->C, pc, reg, status); //SBB C
        case 0x9A: return sub(reg->D, status->C, pc, reg, status); //SBB D
        case 0x9B: return sub(reg->E, status->C, pc, reg, status); //SBB E
        case 0x9C: return sub(reg->H, status->C, pc, reg, status); //SBB H
        case 0x9D: return sub(reg->L, status->C, pc, reg, status); //SBB L
        case 0x9E: { //SBB M
            uint16_t addr = (reg->H << 8) | reg->L;
            sub(mem_read(memory, addr), status->C, pc, reg, status);
            return 7;
        }


        //ANA opcodes
        case 0xA7: return and(reg->A, status, reg, pc); //ANA A
        case 0xA0: return and(reg->B, status, reg, pc); //ANA B
        case 0xA1: return and(reg->C, status, reg, pc); //ANA C
        case 0xA2: return and(reg->D, status, reg, pc); //ANA D
        case 0xA3: return and(reg->E, status, reg, pc); //ANA E
        case 0xA4: return and(reg->H, status, reg, pc); //ANA H
        case 0xA5: return and(reg->L, status, reg, pc); //ANA L
        case 0xA6: { //ANA M
            uint16_t addr = (reg->H << 8) | reg->L;
            and(mem_read(memory, addr), status, reg, pc);
            return 7;
        }


        //XRA opcodes
        case 0xAF: return xor(reg->A, status, reg, pc); //XRA A
        case 0xA8: return xor(reg->B, status, reg, pc); //XRA B
        case 0xA9: return xor(reg->C, status, reg, pc); //XRA C
        case 0xAA: return xor(reg->D, status, reg, pc); //XRA D
        case 0xAB: return xor(reg->E, status, reg, pc); //XRA E
        case 0xAC: return xor(reg->H, status, reg, pc); //XRA H
        case 0xAD: return xor(reg->L, status, reg, pc); //XRA L
        case 0xAE: { //XRA M
            uint16_t addr = (reg->H << 8) | reg->L;
            xor(mem_read(memory, addr), status, reg, pc);
            return 7;
        }


        //ORA opcodes
        case 0xB7: return or(reg->A, status, reg, pc); //ORA A
        case 0xB0: return or(reg->B, status, reg, pc); //ORA B
        case 0xB1: return or(reg->C, status, reg, pc); //ORA C
        case 0xB2: return or(reg->D, status, reg, pc); //ORA D
        case 0xB3: return or(reg->E, status, reg, pc); //ORA E
        case 0xB4: return or(reg->H, status, reg, pc); //ORA H
        case 0xB5: return or(reg->L, status, reg, pc); //ORA L
        case 0xB6: { //ORA M
            uint16_t addr = (reg->H << 8) | reg->L;
            or(mem_read(memory, addr), status, reg, pc);
            return 7;
        }


        //CMP opcodes
        case 0xBF: return cmp(reg->A, status, reg, pc); //CMP A
        case 0xB8: return cmp(reg->B, status, reg, pc); //CMP B
        case 0xB9: return cmp(reg->C, status, reg, pc); //CMP C
        case 0xBA: return cmp(reg->D, status, reg, pc); //CMP D
        case 0xBB: return cmp(reg->E, status, reg, pc); //CMP E
        case 0xBC: return cmp(reg->H, status, reg, pc); //CMP H
        case 0xBD: return cmp(reg->L, status, reg, pc); //CMP L
        case 0xBE: { //CMP M
            uint16_t addr = (reg->H << 8) | reg->L;
            cmp(mem_read(memory, addr), status, reg, pc);
            return 7;
        }


        //RNZ opcodes
        case 0xC0:
            if (status->Z == 0) {
                *pc = pop_16(memory, sp);
                return 11;
            }
            *pc += 1;
            return 5;


        //RNC opcodes
        case 0xD0:
            if (status->C == 0) {
                *pc = pop_16(memory, sp);
                return 11;
            }
            *pc += 1;
            return 5;
        

        //RPO opcodes
        case 0xE0:
            if (status->P == 0) {
                *pc = pop_16(memory, sp);
                return 11;
            }
            *pc += 1;
            return 5;
        

        //RP opcodes
        case 0xF0:
        if (status->S == 0) {
            *pc = pop_16(memory, sp);
            return 11;
        }
        *pc += 1;
        return 5;


        //POP opcodes
        case 0xC1: { //POP B
            uint16_t value = pop_16(memory, sp);
            reg->B = value >> 8;
            reg->C = value & 0xFF;
            *pc += 1;
            return 10;
        }
        case 0xD1: { //POP D
            uint16_t value = pop_16(memory, sp);
            reg->D = value >> 8;
            reg->E = value & 0xFF;
            *pc += 1;
            return 10;
        }
        case 0xE1: { //POP H
            uint16_t value = pop_16(memory, sp);
            reg->H = value >> 8;
            reg->L = value & 0xFF;
            *pc += 1;
            return 10;
        }
        case 0xF1: { //POP PSW
            uint16_t value = pop_16(memory, sp);
            reg->A = value >> 8;
            status->S = (value >> 7) & 1;
            status->Z = (value >> 6) & 1;
            status->A = (value >> 4) & 1;
            status->P = (value >> 2) & 1;
            status->C = value & 1;
            *pc += 1;
            return 10;
        }


        //JNZ opcodes
        case 0xC2:
            if (status->Z == 0) {
                *pc = fetch_16(memory, *pc);
                return 10;
            }
            *pc += 3;
            return 10;

            
        //JNC opcodes
        case 0xD2:
            if (status->C == 0) {
                *pc = fetch_16(memory, *pc);
                return 10;
            }
            *pc += 3;
            return 10;


        //JPO opcodes
        case 0xE2:
            if (status->P == 0) {
                *pc = fetch_16(memory, *pc);
                return 10;
            }
            *pc += 3;
            return 10;


        //JP opcodes
        case 0xF2:
            if (status->S == 0) {
                *pc = fetch_16(memory, *pc);
                return 10;
            }
            *pc += 3;
            return 10;


        //JMP opcodes
        case 0xC3: case 0xCB:
            *pc = fetch_16(memory, *pc);
            return 10;

        
        //OUT opcodes
        case 0xD3:
            switch(mem_read(memory, *pc + 1)) {
                case 0x02:
                    ports->out2 = reg->A & 0x07;
                    break;
                
                case 0x03:
                    ports->out3 = reg->A;
                    break;
                
                case 0x04:
                    ports->out4 = (reg->A << 8) | (ports->out4 >> 8);
                    break;
                
                case 0x05:
                    ports->out5 = reg->A;
                    break;
            }
            *pc += 2;
            return 10;
        
        
        //XTHL opcodes
        case 0xE3: {
            uint8_t hold_h = reg->H;
            uint8_t hold_l = reg->L;

            reg->L = mem_read(memory, *sp);
            reg->H = mem_read(memory, *sp + 1);

            mem_write(memory, *sp, hold_l);
            mem_write(memory, *sp + 1, hold_h);

            *pc += 1;
            return 18;
        }
        
        
        //DI opcodes
        case 0xF3:
            status->interrupt = 0;
            *pc += 1;
            return 4;


        //EI opcodes
        case 0xFB:
            status->interrupt = 1;
            *pc += 1;
            return 4;


        //CNZ opcodes
        case 0xC4:
            if (status->Z == 0) {
                push_16(memory, *pc + 3, sp);
                *pc = fetch_16(memory, *pc);
                return 17;
            }
            *pc += 3;
            return 11;
        

        //CNC opcodes
        case 0xD4:
            if (status->C == 0) {
                push_16(memory, *pc + 3, sp);
                *pc = fetch_16(memory, *pc);
                return 17;
            }
            *pc += 3;
            return 11;
        
        //CPO opcodes
        case 0xE4:
            if (status->P == 0) {
                push_16(memory, *pc + 3, sp);
                *pc = fetch_16(memory, *pc);
                return 17;
            }
            *pc += 3;
            return 11;


        //CP opcodes
        case 0xF4:
            if (status->S == 0) {
                push_16(memory, *pc + 3, sp);
                *pc = fetch_16(memory, *pc);
                return 17;
            }
            *pc += 3;
            return 11;
        
        
        //PUSH opcodes
        case 0xC5: { //PUSH B
            uint16_t value = (reg->B << 8) | reg->C;
            push_16(memory, value, sp);
            *pc += 1;
            return 11;
        }
        case 0xD5: { //PUSH D
            uint16_t value = (reg->D << 8) | reg->E;
            push_16(memory, value, sp);
            *pc += 1;
            return 11;
        }
        case 0xE5: { //PUSH H
            uint16_t value = (reg->H << 8) | reg->L;
            push_16(memory, value, sp);
            *pc += 1;
            return 11;
        }
        case 0xF5: { //PUSH PSW
            uint8_t status_val = 0;
            status_val |= status->C;
            status_val |= 0x1 << 1;
            status_val |= status->P << 2;
            status_val |= 0x0 << 3;
            status_val |= status->A << 4;
            status_val |= 0 << 5;
            status_val |= status->Z << 6;
            status_val |= status->S << 7;
            uint16_t value = (reg->A << 8) | status_val;
            push_16(memory, value, sp);
            *pc += 1;
            return 11;
        }


        //ADI opcodes
        case 0xC6:
            *pc += 1;
            add(mem_read(memory, *pc), 0, pc, reg, status);
            return 7;
        
        
        //ACI opcodes
        case 0xCE:
            *pc += 1;
            add(mem_read(memory, *pc), status->C, pc, reg, status);
            return 7;
        
        
        //SUI opcodes
        case 0xD6:
            *pc += 1;
            sub(mem_read(memory, *pc), 0, pc, reg, status);
            return 7;


        //SBI opcodes
        case 0xDE:
            *pc += 1;
            sub(mem_read(memory, *pc), status->C, pc, reg, status);
            return 7;
        
        
        //ANI opcodes
        case 0xE6:
            *pc += 1;
            and(mem_read(memory, *pc), status, reg, pc);
            return 7;
        
        
        //XRI opcodes
        case 0xEE:  
            *pc += 1;
            xor(mem_read(memory, *pc), status, reg, pc);
            return 7;

            
        //ORI opcodes
        case 0xF6:  
            *pc += 1;
            or(mem_read(memory, *pc), status, reg, pc);
            return 7;


        //CPI opcodes
        case 0xFE:  
            *pc += 1;
            cmp(mem_read(memory, *pc), status, reg, pc);
            return 7;
        
    
        //RST opcodes
        case 0xC7: case 0xCF: case 0xD7: case 0xDF:
        case 0xE7: case 0xEF: case 0xF7: case 0xFF:
            push_16(memory, *pc + 1, sp);
            *pc = opcode & 0x38;
            return 11;
        
        
        //RZ opcodes
        case 0xC8:
            *pc += 1;
            if (status->Z != 0) {
                *pc = pop_16(memory, sp);
                return 11;
            }
            return 5;


        //RC opcodes
        case 0xD8:
            *pc += 1;
            if (status->C != 0) {
                *pc = pop_16(memory, sp);
                return 11;
            }
            return 5;

            
        //RPE opcodes
        case 0xE8:
            *pc += 1;
            if (status->P != 0) {
                *pc = pop_16(memory, sp);
                return 11;
            }
            return 5;


        //RM opcodes
        case 0xF8:
            *pc += 1;
            if (status->S != 0) {
                *pc = pop_16(memory, sp);
                return 11;
            }
            return 5;
        

        //RET opcodes
        case 0xC9: case 0xD9:
            *pc = pop_16(memory, sp);
            return 10;


        //JZ opcodes
        case 0xCA:
        if (status->Z != 0) {
            *pc = fetch_16(memory, *pc);
            return 10;
        }
        *pc += 3;
        return 10;


        //JC opcodes
        case 0xDA:
        if (status->C != 0) {
            *pc = fetch_16(memory, *pc);
            return 10;
        }
        *pc += 3;
        return 10;

        
        //JPE opcodes
        case 0xEA:
        if (status->P != 0) {
            *pc = fetch_16(memory, *pc);
            return 10;
        }
        *pc += 3;
        return 10;


        //JM opcodes
        case 0xFA:
        if (status->S != 0) {
            *pc = fetch_16(memory, *pc);
            return 10;
        }
        *pc += 3;
        return 10;


        //CZ opcodes
        case 0xCC:
            *pc += 3;
            if (status->Z != 0) {
                push_16(memory, *pc, sp);
                *pc = fetch_16(memory, *pc - 3); 
                return 17;
            }
            return 11;


        //CC opcodes
        case 0xDC:
            *pc += 3;
            if (status->C != 0) {
                push_16(memory, *pc, sp);
                *pc = fetch_16(memory, *pc - 3); 
                return 17;
            }
            return 11;


        //CPE opcodes
        case 0xEC:
            *pc += 3;
            if (status->P != 0) {
                push_16(memory, *pc, sp);
                *pc = fetch_16(memory, *pc - 3); 
                return 17;
            }
            return 11;

        
        //CM opcodes
        case 0xFC:
            *pc += 3;
            if (status->S != 0) {
                push_16(memory, *pc, sp);
                *pc = fetch_16(memory, *pc - 3); 
                return 17;
            }
            return 11;


        //CALL opcodes
        case 0xCD: case 0xDD: case 0xED: case 0xFD:
            *pc += 3;
            push_16(memory, *pc, sp);
            *pc = fetch_16(memory, *pc - 3);
            return 17;
        
        
        //XCHG opcodes
        case 0xEB: {
            uint8_t hold_h = reg->H;
            uint8_t hold_l = reg->L;
            reg->H = reg->D;
            reg->L = reg->E;
            reg->D = hold_h;
            reg->E = hold_l;
            *pc += 1;
            return 4;
        }


        //IN opcodes
        case 0xDB:
            switch(mem_read(memory, *pc + 1)) {
                case 0x01:
                    reg->A = ports->in1;
                    break;
                
                case 0x02:
                    reg->A = ports->in2;
                    break;
                
                case 0x03:
                    reg->A = (ports->out4 >> (8 - ports->out2)) & 0xFF;
                    break;

            }
            *pc += 2;
            return 10;

        
        //PCHL opcodes
        case 0xE9:
            *pc = (reg->H << 8) | reg->L;
            return 5;
            
        
        case 0xF9:
            *sp = (reg->H << 8) | reg->L;
            *pc += 1;
            return 5;

        default:
            printf("Unimplemented opcode %02X at %04X\n", opcode, *pc);
            exit(1);
    }

    return 0;
}