/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_sine.c
 * @brief Simple sine wave test for PipeWire
 */

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <signal.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static double phase = 0.0;
static int running = 1;

static void signal_handler(int sig)
{
    (void)sig;
    running = 0;
}

static struct pw_stream* global_stream = NULL;

static void on_process(void* userdata)
{
    (void)userdata;

    struct pw_buffer* b;
    struct spa_buffer* buf;
    float* samples;
    uint32_t n_frames;

    if ((b = pw_stream_dequeue_buffer(global_stream)) == NULL) {
        return;
    }

    buf = b->buffer;
    samples = (float*)buf->datas[0].data;
    if (samples == NULL) {
        return;
    }

    n_frames = buf->datas[0].maxsize / sizeof(float) / 2;  /* Stereo */

    /* Generate 440Hz sine wave */
    double freq = 440.0;
    double sample_rate = 48000.0;
    double phase_inc = 2.0 * M_PI * freq / sample_rate;

    for (uint32_t i = 0; i < n_frames; i++) {
        float value = 0.5f * sinf(phase);  /* 50% amplitude */
        samples[i*2] = value;      /* Left */
        samples[i*2+1] = value;    /* Right */
        phase += phase_inc;
        if (phase >= 2.0 * M_PI) {
            phase -= 2.0 * M_PI;
        }
    }

    buf->datas[0].chunk->offset = 0;
    buf->datas[0].chunk->stride = sizeof(float) * 2;
    buf->datas[0].chunk->size = n_frames * sizeof(float) * 2;

    pw_stream_queue_buffer(global_stream, b);
}

static const struct pw_stream_events stream_events = {
    PW_VERSION_STREAM_EVENTS,
    .process = on_process,
};

int main(void)
{
    printf("Simple Sine Wave Test (440Hz)\n");
    printf("Press Ctrl+C to stop\n");
    fflush(stdout);

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    pw_init(NULL, NULL);

    struct pw_main_loop* loop = pw_main_loop_new(NULL);
    struct pw_loop* l = pw_main_loop_get_loop(loop);

    struct pw_stream* stream = pw_stream_new_simple(
        l,
        "SineTest",
        pw_properties_new(
            PW_KEY_MEDIA_TYPE, "Audio",
            PW_KEY_MEDIA_CATEGORY, "Playback",
            PW_KEY_MEDIA_ROLE, "Music",
            NULL
        ),
        &stream_events,
        NULL  /* userdata */
    );

    global_stream = stream;

    uint8_t buffer[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));

    const struct spa_pod* params[1];
    params[0] = spa_format_audio_raw_build(&b, SPA_PARAM_EnumFormat,
        &SPA_AUDIO_INFO_RAW_INIT(
            .format = SPA_AUDIO_FORMAT_F32,
            .channels = 2,
            .rate = 48000
        ));

    pw_stream_connect(stream,
                      PW_DIRECTION_OUTPUT,
                      PW_ID_ANY,
                      PW_STREAM_FLAG_AUTOCONNECT |
                      PW_STREAM_FLAG_MAP_BUFFERS |
                      PW_STREAM_FLAG_RT_PROCESS,
                      params, 1);

    printf("Playing...\n");
    fflush(stdout);

    /* Run for 5 seconds */
    for (int i = 0; i < 5000 && running; i++) {
        pw_loop_iterate(l, 1000);  /* 1ms */
    }

    printf("Stopping...\n");

    pw_stream_destroy(stream);
    pw_main_loop_destroy(loop);
    pw_deinit();

    printf("Done.\n");
    return 0;
}
