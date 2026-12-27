#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "SDL3/SDL.h"
#include "types.h"
#include "i8080.h"

static void load_space_invaders(uint8_t* memory, SDL_Window* window, SDL_Renderer* renderer) {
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
    return;

    file_error:
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    exit(1);
}

static inline void load_test(uint8_t* memory, SDL_Window* window, SDL_Renderer* renderer, uint16_t* pc) {
    FILE* file = fopen("TST8080.COM", "rb");
    if (file == NULL) {
        perror("Failed to open TST8080.COM");
        goto file_error;
    }

    fseek(file, 0, SEEK_END);
    uint16_t file_size = ftell(file);
    rewind(file);
    fread(memory + 0x100, sizeof(uint8_t), file_size, file);
    fclose(file);

    *pc = 0x100;
    return;

    file_error:
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    exit(1);
}

static void render(SDL_Renderer* renderer, SDL_Texture* texture, uint8_t* memory) {
    uint32_t pixels [256 * 224];

    for (int i = 0; i < 256 * 224; i++) {
        int on = (memory[0x2400 + i / 8] >> (i % 8)) & 1;
        pixels[i] = on ? 0xFFFFFFFF : 0xFF000000;
    }

    SDL_UpdateTexture(texture, NULL, pixels, 256 * sizeof(uint32_t));

    SDL_SetRenderDrawColor(renderer, 0,0,0,0);
    SDL_RenderClear(renderer);
    SDL_FRect dest_rect = { -32,32, 512,448 };
    SDL_RenderTextureRotated(renderer, texture, NULL, &dest_rect, -90.0f, NULL, SDL_FLIP_NONE);
    SDL_RenderPresent(renderer);
}

static void input(port_t* ports) {
    const bool* keys = SDL_GetKeyboardState(NULL);
    if (keys[SDL_SCANCODE_C]) { ports->in1 |= 0x01; } //Add credit
    if (keys[SDL_SCANCODE_2]) { ports->in1 |= 0x01 << 1; } //2P start
    if (keys[SDL_SCANCODE_1]) { ports->in1 |= 0x01 << 2; } //1P start
    if (keys[SDL_SCANCODE_SPACE]) { ports->in1 |= 0x01 << 4; ports->in2 |= 0x01 << 4; } //Shoot
    if (keys[SDL_SCANCODE_A]) { ports->in1 |= 0x01 << 5; ports->in2 |= 0x01 << 5; } //Left
    if (keys[SDL_SCANCODE_D]) { ports->in1 |= 0x01 << 6; ports->in2 |= 0x01 << 6; } //Right
}

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        perror("Failed to initialize SDL3");
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Space Invaders", 448, 512, 0);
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
    port_t ports = {0};

    load_space_invaders(memory, window, renderer);
    //load_test(memory, window, renderer, &pc);

    uint64_t prev_time = SDL_GetPerformanceCounter();
    double frequency = SDL_GetPerformanceFrequency();
    double refresh = 0.0f;
    const double clock_speed = 2000.0f * 1000.0f;

    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 256, 224);
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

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
            ports.in1 = 0x08; //Bit 3 of in1 is always 1
            ports.in2 = 0x00;
            input(&ports);

            uint32_t max_cycles = clock_speed / 60.0f;
            uint32_t cycles = 0;
            while (cycles < max_cycles / 2) {
                cycles += read_pc(memory, &pc, &sp, &reg, &status, &ports);
            }
            cycles += interrupt(memory, &pc, &sp, &status, 0x08);

            while (cycles < max_cycles) {
                cycles += read_pc(memory, &pc, &sp, &reg, &status, &ports);
            }
            cycles += interrupt(memory, &pc, &sp, &status, 0x10);

            refresh -= 1.0f/60.0f;
            render(renderer, texture, memory);
        }
    }

    quit:
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}