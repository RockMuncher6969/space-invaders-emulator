#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "SDL3/SDL.h"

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
} status_t;

int check_parity(uint8_t num) {
    int count = 0;
    for (int i = 0; i < 8; i++) {
        if ((num & 0x1) == 1) { count++; }
        num >>= 1;
    }
    return count % 2 == 0;
}

int read_pc(uint8_t* memory, uint16_t* pc, registers_t* reg, status_t* status) {
    uint8_t opcode = memory[*pc];
    switch(opcode) {
        case 0x00:
            *pc += 1;
            return 4;
        
        case 0x01:
            reg->C = memory[*pc + 1];
            reg->B = memory[*pc + 2];
            *pc += 3;
            return 10;
        
        case 0x02: {
            uint16_t bc = reg->B << 8 | reg->C;
            memory[bc] = reg->A;
            *pc += 1;
            return 7;
        }
        
        case 0x03: {
            uint16_t bc = (reg->B << 8 | reg->C) + 1;
            reg->B = bc >> 8;
            reg->C = bc & 0xFF;
            *pc += 1;
            return 5;
        }
        
        case 0x04:
            reg->B += 1;
            status->S = (reg->B & 0x80) != 0;
            status->Z = reg->B == 0;
            status->A = (reg->B & 0x0F) == 0;
            status->P = check_parity(reg->B);
            *pc += 1;
            return 5;
        
        case 0x05:
            reg->B -= 1;
            status->S = (reg->B & 0x80) != 0;
            status->Z = reg->B == 0;
            status->A = (reg->B & 0x0F) != 0x0F;
            status->P = check_parity(reg->B);
            *pc += 1;
            return 5;

        case 0x06:
            reg->B = memory[*pc + 1];
            *pc += 2;
            return 7;

        case 0x07: {
            uint8_t carry = (reg->A >> 7);
            reg->A <<= 1;
            reg->A |= carry;
            status->C = carry;
            *pc += 1;
            return 4;
        }
        
        case 0x08:
            *pc += 1;
            return 4;
        
        case 0x09: {
            uint16_t bc = (reg->B << 8) | reg->C;
            uint16_t hl = (reg->H << 8) | reg->L;
            uint32_t total = bc + hl;
            reg->H = total >> 8;
            reg->L = total & 0xFF;
            status->C = total > 0xFFFF;
            *pc += 1;
            return 10;
        }
        
        case 0x0A: {
            uint16_t location = (reg->B << 8) | reg->C;
            reg->A = memory[location];
            *pc += 1;
            return 7;
        }
        
        case 0x0B: {
            uint16_t bc = ((reg->B << 8) | reg->C) - 1;
            reg->B = bc >> 8;
            reg->C = bc & 0xFF;
            *pc += 1;
            return 5;
        }
        
        case 0x0C:
            reg->C += 1;   
            status->S = (reg->C & 0x80) != 0;
            status->Z = reg->C == 0;
            status->A = (reg->C & 0x0F) == 0;
            status->P = check_parity(reg->C);
            *pc += 1;
            return 5;
        
        case 0x0D:
            reg->C -= 1;
            status->S = (reg->C & 0x80) != 0;
            status->Z = reg->C == 0;
            status->A = (reg->C & 0x0F) != 0x0F;
            status->P = check_parity(reg->C);
            *pc += 1;
            return 5;
        
        case 0x0E:
            reg->C = memory[*pc + 1];
            *pc += 2;
            return 7;
        
        case 0x0F: {
            uint8_t carry = reg->A & 0x01;
            reg->A >>= 1;
            reg->A |= carry << 7;
            status->C = carry;
            *pc += 1;
            return 4;
        }
    }
}

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        perror("Failed to initialize SDL3");
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Space Invaders", 512, 448, 0);
    if (window == NULL) {
        perror("Failed to create window");
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, 0);
    if (renderer == NULL) {
        perror("Failed to create renderer");
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    uint8_t memory[UINT16_MAX + 1] = {0};
    registers_t reg = {0};
    uint16_t pc = 0;
    uint16_t sp = 0;
    status_t status = {0};

    FILE* file = fopen("invaders/invaders.h", "rb");
    uint16_t file_size = 0;
    if (file == NULL) {
        perror("Failed to open invaders.h");
        goto file_error;
    }
    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    rewind(file);
    fread(memory, sizeof(uint8_t), file_size, file);
    fclose(file);

    file = fopen("invaders/invaders.g", "rb");
    if (file == NULL) {
        perror("Failed to open invaders.g");
        goto file_error;
    }
    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    rewind(file);
    fread(memory + 0x0800, sizeof(uint8_t), file_size, file);
    fclose(file);

    file = fopen("invaders/invaders.f", "rb");
    if (file == NULL) {
        perror("Failed to open invaders.f");
        goto file_error;
    }
    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    rewind(file);
    fread(memory + 0x1000, sizeof(uint8_t), file_size, file);
    fclose(file);

    file = fopen("invaders/invaders.e", "rb");
    if (file == NULL) {
        perror("Failed to open invaders.e");
        goto file_error;
    }
    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    rewind(file);
    fread(memory + 0x1800, sizeof(uint8_t), file_size, file);
    fclose(file);

    uint64_t prev_time = SDL_GetPerformanceCounter();
    double frequency = SDL_GetPerformanceFrequency();
    double refresh = 0.0f;
    const double clock_speed = 2000.0f * 1000.0f;

    SDL_Event event;
    while (true) {
        uint64_t curr_time = SDL_GetPerformanceCounter();
        double delta_time = (curr_time - prev_time) / frequency;
        prev_time = curr_time;

        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    goto quit;
            }
        }

        refresh += delta_time;
        if (refresh >= 1.0f/60.0f) {
            uint32_t cycles = 0;
            while (cycles < clock_speed / 60.0f) {
                cycles += read_pc(memory, &pc, &reg, &status);
            }

            refresh -= 1.0f/60.0f;
            SDL_SetRenderDrawColor(renderer, 0,0,0,255);
            SDL_RenderClear(renderer);

            SDL_RenderPresent(renderer);
        }
    }

    quit:
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;

    file_error:
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
}