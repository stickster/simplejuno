/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file vca.c
 * @brief Voltage-controlled amplifier
 */

#include "simplejuno/dsp.h"

/* VCA is essentially just gain control
 * The BA662 chip in the JUNO-60 provides linear VCA characteristics
 * For now, we just apply the envelope and master volume
 */

float sj_vca_process(float input, float envelope, float level)
{
    return input * envelope * level;
}
