/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file params.c
 * @brief Parameter management for JUNO-60
 */

#include "simplejuno/params.h"
#include <stddef.h>
#include <math.h>

/* Parameter ranges matching JUNO-60 controls */
static const SJParamRange param_ranges[PARAM_COUNT] = {
    /* LFO */
    [PARAM_LFO_RATE]    = {0.1f, 10.0f, 2.0f},      /* 0.1Hz to 10Hz */
    [PARAM_LFO_DELAY]   = {0.0f, 5.0f, 0.0f},       /* 0 to 5 seconds */

    /* DCO */
    [PARAM_DCO_LFO]     = {0.0f, 1.0f, 0.0f},       /* Mod amount */
    [PARAM_DCO_PWM]     = {0.0f, 1.0f, 0.5f},       /* Pulse width */
    [PARAM_DCO_PWM_MODE] = {0.0f, 1.0f, 0.0f},      /* 0=manual, 1=LFO */
    [PARAM_DCO_NOISE]   = {0.0f, 1.0f, 0.0f},       /* Noise level */
    [PARAM_DCO_SUB]     = {0.0f, 1.0f, 0.0f},       /* Sub osc level */

    /* Filter */
    [PARAM_HPF_CUTOFF]  = {10.0f, 1000.0f, 10.0f},  /* HPF cutoff */
    [PARAM_VCF_FREQ]    = {10.0f, 12000.0f, 1000.0f}, /* LPF cutoff */
    [PARAM_VCF_RES]     = {0.0f, 1.0f, 0.0f},       /* Resonance */
    [PARAM_VCF_ENV]     = {0.0f, 1.0f, 0.5f},       /* Env mod */
    [PARAM_VCF_LFO]     = {0.0f, 1.0f, 0.0f},       /* LFO mod */
    [PARAM_VCF_KYBD]    = {0.0f, 1.0f, 0.0f},       /* Kbd tracking */

    /* Envelope */
    [PARAM_ENV_A]       = {0.001f, 3.0f, 0.01f},    /* Attack time */
    [PARAM_ENV_D]       = {0.001f, 3.0f, 0.5f},     /* Decay time */
    [PARAM_ENV_S]       = {0.0f, 1.0f, 0.7f},       /* Sustain level */
    [PARAM_ENV_R]       = {0.001f, 5.0f, 0.5f},     /* Release time */

    /* VCA */
    [PARAM_VCA_LEVEL]   = {0.0f, 1.0f, 0.8f},       /* Master volume */

    /* Chorus */
    [PARAM_CHORUS_I]    = {0.0f, 1.0f, 0.0f},       /* On/off */
    [PARAM_CHORUS_II]   = {0.0f, 1.0f, 0.0f},       /* On/off */
};

static const char* param_names[PARAM_COUNT] = {
    [PARAM_LFO_RATE]    = "LFO Rate",
    [PARAM_LFO_DELAY]   = "LFO Delay",
    [PARAM_DCO_LFO]     = "DCO LFO",
    [PARAM_DCO_PWM]     = "PWM",
    [PARAM_DCO_PWM_MODE] = "PWM Mode",
    [PARAM_DCO_NOISE]   = "Noise Level",
    [PARAM_DCO_SUB]     = "Sub Oscillator",
    [PARAM_HPF_CUTOFF]  = "HPF Cutoff",
    [PARAM_VCF_FREQ]    = "VCF Frequency",
    [PARAM_VCF_RES]     = "VCF Resonance",
    [PARAM_VCF_ENV]     = "VCF Envelope",
    [PARAM_VCF_LFO]     = "VCF LFO",
    [PARAM_VCF_KYBD]    = "VCF Keyboard",
    [PARAM_ENV_A]       = "Attack",
    [PARAM_ENV_D]       = "Decay",
    [PARAM_ENV_S]       = "Sustain",
    [PARAM_ENV_R]       = "Release",
    [PARAM_VCA_LEVEL]   = "VCA Level",
    [PARAM_CHORUS_I]    = "Chorus I",
    [PARAM_CHORUS_II]   = "Chorus II",
};

const SJParamRange* sj_param_get_range(SJParamID param_id)
{
    if (param_id >= 0 && param_id < PARAM_COUNT) {
        return &param_ranges[param_id];
    }
    return NULL;
}

const char* sj_param_get_name(SJParamID param_id)
{
    if (param_id >= 0 && param_id < PARAM_COUNT) {
        return param_names[param_id];
    }
    return "Unknown";
}

float sj_param_normalize(SJParamID param_id, float value)
{
    const SJParamRange* range = sj_param_get_range(param_id);
    if (!range) return 0.0f;

    if (range->max == range->min) return 0.0f;

    /* Use exponential scaling for filter frequency parameters (inverse of denormalize) */
    if (param_id == PARAM_VCF_FREQ || param_id == PARAM_HPF_CUTOFF) {
        /* Exponential: normalized = log(value/min) / log(max/min) */
        if (value <= range->min) return 0.0f;
        if (value >= range->max) return 1.0f;
        float ratio = range->max / range->min;
        float normalized = logf(value / range->min) / logf(ratio);
        return (normalized < 0.0f) ? 0.0f : (normalized > 1.0f) ? 1.0f : normalized;
    }

    /* Linear scaling for other parameters */
    float normalized = (value - range->min) / (range->max - range->min);
    return (normalized < 0.0f) ? 0.0f : (normalized > 1.0f) ? 1.0f : normalized;
}

float sj_param_denormalize(SJParamID param_id, float normalized)
{
    const SJParamRange* range = sj_param_get_range(param_id);
    if (!range) return 0.0f;

    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;

    /* Use exponential scaling for filter frequency parameters */
    if (param_id == PARAM_VCF_FREQ || param_id == PARAM_HPF_CUTOFF) {
        /* Exponential: freq = min * (max/min)^normalized */
        float ratio = range->max / range->min;
        return range->min * powf(ratio, normalized);
    }

    /* Linear scaling for other parameters */
    return range->min + normalized * (range->max - range->min);
}
