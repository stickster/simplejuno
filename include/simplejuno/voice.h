/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file voice.h
 * @brief Voice management for JUNO-60 polyphony
 */

#ifndef SIMPLEJUNO_VOICE_H
#define SIMPLEJUNO_VOICE_H

#include "dsp.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SJ_MAX_VOICES 6

/**
 * @brief Single synthesizer voice
 *
 * Each voice contains all the components needed for one note
 */
typedef struct {
    /* Voice state */
    bool active;
    uint8_t note;               /* MIDI note number */
    uint8_t velocity;           /* MIDI velocity */
    uint32_t trigger_time;      /* For voice stealing */

    /* Oscillators */
    SJOscillator osc_saw;
    SJOscillator osc_pulse;
    SJOscillator osc_sub;

    /* Envelope */
    SJEnvelope env;

    /* Filters (per-voice for now, could be shared) */
    SJLadderFilter vcf;         /* Main resonant LPF */
    SJOnePoleFilter hpf;        /* High-pass filter */
    SJOnePoleFilter vcf_simple; /* Simple LPF (temporary) */

} SJVoice;

/**
 * @brief Voice allocator state
 */
typedef struct {
    SJVoice voices[SJ_MAX_VOICES];
    uint32_t voice_counter;     /* For round-robin allocation */
} SJVoiceAllocator;

/* Voice allocator functions */
void sj_voice_allocator_init(SJVoiceAllocator* allocator, float sample_rate);
SJVoice* sj_voice_allocate(SJVoiceAllocator* allocator, uint8_t note, uint8_t velocity);
SJVoice* sj_voice_find_by_note(SJVoiceAllocator* allocator, uint8_t note);
void sj_voice_release(SJVoice* voice);
int sj_voice_count_active(const SJVoiceAllocator* allocator);

/* Single voice functions */
void sj_voice_init(SJVoice* voice, float sample_rate);
void sj_voice_trigger(SJVoice* voice, uint8_t note, uint8_t velocity);
void sj_voice_release_note(SJVoice* voice);
float sj_voice_process(SJVoice* voice, float lfo_value, const void* params);
bool sj_voice_is_active(const SJVoice* voice);

#ifdef __cplusplus
}
#endif

#endif /* SIMPLEJUNO_VOICE_H */
