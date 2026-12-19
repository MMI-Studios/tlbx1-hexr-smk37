/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#define FE_RATE 44100u
#define ROWS 64
#define CHANNELS 4
#define SAMPLES 16
#define PATTERNS 8
enum { NONE,POS,CHANCE,RANDOM_INST,MICRO,ROLL,TRANCE,CANCEL };
/* Note 0 = empty, 1..128 = MIDI + 1, 129 = off.
 * Velocity and pan store percentages plus one, zero means inherited. */
typedef struct { uint8_t note,inst,vel,pan,cmd[2],arg[2]; } Cell;
typedef struct { uint8_t level,attack,decay,release,cutoff,pitch; } Tone;
typedef struct {
 Cell row[ROWS][CHANNELS];
 Tone tone[SAMPLES];
 uint8_t fx[7],tempo,volume[4];
} Pattern;
extern Pattern patterns[PATTERNS];
extern unsigned edit,channel;
void fe_init(void);
void fe_reset(void);
void fe_row(unsigned pattern,unsigned row,unsigned frames);
void fe_render(int32_t*,unsigned);
void fe_preview(unsigned lane,unsigned note,unsigned instrument,unsigned velocity);
void fe_off(unsigned lane);
unsigned fe_count(void);
extern const char *const names[SAMPLES];
const char *fe_sample_name(unsigned slot);
