#ifndef QMAJIK_DSPAPI_H
#define QMAJIK_DSPAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for graphics and text display. */
int draw_game_text(int color, char far *text);
int draw_game_text_at(int color, int x, int y, char far *text);
int draw_layered_viewport_border();
int draw_packed_glyph();
int initialize_alternate_text_layout QMAJIK_CALL_PARAMS((void));
int initialize_graph_backing_buffers QMAJIK_CALL_PARAMS((void));
int initialize_graphics_resources QMAJIK_CALL_PARAMS((void));
int initialize_graphics_text_layout QMAJIK_CALL_PARAMS((void));
int load_packed_pictures QMAJIK_CALL_PARAMS((void));
int load_reaction_resource(char far *name, int x, int y, int unused_style, int unused_mode);
int open_options_menu(void);
int play_alternating_tones();
int play_random_noise();
int play_sound_effect();
int play_tone_sweep();
int run_modal_wait QMAJIK_CALL_PARAMS((void));
int show_splash_art QMAJIK_CALL_PARAMS((int picture));
int show_title_information QMAJIK_CALL_PARAMS((void));

#endif
