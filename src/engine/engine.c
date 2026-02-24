/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file engine.c
 * @brief Main JUNO-60 synthesis engine
 */

#include "simplejuno/engine.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct SJEngine {
    float sample_rate;

    /* Voice allocator */
    SJVoiceAllocator voice_allocator;

    /* Global LFO */
    SJLFO lfo;

    /* Chorus effect */
    SJChorus* chorus;

    /* Parameters (normalized 0.0 to 1.0) */
    float params[PARAM_COUNT];

    /* Voice state callback */
    SJVoiceStateCallback voice_callback;
    void* voice_callback_userdata;

    /* Previous voice states for change detection */
    bool prev_voice_states[SJ_MAX_VOICES];
};

SJEngine* sj_engine_new(float sample_rate)
{
    SJEngine* engine = (SJEngine*)calloc(1, sizeof(SJEngine));
    if (!engine) {
        return NULL;
    }

    engine->sample_rate = sample_rate;

    /* Initialize voice allocator */
    sj_voice_allocator_init(&engine->voice_allocator, sample_rate);

    /* Initialize global LFO */
    sj_lfo_init(&engine->lfo, sample_rate);

    /* Initialize chorus */
    engine->chorus = sj_chorus_new(sample_rate);
    if (!engine->chorus) {
        free(engine);
        return NULL;
    }

    /* Initialize parameters to defaults */
    for (int i = 0; i < PARAM_COUNT; i++) {
        const SJParamRange* range = sj_param_get_range(i);
        if (range) {
            engine->params[i] = sj_param_normalize(i, range->default_val);
        }
    }

    return engine;
}

void sj_engine_free(SJEngine* engine)
{
    if (engine) {
        if (engine->chorus) {
            sj_chorus_free(engine->chorus);
        }
        free(engine);
    }
}

void sj_engine_set_param(SJEngine* engine, SJParamID param_id, float value)
{
    if (!engine || param_id < 0 || param_id >= PARAM_COUNT) {
        return;
    }

    /* Clamp to 0.0 - 1.0 */
    if (value < 0.0f) value = 0.0f;
    if (value > 1.0f) value = 1.0f;

    engine->params[param_id] = value;
}

float sj_engine_get_param(const SJEngine* engine, SJParamID param_id)
{
    if (!engine || param_id < 0 || param_id >= PARAM_COUNT) {
        return 0.0f;
    }

    return engine->params[param_id];
}

void sj_engine_process_midi(SJEngine* engine, const SJMidiEvent* event)
{
    if (!engine || !event) {
        return;
    }

    switch (event->type) {
        case SJ_MIDI_NOTE_ON:
            if (event->data2 > 0) {  /* velocity > 0 */
                sj_voice_allocate(&engine->voice_allocator, event->data1, event->data2);
            } else {
                /* velocity 0 = note off */
                SJVoice* voice = sj_voice_find_by_note(&engine->voice_allocator, event->data1);
                sj_voice_release(voice);
            }
            break;

        case SJ_MIDI_NOTE_OFF:
            {
                SJVoice* voice = sj_voice_find_by_note(&engine->voice_allocator, event->data1);
                sj_voice_release(voice);
            }
            break;

        case SJ_MIDI_CC:
            /* TODO: Map MIDI CC to parameters */
            break;
    }
}

void sj_engine_process(SJEngine* engine,
                       float* output_left,
                       float* output_right,
                       uint32_t num_frames,
                       const SJMidiEvent* midi_events,
                       uint32_t num_midi_events)
{
    if (!engine || !output_left || !output_right) {
        return;
    }

    /* Get denormalized parameter values */
    float lfo_rate = sj_param_denormalize(PARAM_LFO_RATE, engine->params[PARAM_LFO_RATE]);
    float env_a = sj_param_denormalize(PARAM_ENV_A, engine->params[PARAM_ENV_A]);
    float env_d = sj_param_denormalize(PARAM_ENV_D, engine->params[PARAM_ENV_D]);
    float env_s = sj_param_denormalize(PARAM_ENV_S, engine->params[PARAM_ENV_S]);
    float env_r = sj_param_denormalize(PARAM_ENV_R, engine->params[PARAM_ENV_R]);
    float vcf_res = engine->params[PARAM_VCF_RES];
    float vca_level = engine->params[PARAM_VCA_LEVEL];

    /* Update global LFO rate */
    sj_lfo_set_frequency(&engine->lfo, lfo_rate);

    /* Process each frame */
    uint32_t midi_index = 0;

    for (uint32_t i = 0; i < num_frames; i++) {
        /* Process MIDI events for this frame */
        while (midi_index < num_midi_events && midi_events[midi_index].frame == i) {
            sj_engine_process_midi(engine, &midi_events[midi_index]);
            midi_index++;
        }

        /* Get LFO value */
        float lfo_val = sj_lfo_process(&engine->lfo);

        /* Process all voices and sum */
        float mixed = 0.0f;

        for (int v = 0; v < SJ_MAX_VOICES; v++) {
            SJVoice* voice = &engine->voice_allocator.voices[v];

            if (!voice->active) {
                continue;
            }

            /* Update envelope and resonance (per-voice parameters) */
            sj_env_set_adsr(&voice->env, env_a, env_d, env_s, env_r);
            sj_ladder_set_resonance(&voice->vcf, vcf_res);

            /* Process voice (will handle modulation internally) */
            mixed += sj_voice_process(voice, lfo_val, engine->params);
        }

        /* Apply master volume */
        mixed *= vca_level;

        /* Apply chorus effect */
        bool chorus1 = engine->params[PARAM_CHORUS_I] > 0.5f;
        bool chorus2 = engine->params[PARAM_CHORUS_II] > 0.5f;
        sj_chorus_set_enabled(engine->chorus, chorus1, chorus2);

        float chorus_out_left, chorus_out_right;
        sj_chorus_process(engine->chorus, mixed, mixed,
                         &chorus_out_left, &chorus_out_right);

        /* Output stereo */
        output_left[i] = chorus_out_left;
        output_right[i] = chorus_out_right;
    }

    /* Check if any voice state changed and call callback */
    if (engine->voice_callback) {
        /* Collect current voice states */
        bool voice_states[SJ_MAX_VOICES];
        bool states_changed = false;

        for (int i = 0; i < SJ_MAX_VOICES; i++) {
            voice_states[i] = engine->voice_allocator.voices[i].active;
            if (voice_states[i] != engine->prev_voice_states[i]) {
                states_changed = true;
            }
        }

        /* Call callback if any state changed */
        if (states_changed) {
            int voice_count = sj_voice_count_active(&engine->voice_allocator);
            engine->voice_callback(engine->voice_callback_userdata, voice_count, voice_states);

            /* Update previous states */
            for (int i = 0; i < SJ_MAX_VOICES; i++) {
                engine->prev_voice_states[i] = voice_states[i];
            }
        }
    }
}

void sj_engine_reset(SJEngine* engine)
{
    if (!engine) {
        return;
    }

    /* Reset LFO */
    sj_lfo_reset(&engine->lfo);

    /* Release all voices */
    for (int i = 0; i < SJ_MAX_VOICES; i++) {
        engine->voice_allocator.voices[i].active = false;
    }
}

void sj_engine_note_on(SJEngine* engine, uint8_t note, uint8_t velocity)
{
    if (!engine) {
        return;
    }

    SJMidiEvent event = {
        .type = SJ_MIDI_NOTE_ON,
        .data1 = note,
        .data2 = velocity,
        .frame = 0
    };

    sj_engine_process_midi(engine, &event);
}

void sj_engine_note_off(SJEngine* engine, uint8_t note)
{
    if (!engine) {
        return;
    }

    SJMidiEvent event = {
        .type = SJ_MIDI_NOTE_OFF,
        .data1 = note,
        .data2 = 0,
        .frame = 0
    };

    sj_engine_process_midi(engine, &event);
}

int sj_engine_get_active_voices(const SJEngine* engine)
{
    if (!engine) {
        return 0;
    }

    return sj_voice_count_active(&engine->voice_allocator);
}

void sj_engine_set_voice_callback(SJEngine* engine, SJVoiceStateCallback callback, void* userdata)
{
    if (!engine) {
        return;
    }

    engine->voice_callback = callback;
    engine->voice_callback_userdata = userdata;
}
