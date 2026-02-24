/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file params.h
 * @brief JUNO-60 synthesizer parameters
 */

#ifndef SIMPLEJUNO_PARAMS_H
#define SIMPLEJUNO_PARAMS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief JUNO-60 parameter IDs
 *
 * These match the controls on the original JUNO-60 panel
 */
typedef enum {
    /* DCO Section */
    PARAM_LFO_RATE = 0,
    PARAM_LFO_DELAY,
    PARAM_DCO_LFO,              /* LFO modulation amount */
    PARAM_DCO_PWM,              /* Pulse width modulation */
    PARAM_DCO_PWM_MODE,         /* Manual or LFO */
    PARAM_DCO_NOISE,            /* Noise level */
    PARAM_DCO_SUB,              /* Sub oscillator level */

    /* Filter Section */
    PARAM_HPF_CUTOFF,           /* High-pass filter cutoff */
    PARAM_VCF_FREQ,             /* Low-pass filter cutoff */
    PARAM_VCF_RES,              /* Resonance */
    PARAM_VCF_ENV,              /* Envelope modulation amount */
    PARAM_VCF_LFO,              /* LFO modulation amount */
    PARAM_VCF_KYBD,             /* Keyboard tracking */

    /* VCA/Envelope Section */
    PARAM_ENV_A,                /* Attack */
    PARAM_ENV_D,                /* Decay */
    PARAM_ENV_S,                /* Sustain */
    PARAM_ENV_R,                /* Release */
    PARAM_VCA_LEVEL,            /* Master volume */

    /* Chorus Section */
    PARAM_CHORUS_I,             /* Chorus I enable */
    PARAM_CHORUS_II,            /* Chorus II enable */

    PARAM_COUNT                 /* Total number of parameters */
} SJParamID;

/**
 * @brief Parameter value ranges
 */
typedef struct {
    float min;
    float max;
    float default_val;
} SJParamRange;

/**
 * @brief Get parameter range for a given parameter ID
 */
const SJParamRange* sj_param_get_range(SJParamID param_id);

/**
 * @brief Get parameter name
 */
const char* sj_param_get_name(SJParamID param_id);

/**
 * @brief Normalize parameter value (0.0 to 1.0)
 */
float sj_param_normalize(SJParamID param_id, float value);

/**
 * @brief Denormalize parameter value (range to actual value)
 */
float sj_param_denormalize(SJParamID param_id, float normalized);

#ifdef __cplusplus
}
#endif

#endif /* SIMPLEJUNO_PARAMS_H */
