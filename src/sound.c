#include "sound.h"

/**
 * @brief Initializes a sfx_t struct and loads all Space Invaders related sounds
 * @param sfx The sfx struct
 * @param mixer The mixer to load all audio into
 * @return void;
 */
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

/**
 * @brief Frees all data present in a sfx_t struct
 * @param sfx The sfx struct to free
 * @return void
 */
void free_sfx(sfx_t* sfx) {
    MIX_DestroyTrack(sfx->ufo_move_track);
    MIX_DestroyAudio(sfx->ufo_move_sfx);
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

/**
 * @brief Helper function for the sound() function, used to check
 * if a sound has already been played when a bit has been enabled
 * essentially stopping sound from infinitely looping
 * @param port The port to check
 * @param bit The bit to check
 * @param audio The audio to play
 * @param sound_enabled The boolean checking if sound has already been played
 * @param mixer The mixer to use
 * @return void
 */
void sound_check(uint8_t port, uint8_t bit, MIX_Audio* audio, bool* sound_enabled, MIX_Mixer* mixer) {
    if ((port >> bit) & 0x01) {
        if (!*sound_enabled) {
            *sound_enabled = true;
            MIX_PlayAudio(mixer, audio);
        }
    } else {
        *sound_enabled = false;
    }
}

/**
 * @brief Manages all sound present in Space Invaders
 * @param ports The port_t sruct to use
 * @param sfx The sfx_t struct to use
 * @param mixer The mixer to use
 * @return void
 */
void sound(port_t* ports, sfx_t* sfx, MIX_Mixer* mixer) {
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