/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file engine.h
 * @brief Main JUNO-60 synthesis engine API
 */

#ifndef SIMPLEJUNO_ENGINE_H
#define SIMPLEJUNO_ENGINE_H

#include "params.h"
#include "voice.h"
#include "dsp.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Main synthesis engine state
 */
typedef struct SJEngine SJEngine;

/**
 * @brief MIDI event types
 */
typedef enum {
    SJ_MIDI_NOTE_ON,
    SJ_MIDI_NOTE_OFF,
    SJ_MIDI_CC
} SJMidiEventType;

/**
 * @brief MIDI event
 */
typedef struct {
    SJMidiEventType type;
    uint8_t data1;              /* Note or CC number */
    uint8_t data2;              /* Velocity or CC value */
    uint32_t frame;             /* Frame offset in current buffer */
} SJMidiEvent;

/**
 * @brief Voice state change callback
 * Called when a voice is activated or deactivated
 *
 * @param userdata User-provided data pointer
 * @param active_count Current number of active voices
 * @param voice_states Array of 6 booleans indicating which voices are active
 */
typedef void (*SJVoiceStateCallback)(void* userdata, int active_count, const bool* voice_states);

/**
 * @brief Create a new synthesis engine
 *
 * @param sample_rate Sample rate in Hz
 * @return New engine instance or NULL on failure
 */
SJEngine* sj_engine_new(float sample_rate);

/**
 * @brief Destroy synthesis engine
 *
 * @param engine Engine instance to destroy
 */
void sj_engine_free(SJEngine* engine);

/**
 * @brief Set a parameter value
 *
 * @param engine Engine instance
 * @param param_id Parameter ID
 * @param value Parameter value (normalized 0.0 to 1.0)
 */
void sj_engine_set_param(SJEngine* engine, SJParamID param_id, float value);

/**
 * @brief Get a parameter value
 *
 * @param engine Engine instance
 * @param param_id Parameter ID
 * @return Current parameter value (normalized 0.0 to 1.0)
 */
float sj_engine_get_param(const SJEngine* engine, SJParamID param_id);

/**
 * @brief Send a MIDI event to the engine
 *
 * @param engine Engine instance
 * @param event MIDI event
 */
void sj_engine_process_midi(SJEngine* engine, const SJMidiEvent* event);

/**
 * @brief Process a raw MIDI message
 *
 * @param engine Engine instance
 * @param data MIDI message bytes
 * @param size Number of bytes in message
 */
void sj_midi_process_message(SJEngine* engine, const uint8_t* data, size_t size);

/**
 * @brief Process audio (stereo output)
 *
 * @param engine Engine instance
 * @param output_left Left channel output buffer
 * @param output_right Right channel output buffer
 * @param num_frames Number of frames to process
 * @param midi_events Array of MIDI events (can be NULL)
 * @param num_midi_events Number of MIDI events
 */
void sj_engine_process(SJEngine* engine,
                       float* output_left,
                       float* output_right,
                       uint32_t num_frames,
                       const SJMidiEvent* midi_events,
                       uint32_t num_midi_events);

/**
 * @brief Reset engine state (all notes off, reset LFO phase, etc.)
 *
 * @param engine Engine instance
 */
void sj_engine_reset(SJEngine* engine);

/**
 * @brief Trigger a note on (convenience function)
 *
 * @param engine Engine instance
 * @param note MIDI note number (0-127)
 * @param velocity MIDI velocity (0-127)
 */
void sj_engine_note_on(SJEngine* engine, uint8_t note, uint8_t velocity);

/**
 * @brief Trigger a note off (convenience function)
 *
 * @param engine Engine instance
 * @param note MIDI note number (0-127)
 */
void sj_engine_note_off(SJEngine* engine, uint8_t note);

/**
 * @brief Get number of active voices
 *
 * @param engine Engine instance
 * @return Number of currently active voices
 */
int sj_engine_get_active_voices(const SJEngine* engine);

/**
 * @brief Set voice state change callback
 *
 * @param engine Engine instance
 * @param callback Callback function (can be NULL to disable)
 * @param userdata User data passed to callback
 */
void sj_engine_set_voice_callback(SJEngine* engine, SJVoiceStateCallback callback, void* userdata);

#ifdef __cplusplus
}
#endif

#endif /* SIMPLEJUNO_ENGINE_H */
