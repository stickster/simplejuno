/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file pipewire.c
 * @brief PipeWire audio backend
 */

#include "simplejuno/engine.h"
#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <alloca.h>

#define BUFFER_SIZE 512

typedef struct {
    struct pw_main_loop* loop;
    struct pw_stream* stream;
    SJEngine* engine;
    float sample_rate;
} PipeWireBackend;

static int process_count = 0;

static void on_process(void* userdata)
{
    PipeWireBackend* backend = (PipeWireBackend*)userdata;
    struct pw_buffer* b;
    struct spa_buffer* buf;
    float* left;
    float* right;
    uint32_t n_frames;

    if ((b = pw_stream_dequeue_buffer(backend->stream)) == NULL) {
        fprintf(stderr, "out of buffers\n");
        return;
    }

    buf = b->buffer;
    float* interleaved = (float*)buf->datas[0].data;

    if (interleaved == NULL) {
        return;
    }

    n_frames = buf->datas[0].maxsize / sizeof(float) / 2;  /* Stereo interleaved */

    /* Allocate temporary buffers for planar audio */
    float* temp_left = (float*)alloca(n_frames * sizeof(float));
    float* temp_right = (float*)alloca(n_frames * sizeof(float));

    /* Process audio through the engine (expects planar) */
    sj_engine_process(backend->engine, temp_left, temp_right, n_frames, NULL, 0);

    /* Interleave the output */
    for (uint32_t i = 0; i < n_frames; i++) {
        interleaved[i * 2] = temp_left[i];
        interleaved[i * 2 + 1] = temp_right[i];
    }

    left = temp_left;  /* For debug output below */

    /* Debug: print audio level every second */
    if (process_count % 100 == 0) {
        float max_level = 0.0f;
        for (uint32_t i = 0; i < n_frames; i++) {
            float sample = fabsf(left[i]);
            if (sample > max_level) max_level = sample;
        }
        if (max_level > 0.001f) {
            fprintf(stderr, "Audio level: %.4f\n", max_level);
        }
    }
    process_count++;

    buf->datas[0].chunk->offset = 0;
    buf->datas[0].chunk->stride = sizeof(float) * 2;  /* Stereo */
    buf->datas[0].chunk->size = n_frames * sizeof(float) * 2;

    pw_stream_queue_buffer(backend->stream, b);
}

static const struct pw_stream_events stream_events = {
    PW_VERSION_STREAM_EVENTS,
    .process = on_process,
};

PipeWireBackend* pipewire_backend_new(SJEngine* engine, float sample_rate)
{
    PipeWireBackend* backend = (PipeWireBackend*)calloc(1, sizeof(PipeWireBackend));
    if (!backend) {
        return NULL;
    }

    backend->engine = engine;
    backend->sample_rate = sample_rate;

    /* Initialize PipeWire */
    pw_init(NULL, NULL);

    backend->loop = pw_main_loop_new(NULL);
    if (!backend->loop) {
        fprintf(stderr, "Failed to create PipeWire main loop\n");
        free(backend);
        return NULL;
    }

    struct pw_loop* loop = pw_main_loop_get_loop(backend->loop);

    backend->stream = pw_stream_new_simple(
        loop,
        "SimpleJuno",
        pw_properties_new(
            PW_KEY_MEDIA_TYPE, "Audio",
            PW_KEY_MEDIA_CATEGORY, "Playback",
            PW_KEY_MEDIA_ROLE, "Music",
            NULL
        ),
        &stream_events,
        backend
    );

    if (!backend->stream) {
        fprintf(stderr, "Failed to create PipeWire stream\n");
        pw_main_loop_destroy(backend->loop);
        free(backend);
        return NULL;
    }

    /* Set up audio format */
    uint8_t buffer[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));

    const struct spa_pod* params[1];
    params[0] = spa_format_audio_raw_build(&b, SPA_PARAM_EnumFormat,
        &SPA_AUDIO_INFO_RAW_INIT(
            .format = SPA_AUDIO_FORMAT_F32,
            .channels = 2,
            .rate = (uint32_t)sample_rate
        ));

    /* Connect stream */
    pw_stream_connect(backend->stream,
                      PW_DIRECTION_OUTPUT,
                      PW_ID_ANY,
                      PW_STREAM_FLAG_AUTOCONNECT |
                      PW_STREAM_FLAG_MAP_BUFFERS |
                      PW_STREAM_FLAG_RT_PROCESS,
                      params, 1);

    return backend;
}

void pipewire_backend_run(PipeWireBackend* backend)
{
    if (backend && backend->loop) {
        pw_main_loop_run(backend->loop);
    }
}

void pipewire_backend_free(PipeWireBackend* backend)
{
    if (backend) {
        if (backend->stream) {
            pw_stream_destroy(backend->stream);
        }
        if (backend->loop) {
            pw_main_loop_destroy(backend->loop);
        }
        free(backend);
    }

    pw_deinit();
}

struct pw_main_loop* pipewire_backend_get_loop(PipeWireBackend* backend)
{
    return backend ? backend->loop : NULL;
}
