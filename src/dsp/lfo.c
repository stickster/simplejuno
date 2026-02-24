/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file lfo.c
 * @brief Low-frequency oscillator implementation
 */

#include "simplejuno/dsp.h"
#include <math.h>

void sj_lfo_init(SJLFO* lfo, float sample_rate)
{
    lfo->phase = 0.0f;
    lfo->frequency = 1.0f;  /* 1 Hz default */
    lfo->sample_rate = sample_rate;
    lfo->is_triangle = true;
}

void sj_lfo_set_frequency(SJLFO* lfo, float freq)
{
    lfo->frequency = sj_clamp(freq, 0.01f, 20.0f);
}

void sj_lfo_set_waveform(SJLFO* lfo, bool is_triangle)
{
    lfo->is_triangle = is_triangle;
}

void sj_lfo_reset(SJLFO* lfo)
{
    lfo->phase = 0.0f;
}

float sj_lfo_process(SJLFO* lfo)
{
    float output;

    if (lfo->is_triangle) {
        /* Triangle wave: ramps from -1 to 1 and back */
        if (lfo->phase < 0.5f) {
            output = 4.0f * lfo->phase - 1.0f;
        } else {
            output = 3.0f - 4.0f * lfo->phase;
        }
    } else {
        /* Square wave */
        output = (lfo->phase < 0.5f) ? 1.0f : -1.0f;
    }

    /* Advance phase */
    float phase_inc = lfo->frequency / lfo->sample_rate;
    lfo->phase += phase_inc;
    if (lfo->phase >= 1.0f) {
        lfo->phase -= 1.0f;
    }

    return output;
}
