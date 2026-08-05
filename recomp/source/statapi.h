#ifndef QMAJIK_STATAPI_H
#define QMAJIK_STATAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for character status display. */
char far *read_text_input(char far *text);
char far *show_random_rumor(void);
int decode_rumor(char far *text);
int draw_armor_class(qmajik_actor far *actor);
int draw_dungeon_level_heading();
int draw_experience(qmajik_actor far *actor);
int draw_hit_points();
int draw_level(qmajik_actor far *actor);
int draw_mana(qmajik_actor far *actor);
int draw_monster_status_screen(qmajik_actor far *subject);
int draw_time();
int get_item_from_pack(qmajik_actor far *actor);
int parse_number(unsigned char far *text);
int read_and_echo_key(void);
int refresh_creature_panel();
int setup_new_game(void);
int show_monster_status(qmajik_actor far *actor);
int show_rumor_event();
void draw_six_line_panel();

#endif
