/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file envelope.c
 * @brief ADSR envelope generator implementation
 */

#include "simplejuno/dsp.h"
#include <math.h>
#include <stdio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Minimum envelope level to consider "off" */
#define ENV_MIN_LEVEL 0.0001f

void sj_env_init(SJEnvelope* env, float sample_rate)
{
    env->state = ENV_IDLE;
    env->level = 0.0f;
    env->attack_rate = 0.001f;
    env->decay_rate = 0.001f;
    env->sustain_level = 0.7f;
    env->release_rate = 0.001f;
    env->sample_rate = sample_rate;
}

void sj_env_set_adsr(SJEnvelope* env, float attack, float decay, float sustain, float release)
{
    /* Convert time in seconds to rate (change per sample)
     * For exponential envelopes, we use: level_new = level_old * (1 - rate)
     * We want the envelope to decay to ~0.1% (0.001) in the given time
     * So: 0.001 = (1 - rate)^(time * sample_rate)
     * rate = 1 - exp(ln(0.001) / (time * sample_rate))
     */

    /* Minimum time to avoid division by zero */
    const float min_time = 0.001f;  /* 1ms */

    attack = (attack < min_time) ? min_time : attack;
    decay = (decay < min_time) ? min_time : decay;
    release = (release < min_time) ? min_time : release;

    /* Use ln(0.001) = -6.9078 for envelope to reach 0.1% of target */
    const float ln_threshold = -6.9078f;

    env->attack_rate = 1.0f - expf(ln_threshold / (attack * env->sample_rate));
    env->decay_rate = 1.0f - expf(ln_threshold / (decay * env->sample_rate));
    env->sustain_level = sj_clamp(sustain, 0.0f, 1.0f);
    env->release_rate = 1.0f - expf(ln_threshold / (release * env->sample_rate));
}

void sj_env_gate_on(SJEnvelope* env)
{
    env->state = ENV_ATTACK;
}

void sj_env_gate_off(SJEnvelope* env)
{
    if (env->state != ENV_IDLE) {
        env->state = ENV_RELEASE;
    }
}

float sj_env_process(SJEnvelope* env)
{
    switch (env->state) {
        case ENV_IDLE:
            env->level = 0.0f;
            break;

        case ENV_ATTACK:
            /* Exponential rise to 1.0 */
            env->level += (1.0f - env->level) * env->attack_rate;
            if (env->level >= 0.99f) {
                env->level = 1.0f;
                env->state = ENV_DECAY;
            }
            break;

        case ENV_DECAY:
            /* Exponential decay to sustain level */
            env->level += (env->sustain_level - env->level) * env->decay_rate;
            if (fabsf(env->level - env->sustain_level) < 0.01f) {
                env->level = env->sustain_level;
                env->state = ENV_SUSTAIN;
            }
            break;

        case ENV_SUSTAIN:
            /* Hold at sustain level */
            env->level = env->sustain_level;
            break;

        case ENV_RELEASE:
            /* Exponential decay to zero */
            env->level += (0.0f - env->level) * env->release_rate;
            if (env->level < ENV_MIN_LEVEL) {
                env->level = 0.0f;
                env->state = ENV_IDLE;
            }
            break;
    }

    return env->level;
}

bool sj_env_is_active(const SJEnvelope* env)
{
    return env->state != ENV_IDLE;
}
