/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file chorus.c
 * @brief Bucket-brigade style chorus effect (JUNO-60 style)
 */

#include "simplejuno/dsp.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* JUNO-60 chorus parameters */
#define CHORUS_MIN_DELAY_MS 2.0f   /* Minimum delay time */
#define CHORUS_MAX_DELAY_MS 8.0f   /* Maximum delay time */
#define CHORUS_DEPTH 0.5f          /* Modulation depth */

struct SJChorus {
    float* delay_buffer_left;
    float* delay_buffer_right;
    int buffer_size;
    int write_pos;
    SJLFO lfo1;
    SJLFO lfo2;
    bool chorus1_enabled;
    bool chorus2_enabled;
    float sample_rate;
};

static void sj_chorus_init(SJChorus* chorus, float sample_rate);

SJChorus* sj_chorus_new(float sample_rate)
{
    SJChorus* chorus = (SJChorus*)calloc(1, sizeof(SJChorus));
    if (!chorus) {
        return NULL;
    }

    sj_chorus_init(chorus, sample_rate);
    return chorus;
}

static void sj_chorus_init(SJChorus* chorus, float sample_rate)
{
    /* Delay buffer large enough for max delay time */
    chorus->buffer_size = (int)(sample_rate * CHORUS_MAX_DELAY_MS / 1000.0f) + 1;
    chorus->delay_buffer_left = (float*)calloc(chorus->buffer_size, sizeof(float));
    chorus->delay_buffer_right = (float*)calloc(chorus->buffer_size, sizeof(float));
    chorus->write_pos = 0;
    chorus->sample_rate = sample_rate;

    /* Initialize LFOs for chorus I (0.4Hz) and chorus II (0.6Hz) */
    sj_lfo_init(&chorus->lfo1, sample_rate);
    sj_lfo_set_frequency(&chorus->lfo1, 0.4f);
    sj_lfo_set_waveform(&chorus->lfo1, true);  /* Triangle wave */

    sj_lfo_init(&chorus->lfo2, sample_rate);
    sj_lfo_set_frequency(&chorus->lfo2, 0.6f);
    sj_lfo_set_waveform(&chorus->lfo2, true);  /* Triangle wave */

    chorus->chorus1_enabled = false;
    chorus->chorus2_enabled = false;
}

void sj_chorus_free(SJChorus* chorus)
{
    if (!chorus) {
        return;
    }

    if (chorus->delay_buffer_left) {
        free(chorus->delay_buffer_left);
    }
    if (chorus->delay_buffer_right) {
        free(chorus->delay_buffer_right);
    }
    free(chorus);
}

void sj_chorus_set_enabled(SJChorus* chorus, bool chorus1, bool chorus2)
{
    chorus->chorus1_enabled = chorus1;
    chorus->chorus2_enabled = chorus2;
}

/* Linear interpolation for fractional delay */
static inline float read_delay(float* buffer, int buffer_size, int write_pos, float delay_samples)
{
    /* Calculate read position */
    float read_pos_float = write_pos - delay_samples;
    while (read_pos_float < 0) {
        read_pos_float += buffer_size;
    }

    /* Integer and fractional parts */
    int read_pos_int = (int)read_pos_float;
    float frac = read_pos_float - read_pos_int;

    /* Wrap around */
    read_pos_int = read_pos_int % buffer_size;
    int read_pos_next = (read_pos_int + 1) % buffer_size;

    /* Linear interpolation */
    return buffer[read_pos_int] * (1.0f - frac) + buffer[read_pos_next] * frac;
}

void sj_chorus_process(SJChorus* chorus, float input_left, float input_right,
                       float* output_left, float* output_right)
{
    /* If no chorus enabled, pass through */
    if (!chorus->chorus1_enabled && !chorus->chorus2_enabled) {
        *output_left = input_left;
        *output_right = input_right;
        return;
    }

    /* Write input to delay buffers */
    chorus->delay_buffer_left[chorus->write_pos] = input_left;
    chorus->delay_buffer_right[chorus->write_pos] = input_right;

    /* Get LFO values */
    float lfo1_val = sj_lfo_process(&chorus->lfo1);
    float lfo2_val = sj_lfo_process(&chorus->lfo2);

    /* Calculate modulated delay time in samples */
    float base_delay_ms = (CHORUS_MIN_DELAY_MS + CHORUS_MAX_DELAY_MS) / 2.0f;
    float delay_range_ms = (CHORUS_MAX_DELAY_MS - CHORUS_MIN_DELAY_MS) / 2.0f;

    /* Combine LFO modulation if both choruses enabled */
    float mod_amount = 0.0f;
    if (chorus->chorus1_enabled) {
        mod_amount += lfo1_val * CHORUS_DEPTH;
    }
    if (chorus->chorus2_enabled) {
        mod_amount += lfo2_val * CHORUS_DEPTH * 0.8f;  /* Chorus II is slightly less deep */
    }

    /* Calculate delay times (left and right inverted for stereo width) */
    float delay_left_ms = base_delay_ms + (mod_amount * delay_range_ms);
    float delay_right_ms = base_delay_ms - (mod_amount * delay_range_ms);  /* Inverted */

    float delay_left_samples = delay_left_ms * chorus->sample_rate / 1000.0f;
    float delay_right_samples = delay_right_ms * chorus->sample_rate / 1000.0f;

    /* Read from delay buffers with interpolation */
    float delayed_left = read_delay(chorus->delay_buffer_left, chorus->buffer_size,
                                    chorus->write_pos, delay_left_samples);
    float delayed_right = read_delay(chorus->delay_buffer_right, chorus->buffer_size,
                                     chorus->write_pos, delay_right_samples);

    /* Mix dry and wet (50/50 mix like the original JUNO-60) */
    *output_left = (input_left + delayed_left) * 0.5f;
    *output_right = (input_right + delayed_right) * 0.5f;

    /* Advance write position */
    chorus->write_pos = (chorus->write_pos + 1) % chorus->buffer_size;
}
