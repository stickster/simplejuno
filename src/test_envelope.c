/* Test program to verify envelope behavior */
#include "simplejuno/dsp.h"
#include <stdio.h>

int main(void)
{
    float sample_rate = 48000.0f;
    SJEnvelope env;

    sj_env_init(&env, sample_rate);

    /* Set fast ADSR: 10ms attack, 100ms decay, 70% sustain, 200ms release */
    sj_env_set_adsr(&env, 0.01f, 0.1f, 0.7f, 0.2f);

    printf("Envelope test:\n");
    printf("Sample rate: %.0f Hz\n", sample_rate);
    printf("Attack: 10ms, Decay: 100ms, Sustain: 70%%, Release: 200ms\n\n");

    /* Trigger envelope */
    printf("*** GATE ON ***\n");
    sj_env_gate_on(&env);

    /* Process attack phase (should reach ~1.0 in ~10ms = 480 samples) */
    printf("\nAttack phase (first 1000 samples):\n");
    for (int i = 0; i < 1000; i++) {
        float level = sj_env_process(&env);
        if (i % 100 == 0) {
            printf("  Sample %4d: level=%.4f state=%d\n", i, level, env.state);
        }
    }

    /* Sustain for a bit (should hold at 0.7) */
    printf("\nSustain phase (samples 1000-3000):\n");
    for (int i = 1000; i < 3000; i++) {
        float level = sj_env_process(&env);
        if (i % 500 == 0) {
            printf("  Sample %4d: level=%.4f state=%d\n", i, level, env.state);
        }
    }

    /* Release */
    printf("\n*** GATE OFF ***\n");
    sj_env_gate_off(&env);

    printf("\nRelease phase (samples 3000-13000):\n");
    for (int i = 3000; i < 13000; i++) {
        float level = sj_env_process(&env);
        if (i % 1000 == 0 || level < 0.001f) {
            printf("  Sample %4d: level=%.4f state=%d\n", i, level, env.state);
            if (level < 0.001f && env.state == ENV_IDLE) {
                printf("  *** Envelope reached IDLE at sample %d (%.1fms after release) ***\n",
                       i, (i - 3000) / sample_rate * 1000.0f);
                break;
            }
        }
    }

    return 0;
}
