/* SPDX-License-Identifier: GPL-3.0-only */
/* Diagnostic-only timing monitor. Never removes a sounding swarm. */
#pragma once
static uint8_t smk37_shed_over, smk37_shed_req;
static void smk37_audio_budget_begin(void)
{
    smk37_shed_req = 0;
}
#define SMK37_AUDIO_LIMIT_TICKS ((HALF_FRAMES * 1000000u / FS) * 85u / 100u * FM1_TICKS_PER_US)
static void smk37_audio_budget_end(uint32_t ticks)
{
    const uint32_t threshold = SMK37_AUDIO_LIMIT_TICKS;
    smk37_shed_over = (uint8_t)(smk37_shed_over << 1 | (ticks > threshold));
    if ((smk37_shed_over & 3u) == 3u) smk37_shed_req = 1;
}
