/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_phase2.c
 * @brief Test program demonstrating Phase 2 features
 */

#include "simplejuno/engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <pipewire/pipewire.h>

/* PipeWire backend interface */
typedef struct PipeWireBackend PipeWireBackend;
extern PipeWireBackend* pipewire_backend_new(SJEngine* engine, float sample_rate);
extern void pipewire_backend_free(PipeWireBackend* backend);
extern struct pw_main_loop* pipewire_backend_get_loop(PipeWireBackend* backend);

static int running = 1;

static void signal_handler(int sig)
{
    (void)sig;
    running = 0;
}

int main(void)
{
    printf("SimpleJuno Phase 2 Feature Test\n");
    printf("================================\n\n");

    /* Create engine */
    float sample_rate = 48000.0f;
    SJEngine* engine = sj_engine_new(sample_rate);
    if (!engine) {
        fprintf(stderr, "Failed to create engine\n");
        return 1;
    }

    printf("Testing Phase 2 Features:\n");
    printf("1. LFO modulation (pitch vibrato and filter sweep)\n");
    printf("2. PWM modulation\n");
    printf("3. Envelope filter modulation\n");
    printf("4. Keyboard tracking\n");
    printf("5. Chorus effect (I and II)\n\n");

    /* Set up parameters for interesting sound */
    sj_engine_set_param(engine, PARAM_VCA_LEVEL, 0.6f);
    sj_engine_set_param(engine, PARAM_ENV_A, 0.05f);  /* Quick attack */
    sj_engine_set_param(engine, PARAM_ENV_D, 0.3f);   /* Medium decay */
    sj_engine_set_param(engine, PARAM_ENV_S, 0.6f);   /* 60% sustain */
    sj_engine_set_param(engine, PARAM_ENV_R, 0.4f);   /* Medium release */

    /* Filter settings */
    sj_engine_set_param(engine, PARAM_VCF_FREQ, 0.4f);  /* Mid cutoff */
    sj_engine_set_param(engine, PARAM_VCF_RES, 0.5f);   /* Some resonance */
    sj_engine_set_param(engine, PARAM_VCF_ENV, 0.6f);   /* Envelope modulation */
    sj_engine_set_param(engine, PARAM_VCF_KYBD, 0.5f);  /* Keyboard tracking */

    /* LFO settings */
    sj_engine_set_param(engine, PARAM_LFO_RATE, 0.3f);   /* Medium LFO rate */
    sj_engine_set_param(engine, PARAM_DCO_LFO, 0.4f);    /* Pitch vibrato */
    sj_engine_set_param(engine, PARAM_VCF_LFO, 0.3f);    /* Filter LFO */

    /* PWM settings */
    sj_engine_set_param(engine, PARAM_DCO_PWM, 0.3f);    /* PWM amount */
    sj_engine_set_param(engine, PARAM_DCO_PWM_MODE, 1.0f); /* LFO mode */

    /* Oscillator mix */
    sj_engine_set_param(engine, PARAM_DCO_SUB, 0.5f);    /* Sub oscillator */

    /* Enable Chorus I */
    sj_engine_set_param(engine, PARAM_CHORUS_I, 1.0f);

    /* Create PipeWire backend */
    PipeWireBackend* backend = pipewire_backend_new(engine, sample_rate);
    if (!backend) {
        fprintf(stderr, "Failed to create PipeWire backend\n");
        sj_engine_free(engine);
        return 1;
    }

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    struct pw_main_loop* main_loop = pipewire_backend_get_loop(backend);
    struct pw_loop* loop = pw_main_loop_get_loop(main_loop);

    printf("Test 1: Chord with LFO vibrato and filter sweep\n");
    sj_engine_note_on(engine, 48, 100);  /* C3 */
    sj_engine_note_on(engine, 52, 100);  /* E3 */
    sj_engine_note_on(engine, 55, 100);  /* G3 */

    for (int i = 0; i < 3000 && running; i++) {
        pw_loop_iterate(loop, 1000);
    }

    sj_engine_note_off(engine, 48);
    sj_engine_note_off(engine, 52);
    sj_engine_note_off(engine, 55);

    for (int i = 0; i < 500 && running; i++) {
        pw_loop_iterate(loop, 1000);
    }

    printf("Test 2: Enabling Chorus II (stacked with Chorus I)\n");
    sj_engine_set_param(engine, PARAM_CHORUS_II, 1.0f);

    sj_engine_note_on(engine, 60, 100);  /* C4 */
    sj_engine_note_on(engine, 64, 100);  /* E4 */
    sj_engine_note_on(engine, 67, 100);  /* G4 */

    for (int i = 0; i < 3000 && running; i++) {
        pw_loop_iterate(loop, 1000);
    }

    sj_engine_note_off(engine, 60);
    sj_engine_note_off(engine, 64);
    sj_engine_note_off(engine, 67);

    for (int i = 0; i < 500 && running; i++) {
        pw_loop_iterate(loop, 1000);
    }

    printf("Test 3: High resonance with envelope sweep\n");
    sj_engine_set_param(engine, PARAM_VCF_RES, 0.8f);   /* High resonance */
    sj_engine_set_param(engine, PARAM_VCF_ENV, 0.9f);   /* Strong env mod */

    sj_engine_note_on(engine, 36, 120);  /* C2 - low note */

    for (int i = 0; i < 2000 && running; i++) {
        pw_loop_iterate(loop, 1000);
    }

    sj_engine_note_off(engine, 36);

    for (int i = 0; i < 1000 && running; i++) {
        pw_loop_iterate(loop, 1000);
    }

    printf("\nPhase 2 test complete!\n");

    /* Clean up */
    pipewire_backend_free(backend);
    sj_engine_free(engine);

    return 0;
}
