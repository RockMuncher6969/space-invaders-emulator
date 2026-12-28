#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "SDL3/SDL.h"
#include "SDL3_mixer/SDL_mixer.h"
#include "types.h"

/**
 * A struct that holds all sound effect present in space invaders
 */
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

void init_sfx(sfx_t* sfx, MIX_Mixer* mixer);
void free_sfx(sfx_t* sfx);
void sound_check(uint8_t port, uint8_t bit, MIX_Audio* audio, bool* sound_enabled, MIX_Mixer* mixer);
void sound(port_t* ports, sfx_t* sfx, MIX_Mixer* mixer);