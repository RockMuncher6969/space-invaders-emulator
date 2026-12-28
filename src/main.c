#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "SDL3/SDL.h"
#include "SDL3_mixer/SDL_mixer.h"
#include "types.h"
#include "i8080.h"

typedef struct sfx_s {
    MIX_Track* ufo_move_track;
    SDL_PropertiesID ufo_move_properties;

    MIX_Audio* ufo_move_sfx;
    MIX_Audio* shoot_sfx;
    MIX_Audio* ship_destroy_sfx;
    MIX_Audio* invader_kill_sfx;
    MIX_Audio* move4_sfx;
    MIX_Audio* move3_sfx;
    MIX_Audio* move2_sfx;
    MIX_Audio* move1_sfx;
    MIX_Audio* ufo_destroy_sfx;
    MIX_Audio* life_sfx;

    bool ufo_move_enabled;
    bool shoot_enabled;
    bool ship_destroy_enabled;
    bool invader_kill_enabled;
    bool move4_enabled;
    bool move3_enabled;
    bool move2_enabled;
    bool move1_enabled;
    bool ufo_destroy_enabled;
    bool life_enabled;
} sfx_t;

void init_sfx(sfx_t* sfx, MIX_Mixer* mixer) {
    sfx->ufo_move_sfx = MIX_LoadAudio(mixer, "sfx/0.wav", false);
    sfx->ufo_move_track = MIX_CreateTrack(mixer);
    MIX_SetTrackAudio(sfx->ufo_move_track, sfx->ufo_move_sfx);
    sfx->ufo_move_properties = SDL_CreateProperties();
    SDL_SetNumberProperty(sfx->ufo_move_properties, MIX_PROP_PLAY_LOOPS_NUMBER, -1);

    sfx->shoot_sfx = MIX_LoadAudio(mixer, "sfx/1.wav", false);
    sfx->ship_destroy_sfx = MIX_LoadAudio(mixer, "sfx/2.wav", false);
    sfx->invader_kill_sfx = MIX_LoadAudio(mixer, "sfx/3.wav", false);
    sfx->move4_sfx = MIX_LoadAudio(mixer, "sfx/4.wav", false);
    sfx->move3_sfx = MIX_LoadAudio(mixer, "sfx/5.wav", false);
    sfx->move2_sfx = MIX_LoadAudio(mixer, "sfx/6.wav", false);
    sfx->move1_sfx = MIX_LoadAudio(mixer, "sfx/7.wav", false);
    sfx->ufo_destroy_sfx = MIX_LoadAudio(mixer, "sfx/8.wav", false);
    sfx->life_sfx = MIX_LoadAudio(mixer, "sfx/9.wav", false);

    sfx->ufo_move_enabled = false;
    sfx->shoot_enabled = false;
    sfx->ship_destroy_enabled = false;
    sfx->invader_kill_enabled = false;
    sfx->move4_enabled = false;
    sfx->move3_enabled = false;
    sfx->move2_enabled = false;
    sfx->move1_enabled = false;
    sfx->ufo_destroy_enabled = false;
    sfx->life_enabled = false;
}

void free_sfx(sfx_t* sfx) {
    MIX_DestroyTrack(sfx->ufo_move_track);
    MIX_DestroyAudio(sfx->shoot_sfx);
    MIX_DestroyAudio(sfx->ship_destroy_sfx);
    MIX_DestroyAudio(sfx->invader_kill_sfx);
    MIX_DestroyAudio(sfx->move4_sfx);
    MIX_DestroyAudio(sfx->move3_sfx);
    MIX_DestroyAudio(sfx->move2_sfx);
    MIX_DestroyAudio(sfx->move1_sfx);
    MIX_DestroyAudio(sfx->ufo_destroy_sfx);
    MIX_DestroyAudio(sfx->life_sfx);
}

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

static void sound_check(uint8_t port, uint8_t bit, MIX_Audio* audio, bool* sound_enabled, MIX_Mixer* mixer) {
    if ((port >> bit) & 0x01) {
        if (!*sound_enabled) {
            *sound_enabled = true;
            MIX_PlayAudio(mixer, audio);
        }
    } else {
        *sound_enabled = false;
    }
}

static void sound(port_t* ports, sfx_t* sfx, MIX_Mixer* mixer) {
    if ((ports->out3) & 0x01) {
        if (!sfx->ufo_move_enabled) {
            sfx->ufo_move_enabled = true;
            MIX_PlayTrack(sfx->ufo_move_track, sfx->ufo_move_properties);
        }
    } else {
        sfx->ufo_move_enabled = false;
        MIX_StopTrack(sfx->ufo_move_track, 0);
    }

    sound_check(ports->out3, 1, sfx->shoot_sfx, &sfx->shoot_enabled, mixer);
    sound_check(ports->out3, 2, sfx->ship_destroy_sfx, &sfx->ship_destroy_enabled, mixer);
    sound_check(ports->out3, 3, sfx->invader_kill_sfx, &sfx->invader_kill_enabled, mixer);
    sound_check(ports->out3, 4, sfx->life_sfx, &sfx->life_enabled, mixer);
    sound_check(ports->out5, 0, sfx->move1_sfx, &sfx->move1_enabled, mixer);
    sound_check(ports->out5, 1, sfx->move2_sfx, &sfx->move2_enabled, mixer);
    sound_check(ports->out5, 2, sfx->move3_sfx, &sfx->move3_enabled, mixer);
    sound_check(ports->out5, 3, sfx->move4_sfx, &sfx->move4_enabled, mixer);
    sound_check(ports->out5, 4, sfx->ufo_destroy_sfx, &sfx->ufo_destroy_enabled, mixer);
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

    if (!MIX_Init()) {
        perror("Failed to initialize SDL3_mixer");
        return 1;
    }

    MIX_Mixer* mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (mixer == NULL) {
        perror("Mixer failed to load");
        return 1;
    }
    sfx_t sfx;
    init_sfx(&sfx, mixer);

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
            sound(&ports, &sfx, mixer);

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
    free_sfx(&sfx);
    MIX_DestroyMixer(mixer);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}