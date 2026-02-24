/* Test with absolute minimal settings */
#include "simplejuno/engine.h"
#include <stdio.h>
#include <pipewire/pipewire.h>

typedef struct PipeWireBackend PipeWireBackend;
extern PipeWireBackend* pipewire_backend_new(SJEngine* engine, float sample_rate);
extern void pipewire_backend_free(PipeWireBackend* backend);
extern struct pw_main_loop* pipewire_backend_get_loop(PipeWireBackend* backend);

int main(void)
{
    printf("Simple synth test\n");

    SJEngine* engine = sj_engine_new(48000.0f);

    /* Use default parameters - don't change anything */
    printf("Using all default parameters\n");

    PipeWireBackend* backend = pipewire_backend_new(engine, 48000.0f);
    struct pw_main_loop* main_loop = pipewire_backend_get_loop(backend);
    struct pw_loop* loop = pw_main_loop_get_loop(main_loop);

    printf("Playing single note...\n");
    sj_engine_note_on(engine, 60, 100);

    for (int i = 0; i < 3000; i++) {
        pw_loop_iterate(loop, 1000);
    }

    printf("Stopping\n");
    pipewire_backend_free(backend);
    sj_engine_free(engine);

    return 0;
}
