/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file voice.c
 * @brief Voice allocation and management
 */

#include "simplejuno/voice.h"
#include "simplejuno/params.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

void sj_voice_init(SJVoice* voice, float sample_rate)
{
    voice->active = false;
    voice->note = 0;
    voice->velocity = 0;
    voice->trigger_time = 0;

    /* Initialize oscillators */
    sj_osc_init(&voice->osc_saw, sample_rate);
    sj_osc_init(&voice->osc_pulse, sample_rate);
    sj_osc_init(&voice->osc_sub, sample_rate);

    /* Initialize envelope */
    sj_env_init(&voice->env, sample_rate);

    /* Initialize filters */
    sj_ladder_init(&voice->vcf, sample_rate);
    sj_onepole_init(&voice->hpf, sample_rate);
    sj_onepole_init(&voice->vcf_simple, sample_rate);
}

void sj_voice_trigger(SJVoice* voice, uint8_t note, uint8_t velocity)
{
    voice->active = true;
    voice->note = note;
    voice->velocity = velocity;

    /* Calculate frequency from MIDI note */
    float freq = sj_midi_to_freq(note);

    /* Set oscillator frequencies */
    sj_osc_set_frequency(&voice->osc_saw, freq);
    sj_osc_set_frequency(&voice->osc_pulse, freq);
    sj_osc_set_frequency(&voice->osc_sub, freq);  /* Sub is automatically halved */

    /* Trigger envelope */
    sj_env_gate_on(&voice->env);
}

void sj_voice_release_note(SJVoice* voice)
{
    if (!voice) {
        return;
    }
    sj_env_gate_off(&voice->env);
}

float sj_voice_process(SJVoice* voice, float lfo_value, const void* params_ptr)
{
    if (!voice->active) {
        return 0.0f;
    }

    /* Cast params to float array */
    const float* params = (const float*)params_ptr;

    /* Get base frequency */
    float base_freq = sj_midi_to_freq(voice->note);

    /* Apply LFO modulation to pitch (vibrato) */
    float dco_lfo_amount = params[PARAM_DCO_LFO];
    float pitch_mod = 1.0f + (lfo_value * dco_lfo_amount * 0.05f);  /* +/- 5% max */
    float modulated_freq = base_freq * pitch_mod;

    /* Update oscillator frequencies */
    sj_osc_set_frequency(&voice->osc_saw, modulated_freq);
    sj_osc_set_frequency(&voice->osc_pulse, modulated_freq);
    sj_osc_set_frequency(&voice->osc_sub, modulated_freq);

    /* Apply PWM (pulse width modulation) */
    float pwm_value = params[PARAM_DCO_PWM];
    float pwm_mode = params[PARAM_DCO_PWM_MODE];

    /* If PWM mode is LFO (> 0.5), modulate with LFO */
    if (pwm_mode > 0.5f) {
        pwm_value = 0.5f + (lfo_value * 0.4f);  /* 0.1 to 0.9 range */
    }
    sj_osc_set_pulse_width(&voice->osc_pulse, pwm_value);

    /* Process oscillators */
    float saw = sj_osc_process_saw(&voice->osc_saw);
    float pulse = sj_osc_process_pulse(&voice->osc_pulse);
    float sub = sj_osc_process_sub(&voice->osc_sub);

    /* Add noise */
    float noise = sj_osc_process_noise() * params[PARAM_DCO_NOISE];

    /* Mix oscillators (JUNO-60 has fixed mix for saw/pulse, variable for sub) */
    float osc_mix = (saw + pulse) * 0.5f;  /* Equal mix of saw and pulse */
    osc_mix += sub * params[PARAM_DCO_SUB];
    osc_mix += noise;
    /* Don't attenuate further - the oscillators are already in -1 to 1 range */

    /* Process envelope */
    float env_val = sj_env_process(&voice->env);

    /* Get HPF cutoff and apply to filter */
    float hpf_cutoff_hz = sj_param_denormalize(PARAM_HPF_CUTOFF, params[PARAM_HPF_CUTOFF]);
    sj_onepole_set_cutoff(&voice->hpf, hpf_cutoff_hz);

    /* Apply high-pass filter to remove DC and low rumble */
    float hpf_out = sj_onepole_process_hpf(&voice->hpf, osc_mix);

    /* Get base VCF (low-pass) cutoff in normalized space */
    float vcf_freq_normalized = params[PARAM_VCF_FREQ];

    /* Get modulation amounts */
    float vcf_env_amount = params[PARAM_VCF_ENV];
    float vcf_lfo_amount = params[PARAM_VCF_LFO];
    float vcf_kybd_amount = params[PARAM_VCF_KYBD];

    /* Apply modulations in normalized space (0-1) before denormalizing to Hz */

    /* Envelope modulation: on JUNO-60, envelope always opens the filter (positive only) */
    float env_mod = env_val * vcf_env_amount;
    vcf_freq_normalized += env_mod;

    /* LFO modulation (bipolar) */
    float lfo_mod = lfo_value * vcf_lfo_amount * 0.3f;  /* ±30% modulation */
    vcf_freq_normalized += lfo_mod;

    /* Keyboard tracking (higher notes = higher filter cutoff) */
    float note_normalized = (voice->note - 60.0f) / 60.0f;  /* C4 = 0 */
    float kybd_mod = note_normalized * vcf_kybd_amount;
    vcf_freq_normalized += kybd_mod;

    /* Clamp to valid normalized range */
    vcf_freq_normalized = sj_clamp(vcf_freq_normalized, 0.0f, 1.0f);

    /* Convert to Hz using exponential scaling */
    float vcf_freq_hz = sj_param_denormalize(PARAM_VCF_FREQ, vcf_freq_normalized);

    /* Apply 4-pole resonant ladder filter (24dB/octave) */
    sj_ladder_set_cutoff(&voice->vcf, vcf_freq_hz);
    float vcf_res = params[PARAM_VCF_RES];
    sj_ladder_set_resonance(&voice->vcf, vcf_res);
    float filtered = sj_ladder_process(&voice->vcf, hpf_out);

    /* Apply envelope to amplitude (VCA) */
    float output = filtered * env_val;

    /* Apply velocity sensitivity */
    float velocity_scale = voice->velocity / 127.0f;
    output *= velocity_scale;

    /* Deactivate voice if envelope is done */
    if (!sj_env_is_active(&voice->env)) {
        voice->active = false;
    }

    return output * 0.8f;
}

bool sj_voice_is_active(const SJVoice* voice)
{
    return voice->active;
}

/* Voice Allocator */

void sj_voice_allocator_init(SJVoiceAllocator* allocator, float sample_rate)
{
    for (int i = 0; i < SJ_MAX_VOICES; i++) {
        sj_voice_init(&allocator->voices[i], sample_rate);
    }
    allocator->voice_counter = 0;
}

SJVoice* sj_voice_allocate(SJVoiceAllocator* allocator, uint8_t note, uint8_t velocity)
{
    /* First, look for an inactive voice */
    for (int i = 0; i < SJ_MAX_VOICES; i++) {
        if (!allocator->voices[i].active) {
            allocator->voices[i].trigger_time = allocator->voice_counter++;
            sj_voice_trigger(&allocator->voices[i], note, velocity);
            return &allocator->voices[i];
        }
    }

    /* All voices active - steal the oldest voice */
    SJVoice* oldest = &allocator->voices[0];
    uint32_t oldest_time = oldest->trigger_time;

    for (int i = 1; i < SJ_MAX_VOICES; i++) {
        if (allocator->voices[i].trigger_time < oldest_time) {
            oldest = &allocator->voices[i];
            oldest_time = oldest->trigger_time;
        }
    }

    /* Steal the oldest voice */
    oldest->trigger_time = allocator->voice_counter++;
    sj_voice_trigger(oldest, note, velocity);
    return oldest;
}

SJVoice* sj_voice_find_by_note(SJVoiceAllocator* allocator, uint8_t note)
{
    /* Find the oldest voice with this note that is NOT already releasing */
    SJVoice* found = NULL;
    uint32_t oldest_time = UINT32_MAX;

    for (int i = 0; i < SJ_MAX_VOICES; i++) {
        if (allocator->voices[i].active &&
            allocator->voices[i].note == note &&
            allocator->voices[i].env.state != ENV_RELEASE &&
            allocator->voices[i].env.state != ENV_IDLE) {
            /* Found a voice playing this note and not releasing yet */
            if (allocator->voices[i].trigger_time < oldest_time) {
                oldest_time = allocator->voices[i].trigger_time;
                found = &allocator->voices[i];
            }
        }
    }

    /* If no non-releasing voice found, find any voice with this note */
    if (!found) {
        for (int i = 0; i < SJ_MAX_VOICES; i++) {
            if (allocator->voices[i].active && allocator->voices[i].note == note) {
                if (allocator->voices[i].trigger_time < oldest_time) {
                    oldest_time = allocator->voices[i].trigger_time;
                    found = &allocator->voices[i];
                }
            }
        }
    }

    return found;
}

void sj_voice_release(SJVoice* voice)
{
    if (voice) {
        sj_voice_release_note(voice);
    }
}

int sj_voice_count_active(const SJVoiceAllocator* allocator)
{
    int count = 0;
    for (int i = 0; i < SJ_MAX_VOICES; i++) {
        if (allocator->voices[i].active) {
            count++;
        }
    }
    return count;
}
