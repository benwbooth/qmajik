#ifndef QMAJIK_DSPCALL_H
#define QMAJIK_DSPCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the graphics and text display Turbo C translation unit. */
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_bytes();
int clear_message_area();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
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
int mark_square(int row, int column, int ignored_level);
int open_options_menu(void);
int play_alternating_tones(qmajik_speaker_frequency first_frequency,
                           qmajik_speaker_frequency second_frequency,
                           qmajik_tone_delay duration, int repeats);
/* Keep this declaration non-prototyped in the DOS ABI.  The recovered caller
   passes unsuffixed durations above 32767 with C89's 32-bit default argument
   width, while the callee intentionally consumes the low 16-bit duration.
   This is part of the original Turbo C calling convention, not an address or
   layout workaround. */
int play_random_noise QMAJIK_CALL_PARAMS((
    qmajik_speaker_frequency base,
    qmajik_noise_width width,
    qmajik_sound_duration duration));
int play_sound_effect(qmajik_sound_effect effect);
int play_tone_sweep(qmajik_speaker_frequency frequency,
                    qmajik_speaker_frequency end,
                    qmajik_tone_delay duration, int step);
unsigned int pointer_flag_mask QMAJIK_CALL_PARAMS((qmajik_event_record far *record));
int position_in_bounds();
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
unsigned int read_key_code();
int record_value_plus();
int roll_dice_total();
int run_modal_wait QMAJIK_CALL_PARAMS((void));
int show_splash_art QMAJIK_CALL_PARAMS((int picture));
int show_title_information QMAJIK_CALL_PARAMS((void));
#include "legstr.h"
#include "leglen.h"
int text_different QMAJIK_CALL_PARAMS((char far *left, char far *right));
int unlink_and_recycle_record(qmajik_pool_record far *record);
int write_message_line(char far *text);
int bioskey();
int cleardevice();
long clock();
int close();
void closegraph();
void delay();
void draw_title_art();
void draw_title_text();
void exit();
void farfree();
void far *farmalloc(unsigned long bytes);
int filelength();
int getch();
void far * getdrivername();
int getgraphmode();
void getimage();
void getviewsettings();
int getx();
int gety();
void far * grapherrormsg();
int graphresult();
int imagesize();
void initgraph();
void far * malloc();
int moveto();
void nosound();
int open();
void outtext();
void outtextxy();
int printf();
int putimage();
void putpixel();
int rand();
int read();
void rectangle();
void restorecrtmode();
void setcolor();
void setfillstyle();
void setgraphmode();
void setlinestyle();
void settextjustify();
void settextstyle();
void setusercharsize();
void setwritemode();
void sound();
int sprintf(char far *destination, const char far *format, ...);
int textheight();
int textwidth();

#endif
