/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file filter.c
 * @brief Filter implementations (one-pole and 4-pole ladder)
 */

#include "simplejuno/dsp.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ========================================================================
 * One-Pole Filter (for HPF)
 * ======================================================================== */

void sj_onepole_init(SJOnePoleFilter* filter, float sample_rate)
{
    filter->z1 = 0.0f;
    filter->x1 = 0.0f;
    filter->cutoff = 1000.0f;
    filter->sample_rate = sample_rate;
}

void sj_onepole_set_cutoff(SJOnePoleFilter* filter, float cutoff)
{
    filter->cutoff = sj_clamp(cutoff, 1.0f, filter->sample_rate * 0.5f);
}

float sj_onepole_process_lpf(SJOnePoleFilter* filter, float input)
{
    /* Simple one-pole lowpass filter
     * b = 2 - cos(2*pi*fc/fs) - sqrt((2 - cos(2*pi*fc/fs))^2 - 1)
     * y[n] = b*x[n] + (1-b)*y[n-1]
     */
    float omega = 2.0f * M_PI * filter->cutoff / filter->sample_rate;
    float cos_omega = cosf(omega);
    float b = 2.0f - cos_omega - sqrtf((2.0f - cos_omega) * (2.0f - cos_omega) - 1.0f);

    float output = b * input + (1.0f - b) * filter->z1;
    filter->z1 = output;

    return output;
}

float sj_onepole_process_hpf(SJOnePoleFilter* filter, float input)
{
    /* One-pole highpass filter
     * y[n] = α * (y[n-1] + x[n] - x[n-1])
     * where α = 1 / (1 + 2πfc/fs) ≈ 1 - 2πfc/fs for small fc/fs
     */
    float omega = 2.0f * M_PI * filter->cutoff / filter->sample_rate;
    float alpha = 1.0f / (1.0f + omega);

    float output = alpha * (filter->z1 + input - filter->x1);
    filter->z1 = output;
    filter->x1 = input;

    return output;
}

/* ========================================================================
 * 4-Pole Ladder Filter (Moog-style, for VCF)
 * Based on Antti Huovilainen's improved model
 * ======================================================================== */

static inline float tanh_approx(float x)
{
    /* Fast tanh approximation for soft clipping
     * Good enough for audio, much faster than tanh()
     */
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

void sj_ladder_init(SJLadderFilter* filter, float sample_rate)
{
    memset(filter->stage, 0, sizeof(filter->stage));
    memset(filter->stageTanh, 0, sizeof(filter->stageTanh));
    filter->cutoff = 1000.0f;
    filter->resonance = 0.0f;
    filter->sample_rate = sample_rate;
}

void sj_ladder_set_cutoff(SJLadderFilter* filter, float cutoff)
{
    filter->cutoff = sj_clamp(cutoff, 10.0f, filter->sample_rate * 0.45f);
}

void sj_ladder_set_resonance(SJLadderFilter* filter, float resonance)
{
    /* Resonance from 0.0 to 1.0 (1.0 = self-oscillation) */
    filter->resonance = sj_clamp(resonance, 0.0f, 1.0f);
}

float sj_ladder_process(SJLadderFilter* filter, float input)
{
    /* Calculate filter coefficients */
    float fc = filter->cutoff;
    float omega = M_PI * fc / filter->sample_rate;

    /* Clamp omega to stable range (< π/2 to avoid tan() issues) */
    if (omega > 1.4f) omega = 1.4f;

    float g = tanf(omega);

    /* Normalize g for stability - limit to prevent runaway */
    g = g / (1.0f + g);  /* This keeps g < 1.0 */

    /* Resonance feedback */
    float res_amount = filter->resonance * 4.0f;
    float feedback = filter->stage[3] * res_amount;

    /* Input with resonance feedback */
    float in = input - feedback;

    /* Clamp input to prevent instability */
    if (in > 10.0f) in = 10.0f;
    if (in < -10.0f) in = -10.0f;

    /* Process 4 cascaded one-pole stages */
    for (int i = 0; i < 4; i++) {
        /* Get input for this stage */
        float stage_in = (i == 0) ? in : filter->stage[i - 1];

        /* One-pole lowpass: y[n] = y[n-1] + g * (x[n] - y[n-1]) */
        float v = (stage_in - filter->stage[i]) * g;
        float new_val = filter->stage[i] + v;

        /* Soft clipping to prevent runaway */
        if (new_val > 10.0f) new_val = 10.0f;
        if (new_val < -10.0f) new_val = -10.0f;

        filter->stage[i] = new_val;
    }

    /* Output is the last stage */
    return filter->stage[3];
}
