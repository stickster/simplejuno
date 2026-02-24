/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_midi.c
 * @brief Test program for MIDI input
 */

#include "simplejuno/engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <pipewire/pipewire.h>

/* PipeWire backend interfaces */
typedef struct PipeWireBackend PipeWireBackend;
typedef struct PipeWireMidiBackend PipeWireMidiBackend;

extern PipeWireBackend* pipewire_backend_new(SJEngine* engine, float sample_rate);
extern void pipewire_backend_free(PipeWireBackend* backend);
extern struct pw_main_loop* pipewire_backend_get_loop(PipeWireBackend* backend);

extern PipeWireMidiBackend* pipewire_midi_backend_new(struct pw_loop* loop, SJEngine* engine);
extern void pipewire_midi_backend_free(PipeWireMidiBackend* backend);

static int running = 1;

static void signal_handler(int sig)
{
    (void)sig;
    running = 0;
}

int main(void)
{
    printf("SimpleJuno MIDI Input Test\n");
    printf("===========================\n\n");
    printf("This test will receive MIDI input from any connected MIDI device.\n");
    printf("Connect a MIDI keyboard and play some notes!\n");
    printf("Press Ctrl+C to exit.\n\n");

    /* Create engine */
    float sample_rate = 48000.0f;
    SJEngine* engine = sj_engine_new(sample_rate);
    if (!engine) {
        fprintf(stderr, "Failed to create engine\n");
        return 1;
    }

    /* Set up some basic parameters for a nice sound */
    sj_engine_set_param(engine, PARAM_VCA_LEVEL, 0.6f);
    sj_engine_set_param(engine, PARAM_ENV_A, 0.01f);  /* Fast attack */
    sj_engine_set_param(engine, PARAM_ENV_D, 0.3f);   /* Medium decay */
    sj_engine_set_param(engine, PARAM_ENV_S, 0.6f);   /* 60% sustain */
    sj_engine_set_param(engine, PARAM_ENV_R, 0.2f);   /* Quick release */

    /* Filter settings */
    sj_engine_set_param(engine, PARAM_VCF_FREQ, 0.5f);  /* Mid cutoff */
    sj_engine_set_param(engine, PARAM_VCF_RES, 0.3f);   /* Some resonance */
    sj_engine_set_param(engine, PARAM_VCF_ENV, 0.5f);   /* Envelope modulation */
    sj_engine_set_param(engine, PARAM_VCF_KYBD, 0.5f);  /* Keyboard tracking */

    /* LFO settings */
    sj_engine_set_param(engine, PARAM_LFO_RATE, 0.3f);   /* Medium rate */
    sj_engine_set_param(engine, PARAM_DCO_LFO, 0.2f);    /* Subtle vibrato */

    /* Oscillator mix */
    sj_engine_set_param(engine, PARAM_DCO_SUB, 0.4f);    /* Some sub */

    /* Enable Chorus I */
    sj_engine_set_param(engine, PARAM_CHORUS_I, 1.0f);

    /* Create PipeWire audio backend */
    PipeWireBackend* audio_backend = pipewire_backend_new(engine, sample_rate);
    if (!audio_backend) {
        fprintf(stderr, "Failed to create audio backend\n");
        sj_engine_free(engine);
        return 1;
    }

    /* Get the PipeWire loop */
    struct pw_main_loop* main_loop = pipewire_backend_get_loop(audio_backend);
    struct pw_loop* loop = pw_main_loop_get_loop(main_loop);

    /* Create PipeWire MIDI backend */
    PipeWireMidiBackend* midi_backend = pipewire_midi_backend_new(loop, engine);
    if (!midi_backend) {
        fprintf(stderr, "Failed to create MIDI backend\n");
        pipewire_backend_free(audio_backend);
        sj_engine_free(engine);
        return 1;
    }

    printf("MIDI and audio backends initialized.\n");
    printf("Waiting for MIDI input...\n\n");

    /* Set up signal handlers */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    /* Run the main loop */
    while (running) {
        pw_loop_iterate(loop, 1000);
    }

    printf("\nShutting down...\n");

    /* Clean up */
    pipewire_midi_backend_free(midi_backend);
    pipewire_backend_free(audio_backend);
    sj_engine_free(engine);

    return 0;
}
