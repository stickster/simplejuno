/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file midi.c
 * @brief MIDI input handling
 */

#include "simplejuno/engine.h"
#include <string.h>

/* MIDI message types */
#define MIDI_NOTE_OFF    0x80
#define MIDI_NOTE_ON     0x90
#define MIDI_CC          0xB0
#define MIDI_PITCH_BEND  0xE0

/* MIDI CC mappings for JUNO-60 parameters */
#define CC_LFO_RATE      1   /* Modulation wheel */
#define CC_VCF_FREQ      74  /* Filter cutoff */
#define CC_VCF_RES       71  /* Filter resonance */
#define CC_VCF_ENV       73  /* Filter envelope amount */
#define CC_VCA_LEVEL     7   /* Volume */
#define CC_DCO_LFO       76  /* LFO to pitch */
#define CC_VCF_LFO       77  /* LFO to filter */
#define CC_DCO_PWM       78  /* PWM amount */

/**
 * Parse and process a MIDI message
 * @param engine The synthesis engine
 * @param data MIDI message bytes
 * @param size Number of bytes in message
 */
void sj_midi_process_message(SJEngine* engine, const uint8_t* data, size_t size)
{
    if (size == 0 || !engine) {
        return;
    }

    uint8_t status = data[0] & 0xF0;
    /* uint8_t channel = data[0] & 0x0F; */ /* Not used yet - process all channels */
    switch (status) {
        case MIDI_NOTE_ON:
            if (size >= 3) {
                uint8_t note = data[1];
                uint8_t velocity = data[2];

                if (velocity > 0) {
                    sj_engine_note_on(engine, note, velocity);
                } else {
                    /* Note on with velocity 0 is note off */
                    sj_engine_note_off(engine, note);
                }
            }
            break;

        case MIDI_NOTE_OFF:
            if (size >= 3) {
                uint8_t note = data[1];
                sj_engine_note_off(engine, note);
            }
            break;

        case MIDI_CC:
            if (size >= 3) {
                uint8_t cc = data[1];
                uint8_t value = data[2];
                float normalized = value / 127.0f;

                /* Map CC to parameters */
                switch (cc) {
                    case CC_LFO_RATE:
                        sj_engine_set_param(engine, PARAM_LFO_RATE, normalized);
                        break;
                    case CC_VCF_FREQ:
                        sj_engine_set_param(engine, PARAM_VCF_FREQ, normalized);
                        break;
                    case CC_VCF_RES:
                        sj_engine_set_param(engine, PARAM_VCF_RES, normalized);
                        break;
                    case CC_VCF_ENV:
                        sj_engine_set_param(engine, PARAM_VCF_ENV, normalized);
                        break;
                    case CC_VCA_LEVEL:
                        sj_engine_set_param(engine, PARAM_VCA_LEVEL, normalized);
                        break;
                    case CC_DCO_LFO:
                        sj_engine_set_param(engine, PARAM_DCO_LFO, normalized);
                        break;
                    case CC_VCF_LFO:
                        sj_engine_set_param(engine, PARAM_VCF_LFO, normalized);
                        break;
                    case CC_DCO_PWM:
                        sj_engine_set_param(engine, PARAM_DCO_PWM, normalized);
                        break;
                    default:
                        /* Ignore unmapped CCs */
                        break;
                }
            }
            break;

        case MIDI_PITCH_BEND:
            /* TODO: Implement pitch bend */
            break;

        default:
            /* Ignore other message types */
            break;
    }
}
