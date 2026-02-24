/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file oscillator.c
 * @brief DCO oscillator implementation with polyBLEP antialiasing
 */

#include "simplejuno/dsp.h"
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/**
 * @brief PolyBLEP residual for band-limited step
 *
 * This is used to remove aliasing from discontinuities
 * Reference: "Antialiasing Oscillators in Subtractive Synthesis" by Valimaki & Huovilainen
 */
static inline float poly_blep(float t, float dt)
{
    /* t is phase, dt is phase increment */
    if (t < dt) {
        t = t / dt;
        return t + t - t * t - 1.0f;
    } else if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

void sj_osc_init(SJOscillator* osc, float sample_rate)
{
    osc->phase = 0.0f;
    osc->frequency = 440.0f;
    osc->sample_rate = sample_rate;
    osc->pulse_width = 0.5f;
    osc->last_output = 0.0f;
}

void sj_osc_set_frequency(SJOscillator* osc, float freq)
{
    osc->frequency = freq;
}

void sj_osc_set_pulse_width(SJOscillator* osc, float pw)
{
    /* Clamp pulse width to avoid extreme values */
    osc->pulse_width = sj_clamp(pw, 0.05f, 0.95f);
}

void sj_osc_reset(SJOscillator* osc)
{
    osc->phase = 0.0f;
    osc->last_output = 0.0f;
}

float sj_osc_process_saw(SJOscillator* osc)
{
    float phase_inc = osc->frequency / osc->sample_rate;
    float output;

    /* Naive sawtooth: 2 * phase - 1 */
    output = 2.0f * osc->phase - 1.0f;

    /* Apply polyBLEP to remove aliasing at the discontinuity */
    output -= poly_blep(osc->phase, phase_inc);

    /* Advance phase */
    osc->phase += phase_inc;
    if (osc->phase >= 1.0f) {
        osc->phase -= 1.0f;
    }

    return output;
}

float sj_osc_process_pulse(SJOscillator* osc)
{
    float phase_inc = osc->frequency / osc->sample_rate;
    float output;

    /* Naive pulse wave */
    output = (osc->phase < osc->pulse_width) ? 1.0f : -1.0f;

    /* Apply polyBLEP at rising edge (phase = 0) */
    output += poly_blep(osc->phase, phase_inc);

    /* Apply polyBLEP at falling edge (phase = pulse_width) */
    float t = osc->phase - osc->pulse_width;
    if (t < 0.0f) {
        t += 1.0f;
    }
    output -= poly_blep(t, phase_inc);

    /* Advance phase */
    osc->phase += phase_inc;
    if (osc->phase >= 1.0f) {
        osc->phase -= 1.0f;
    }

    return output;
}

float sj_osc_process_sub(SJOscillator* osc)
{
    /* Sub-oscillator is a square wave at half the frequency */
    float phase_inc = osc->frequency / (2.0f * osc->sample_rate);
    float output;

    /* Square wave with fixed 50% duty cycle */
    output = (osc->phase < 0.5f) ? 1.0f : -1.0f;

    /* Apply polyBLEP */
    output += poly_blep(osc->phase, phase_inc);

    float t = osc->phase - 0.5f;
    if (t < 0.0f) {
        t += 1.0f;
    }
    output -= poly_blep(t, phase_inc);

    /* Advance phase (at half speed) */
    osc->phase += phase_inc;
    if (osc->phase >= 1.0f) {
        osc->phase -= 1.0f;
    }

    return output * 0.5f;  /* Attenuate sub-oscillator */
}

float sj_osc_process_noise(void)
{
    /* Simple white noise generator */
    return (float)rand() / (float)RAND_MAX * 2.0f - 1.0f;
}

/* Utility functions */

float sj_midi_to_freq(uint8_t note)
{
    /* MIDI note to frequency: f = 440 * 2^((n - 69) / 12) */
    return 440.0f * powf(2.0f, (float)(note - 69) / 12.0f);
}

float sj_clamp(float value, float min, float max)
{
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

float sj_lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}
