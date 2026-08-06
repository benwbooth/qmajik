#ifndef QMAJIK_STATAPI_H
#define QMAJIK_STATAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for character status display. */
char far *read_text_input QMAJIK_CALL_PARAMS((char far *text));
char far *show_random_rumor QMAJIK_CALL_PARAMS((void));
int decode_rumor QMAJIK_CALL_PARAMS((char far *text));
int draw_armor_class QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_dungeon_level_heading();
int draw_experience QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_hit_points();
int draw_level QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_mana QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_monster_status_screen QMAJIK_CALL_PARAMS((qmajik_actor far *subject));
int draw_time(void);
int get_item_from_pack QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int parse_number QMAJIK_CALL_PARAMS((unsigned char far *text));
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
int refresh_creature_panel();
int setup_new_game QMAJIK_CALL_PARAMS((void));
int show_monster_status QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int show_rumor_event();
void draw_six_line_panel();

#endif
