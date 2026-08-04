#include "gstate.h"
/* Group-teleport map targeting recovered from MAJIK.EXE. */

/* Creature record view (catalog 3). */
struct target_actor {
    struct target_actor far *next;
    struct target_actor far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
    void far *owner;                /* +0x0c */
    void far *quarry;               /* +0x10 */
    void far *stats;                /* +0x14 */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                /* +0x1c */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 action cost accumulator */
    char variant;                   /* +0x26 */
    char kind_index;                /* +0x27 */
    char level;                     /* +0x28 */
    char armour;                    /* +0x29 */
    char shield;                    /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
    char state_flags;               /* +0x2d */
    unsigned char glyph;            /* +0x2e handed to the view rescroll */
};

struct target_display_cell {
    unsigned char glyph;
    unsigned char flags;            /* bit 1 marks the square changed */
};

typedef struct target_display_cell target_display_row[50];

/* Game-state view (catalog 11). */
struct target_shared_state {
    char game_state_head[0x60];
    unsigned char single_glyph[1];      /* +0x60 one-char string glyphs print through */
    char draw_state[0xaf];              /* +0x61 messages, image pointers, grid ... */
    long wipe_image;                    /* +0x110 saved square image for putimage */
    int view_row;                       /* +0x114 map row of the view corner */
    int view_column;                    /* +0x116 map column of the view corner */
    char clock_and_events[0x23];        /* +0x118 clock, level, events, message line */
    target_display_row far *display;    /* +0x13b glyph/attribute grid */
    void far *creature_list;            /* +0x13f live-creature chain head */
    struct target_actor far *hero;      /* +0x143 the hero pointer */
};

/* Display setup block view: display_mode sits at 0x5_22B1; 0x971 back
   is the setup block at 0x5_1940 (catalog 12). */
struct display_setup {
    char setup_head[0x98b];
    unsigned int step_across;           /* +0x98b square's pixel step across (0x5_22CB) */
    char text_metrics[0x16];            /* +0x98d message x, colours, character sizes */
    unsigned int step_down;             /* +0x9a3 square's pixel step down (0x5_22E3) */
};

#define target_shared (*(struct target_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define display_setup                                             \
    (*(struct display_setup far *)                                 \
         ((unsigned char far *)&display_mode - 2417U))
extern void rebuild_source_lists(void);

static char choose_target_message[] = "teleport group to where?";
static char invalid_target_message[] = "sorry...";

/* The group-teleport action: when the hero carries the kind-0x8a group
   effect he picks a destination (rejected squares fall back to 0,0),
   his related records are collected, his old square is erased and
   repainted, and the collected records are merged back in at the
   target; the view rescrolls if he left it. */
int execute_map_target(struct target_actor far *actor)
{
    int row;
    int column;
    int glyph;
    int far *row_address;
    int far *column_address;
    register int hero_row;
    register int hero_column;

    column = row = 0;
    if (find_record_by_key_8(target_shared.hero->effects,
                             0x8a) != 0) {
        write_message_line(choose_target_message);
        row_address = &row;
        column_address = &column;
        *row_address = target_shared.hero->row;
        *column_address = target_shared.hero->column;
        pick_map_target(target_shared.hero,
                        row_address, column_address);
        row = *row_address;
        column = *column_address;
        if (cell_accepts_object(row, column) == 0) {
            row = 0;
            column = 0;
            write_message_line(invalid_target_message);
        }
    }
    else {
        row = 0;
        column = 0;
    }

    play_sound_effect(13);
    collect_related_nodes(target_shared.hero);
    hero_row = target_shared.hero->row;
    hero_column = target_shared.hero->column;
    rebuild_source_lists();
    glyph = map_cell_glyph(hero_row, hero_column);
    target_shared.display[hero_row][hero_column].glyph = glyph;
    target_shared.display[hero_row][hero_column].flags |= 1;
    if (position_is_in_view(hero_row, hero_column) != 0) {
        moveto(
            (hero_row - target_shared.view_row + 1) *
                display_setup.step_across,
            (hero_column - target_shared.view_column + 1) *
                display_setup.step_down);
        putimage(
            (hero_row - target_shared.view_row + 1) *
                display_setup.step_across,
            (hero_column - target_shared.view_column + 1) *
                display_setup.step_down,
            target_shared.wipe_image, 0);
        target_shared.single_glyph[0] = glyph;
        draw_game_text(0, target_shared.single_glyph);
    }
    merge_source_lists(row, column);
    if (record_is_in_view(target_shared.hero) == 0) {
        adjust_scrolling_view(target_shared.hero->row,
                              target_shared.hero->column,
                              0, 4, target_shared.hero->glyph);
    }
    refresh_actor_view_edges(target_shared.hero);
    actor->stored_moves += actor_minimum_value(actor);
    return 1;
}
