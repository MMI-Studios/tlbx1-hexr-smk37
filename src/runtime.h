/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef HEXR_RUNTIME_H
#define HEXR_RUNTIME_H
#include "display.h"
#include "engine.h"
#include "effects.h"
void af_init(void);
void hx_capture(void);
int hx_restore(const uint8_t *);
int td_analog_motion(unsigned value,unsigned anchor);
unsigned vf_knob(unsigned);
void af_render_q15(int32_t *,unsigned);
void af_render(unsigned);
float *af_output(void);
void af_button(unsigned,int,unsigned);
void af_pad(unsigned,int);
void af_key(unsigned,unsigned);
void af_encoder(unsigned,int);
void af_fader(unsigned,unsigned);
void af_wheel(unsigned,int);
void af_midi(unsigned,unsigned,unsigned);
unsigned af_midi_channel(void); /* 0-15: USB MIDI send channel */
int af_octave(void);
void af_release(void);
void af_draw(void);
unsigned af_pad_lights(unsigned);
unsigned af_button_lights(void);
void af_hardware_metrics(unsigned,unsigned);
void af_hardware_profile(unsigned,unsigned,unsigned);
void af_hardware_worker(unsigned,unsigned,unsigned);
void af_hardware_overload(const uint32_t*);
unsigned af_voice_count(void);
unsigned af_control_get(unsigned);
const int16_t *af_visual_data(void);
const uint16_t *af_visual_bins(void);
float vf_get(unsigned);
int vf_set(unsigned,float);
unsigned hx_cell(unsigned,unsigned,unsigned);
int hx_write(unsigned,unsigned,unsigned,unsigned);
float vf_meta(unsigned,unsigned);
const char *vf_label(unsigned);
unsigned vf_setting(unsigned);
int vf_set_setting(unsigned,unsigned);
unsigned vf_preset_count(void);
const char *vf_preset_name(unsigned);
int vf_preset_load(unsigned);
unsigned vf_preset_loaded(void);
#endif
