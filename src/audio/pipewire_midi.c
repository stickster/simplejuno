/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file pipewire_midi.c
 * @brief PipeWire MIDI input backend
 */

#include "simplejuno/engine.h"
#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <spa/pod/builder.h>
#include <spa/pod/parser.h>
#include <spa/utils/result.h>
#include <spa/control/control.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Forward declaration */
void sj_midi_process_message(SJEngine* engine, const uint8_t* data, size_t size);

typedef struct {
    struct pw_stream* stream;
    SJEngine* engine;
} PipeWireMidiBackend;

static void on_midi_process(void* userdata)
{
    PipeWireMidiBackend* backend = (PipeWireMidiBackend*)userdata;
    struct pw_buffer* b;
    struct spa_buffer* buf;
    struct spa_pod* pod;
    struct spa_pod_control* control;

    if ((b = pw_stream_dequeue_buffer(backend->stream)) == NULL) {
        return;
    }

    buf = b->buffer;
    if (buf->datas[0].data == NULL) {
        pw_stream_queue_buffer(backend->stream, b);
        return;
    }

    /* Process MIDI events from the buffer */
    pod = spa_pod_from_data(buf->datas[0].data, buf->datas[0].maxsize,
                            buf->datas[0].chunk->offset, buf->datas[0].chunk->size);

    if (pod == NULL) {
        pw_stream_queue_buffer(backend->stream, b);
        return;
    }

    /* Iterate through MIDI events in the sequence */
    SPA_POD_SEQUENCE_FOREACH((struct spa_pod_sequence*)pod, control) {
        /* Check if this is a MIDI control event */
        switch (control->type) {
            case SPA_CONTROL_Midi: {
                /* MIDI data is in the control value as raw bytes */
                const uint8_t* midi_data = (const uint8_t*)SPA_POD_BODY(&control->value);
                uint32_t midi_size = SPA_POD_BODY_SIZE(&control->value);
                sj_midi_process_message(backend->engine, midi_data, midi_size);
                break;
            }
            default:
                break;
        }
    }

    pw_stream_queue_buffer(backend->stream, b);
}

static const struct pw_stream_events midi_stream_events = {
    PW_VERSION_STREAM_EVENTS,
    .process = on_midi_process,
};

PipeWireMidiBackend* pipewire_midi_backend_new(struct pw_loop* loop, SJEngine* engine)
{
    PipeWireMidiBackend* backend = (PipeWireMidiBackend*)calloc(1, sizeof(PipeWireMidiBackend));
    if (!backend) {
        return NULL;
    }

    backend->engine = engine;

    /* Create MIDI input stream */
    backend->stream = pw_stream_new_simple(
        loop,
        "SimpleJuno MIDI In",
        pw_properties_new(
            PW_KEY_MEDIA_TYPE, "Midi",
            PW_KEY_MEDIA_CATEGORY, "Capture",
            PW_KEY_MEDIA_ROLE, "Music",
            NULL
        ),
        &midi_stream_events,
        backend
    );

    if (!backend->stream) {
        fprintf(stderr, "Failed to create MIDI stream\n");
        free(backend);
        return NULL;
    }

    /* Set up MIDI format */
    uint8_t buffer[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));

    const struct spa_pod* params[1];
    params[0] = spa_pod_builder_add_object(&b,
        SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
        SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_application),
        SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_control));

    /* Connect MIDI stream */
    pw_stream_connect(backend->stream,
                      PW_DIRECTION_INPUT,
                      PW_ID_ANY,
                      PW_STREAM_FLAG_AUTOCONNECT |
                      PW_STREAM_FLAG_MAP_BUFFERS |
                      PW_STREAM_FLAG_RT_PROCESS,
                      params, 1);

    printf("MIDI input initialized\n");
    return backend;
}

void pipewire_midi_backend_free(PipeWireMidiBackend* backend)
{
    if (backend) {
        if (backend->stream) {
            pw_stream_destroy(backend->stream);
        }
        free(backend);
    }
}
