/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file dsp.h
 * @brief DSP primitives for JUNO-60 synthesis
 */

#ifndef SIMPLEJUNO_DSP_H
#define SIMPLEJUNO_DSP_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Oscillator types
 */
typedef enum {
    OSC_SAWTOOTH,
    OSC_PULSE,
    OSC_SUB,
    OSC_NOISE
} SJOscType;

/**
 * @brief Oscillator state
 */
typedef struct {
    float phase;                /* Current phase (0.0 to 1.0) */
    float frequency;            /* Frequency in Hz */
    float sample_rate;          /* Sample rate */
    float pulse_width;          /* Pulse width (0.0 to 1.0) */
    float last_output;          /* For polyBLEP */
} SJOscillator;

/**
 * @brief ADSR envelope state
 */
typedef struct {
    enum {
        ENV_IDLE,
        ENV_ATTACK,
        ENV_DECAY,
        ENV_SUSTAIN,
        ENV_RELEASE
    } state;

    float level;                /* Current envelope level */
    float attack_rate;          /* Attack rate */
    float decay_rate;           /* Decay rate */
    float sustain_level;        /* Sustain level (0.0 to 1.0) */
    float release_rate;         /* Release rate */
    float sample_rate;          /* Sample rate */
} SJEnvelope;

/**
 * @brief LFO state
 */
typedef struct {
    float phase;                /* Current phase (0.0 to 1.0) */
    float frequency;            /* Frequency in Hz */
    float sample_rate;          /* Sample rate */
    bool is_triangle;           /* Triangle (true) or square (false) */
} SJLFO;

/**
 * @brief Simple one-pole filter state
 */
typedef struct {
    float z1;                   /* Previous output */
    float x1;                   /* Previous input */
    float cutoff;               /* Cutoff frequency (Hz) */
    float sample_rate;          /* Sample rate */
} SJOnePoleFilter;

/**
 * @brief 4-pole ladder filter state (for VCF)
 */
typedef struct {
    float stage[4];             /* Four filter stages */
    float stageTanh[3];         /* Tanh  saturators */
    float cutoff;               /* Cutoff frequency (Hz) */
    float resonance;            /* Resonance (0.0 to 1.0) */
    float sample_rate;          /* Sample rate */
} SJLadderFilter;

/* Oscillator functions */
void sj_osc_init(SJOscillator* osc, float sample_rate);
void sj_osc_set_frequency(SJOscillator* osc, float freq);
void sj_osc_set_pulse_width(SJOscillator* osc, float pw);
void sj_osc_reset(SJOscillator* osc);
float sj_osc_process_saw(SJOscillator* osc);
float sj_osc_process_pulse(SJOscillator* osc);
float sj_osc_process_sub(SJOscillator* osc);
float sj_osc_process_noise(void);

/* Envelope functions */
void sj_env_init(SJEnvelope* env, float sample_rate);
void sj_env_set_adsr(SJEnvelope* env, float attack, float decay, float sustain, float release);
void sj_env_gate_on(SJEnvelope* env);
void sj_env_gate_off(SJEnvelope* env);
float sj_env_process(SJEnvelope* env);
bool sj_env_is_active(const SJEnvelope* env);

/* LFO functions */
void sj_lfo_init(SJLFO* lfo, float sample_rate);
void sj_lfo_set_frequency(SJLFO* lfo, float freq);
void sj_lfo_set_waveform(SJLFO* lfo, bool is_triangle);
void sj_lfo_reset(SJLFO* lfo);
float sj_lfo_process(SJLFO* lfo);

/* Filter functions */
void sj_onepole_init(SJOnePoleFilter* filter, float sample_rate);
void sj_onepole_set_cutoff(SJOnePoleFilter* filter, float cutoff);
float sj_onepole_process_lpf(SJOnePoleFilter* filter, float input);
float sj_onepole_process_hpf(SJOnePoleFilter* filter, float input);

void sj_ladder_init(SJLadderFilter* filter, float sample_rate);
void sj_ladder_set_cutoff(SJLadderFilter* filter, float cutoff);
void sj_ladder_set_resonance(SJLadderFilter* filter, float resonance);
float sj_ladder_process(SJLadderFilter* filter, float input);

/* Chorus effect (opaque type, defined in chorus.c) */
typedef struct SJChorus SJChorus;

SJChorus* sj_chorus_new(float sample_rate);
void sj_chorus_free(SJChorus* chorus);
void sj_chorus_set_enabled(SJChorus* chorus, bool chorus1, bool chorus2);
void sj_chorus_process(SJChorus* chorus, float input_left, float input_right,
                       float* output_left, float* output_right);

/* Utility functions */
float sj_midi_to_freq(uint8_t note);
float sj_clamp(float value, float min, float max);
float sj_lerp(float a, float b, float t);

#ifdef __cplusplus
}
#endif

#endif /* SIMPLEJUNO_DSP_H */
