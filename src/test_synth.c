/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_synth.c
 * @brief Simple test program for the synthesis engine
 */

#include "simplejuno/engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

/* PipeWire backend interface (defined in pipewire.c) */
typedef struct PipeWireBackend PipeWireBackend;
extern PipeWireBackend* pipewire_backend_new(SJEngine* engine, float sample_rate);
extern void pipewire_backend_run(PipeWireBackend* backend);
extern void pipewire_backend_free(PipeWireBackend* backend);

/* We need access to the loop to iterate it */
#include <pipewire/pipewire.h>
extern struct pw_main_loop* pipewire_backend_get_loop(PipeWireBackend* backend);

static int running = 1;

static void signal_handler(int sig)
{
    (void)sig;
    running = 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    printf("SimpleJuno Test Synthesizer\n");
    printf("----------------------------\n");

    /* Create engine */
    float sample_rate = 48000.0f;
    SJEngine* engine = sj_engine_new(sample_rate);
    if (!engine) {
        fprintf(stderr, "Failed to create engine\n");
        return 1;
    }

    /* Set up some basic parameters */
    sj_engine_set_param(engine, PARAM_VCA_LEVEL, 0.5f);  /* 50% volume */
    sj_engine_set_param(engine, PARAM_ENV_A, 0.1f);     /* Fast attack */
    sj_engine_set_param(engine, PARAM_ENV_D, 0.3f);     /* Medium decay */
    sj_engine_set_param(engine, PARAM_ENV_S, 0.7f);     /* 70% sustain */
    sj_engine_set_param(engine, PARAM_ENV_R, 0.3f);     /* Medium release */
    sj_engine_set_param(engine, PARAM_VCF_FREQ, 0.6f);  /* Filter cutoff ~60% */
    sj_engine_set_param(engine, PARAM_VCF_RES, 0.3f);   /* Some resonance */

    printf("Engine created at %.0f Hz\n", sample_rate);
    printf("Active voices: %d\n", sj_engine_get_active_voices(engine));

    /* Create PipeWire backend */
    PipeWireBackend* backend = pipewire_backend_new(engine, sample_rate);
    if (!backend) {
        fprintf(stderr, "Failed to create PipeWire backend\n");
        sj_engine_free(engine);
        return 1;
    }

    printf("PipeWire backend initialized\n");
    printf("\nPlaying test chord (C major)...\n");
    printf("Press Ctrl+C to stop\n\n");

    /* Set up signal handler */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    /* Get the PipeWire loop so we can iterate it */
    struct pw_main_loop* main_loop = pipewire_backend_get_loop(backend);
    if (!main_loop) {
        fprintf(stderr, "Failed to get PipeWire loop\n");
        pipewire_backend_free(backend);
        sj_engine_free(engine);
        return 1;
    }

    struct pw_loop* loop = pw_main_loop_get_loop(main_loop);

    /* Trigger a C major chord */
    sj_engine_note_on(engine, 60, 100);  /* C4 */
    sj_engine_note_on(engine, 64, 100);  /* E4 */
    sj_engine_note_on(engine, 67, 100);  /* G4 */

    printf("Active voices: %d\n", sj_engine_get_active_voices(engine));

    /* Run audio loop for 2 seconds */
    int iterations = 0;
    int max_iterations = 2000;  /* ~2 seconds at 1ms per iteration */
    while (iterations < max_iterations && running) {
        pw_loop_iterate(loop, 1000);  /* 1ms timeout (in microseconds) */
        iterations++;
    }

    printf("Releasing notes...\n");
    sj_engine_note_off(engine, 60);
    sj_engine_note_off(engine, 64);
    sj_engine_note_off(engine, 67);

    /* Keep running audio loop to hear the release */
    iterations = 0;
    max_iterations = 2000;
    while (iterations < max_iterations && running) {
        pw_loop_iterate(loop, 1000);
        iterations++;
    }

    printf("Playing melody...\n");

    /* Play a simple melody */
    uint8_t melody[] = {60, 62, 64, 65, 67, 69, 71, 72};  /* C major scale */
    for (int i = 0; i < 8 && running; i++) {
        sj_engine_note_on(engine, melody[i], 100);

        /* Run audio loop while note plays */
        for (int j = 0; j < 250 && running; j++) {  /* 250ms */
            pw_loop_iterate(loop, 1000);
        }

        sj_engine_note_off(engine, melody[i]);

        /* Gap between notes */
        for (int j = 0; j < 50 && running; j++) {  /* 50ms */
            pw_loop_iterate(loop, 1000);
        }
    }

    /* Final release */
    for (int i = 0; i < 500 && running; i++) {  /* 500ms */
        pw_loop_iterate(loop, 1000);
    }

    printf("\nCleaning up...\n");

    /* Clean up */
    pipewire_backend_free(backend);
    sj_engine_free(engine);

    printf("Done.\n");

    return 0;
}
