#ifndef QMAJIK_DSPAPI_H
#define QMAJIK_DSPAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for graphics and text display. */
int draw_game_text();
int draw_game_text_at();
int draw_layered_viewport_border();
int draw_packed_glyph();
int initialize_alternate_text_layout(void);
int initialize_graph_backing_buffers(void);
int initialize_graphics_resources(void);
int initialize_graphics_text_layout(void);
int load_packed_pictures(void);
int load_reaction_resource();
int open_options_menu();
int play_alternating_tones();
int play_random_noise();
int play_sound_effect();
int play_tone_sweep();
int run_modal_wait(void);
int show_splash_art(int picture);
int show_title_information(void);

#endif
