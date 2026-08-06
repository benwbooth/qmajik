#ifndef QMAJIK_STVCALL_H
#define QMAJIK_STVCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the character status display Turbo C translation unit. */
int add_text_list_entry(void far *object, char far *suffix);
int apply_all_related_records QMAJIK_CALL_PARAMS((qmajik_actor far *owner));
void far *choose_related_record QMAJIK_CALL_PARAMS((qmajik_actor far *owner));
int clear_screen_entries();
void far * clone_object_record();
qmajik_actor far *create_creature(int kind_index, int variant, int form, int level);
int decode_rumor QMAJIK_CALL_PARAMS((char far *text));
int detach_and_free_effect();
int detach_and_free_object_run();
int draw_armor_class QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_dungeon_level_heading();
int draw_experience QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_game_text(int color, char far *text);
int draw_game_text_at(int color, int x, int y, char far *text);
int draw_hit_points();
int draw_image_run QMAJIK_CALL_PARAMS((int column, int row));
int draw_layered_viewport_border();
int draw_level QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_mana QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_monster_status_screen QMAJIK_CALL_PARAMS((qmajik_actor far *subject));
void draw_six_line_panel();
int draw_time(void);
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
qmajik_actor far * find_visible_actor();
char far * format_item_display_name();
int get_item_from_pack QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int initialize_alternate_text_layout QMAJIK_CALL_PARAMS((void));
int initialize_graphics_text_layout QMAJIK_CALL_PARAMS((void));
int insert_inventory_chain();
qmajik_item far * manufacture_item();
int pace_after_effects();
int parse_number QMAJIK_CALL_PARAMS((unsigned char far *text));
int pick_map_target();
int play_sound_effect();
int random_below();
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
unsigned read_key_code();
char far *read_text_input QMAJIK_CALL_PARAMS((char far *text));
int redraw_map_viewport();
int refresh_creature_panel();
int report_cell_group_failure(char far *message);
int run_tag_items();
void far * select_held_item_by_category();
void far *select_menu_list_record(char far *prompt, int open_full_page_immediately);
int setup_new_game QMAJIK_CALL_PARAMS((void));
int show_monster_status QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
char far *show_random_rumor QMAJIK_CALL_PARAMS((void));
int show_rumor_event();
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strcat(char far *destination, char far *source);
#else
#ifdef __clang__
#include <string.h>
#else
char far *strcat(char far *destination, const char far *source);
#endif
#endif
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strcpy(char far *destination, char far *source);
#else
#ifdef __clang__
#include <string.h>
#else
char far *strcpy(char far *destination, const char far *source);
#endif
#endif
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strlen QMAJIK_CALL_PARAMS((char far *text));
#else
#ifdef __clang__
#include <string.h>
#else
unsigned int strlen(const char far *text);
#endif
#endif
int total_actor_effect();
int unlink_actor_node();
int walk_mutating_effects();
int write_message_line(char far *text);
long atol();
int cleardevice();
long clock();
void closegraph();
void exit();
int getx();
int gety();
int moveto();
int putimage();
int read();
void rectangle();
void restorecrtmode();
void setcolor();
void setfillstyle();
int sprintf(char far *destination, const char far *format, ...);

#endif
