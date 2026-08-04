#include "gstate.h"
/* Visible item light/darkness expiry message and dispatch recovered from MAJIK.EXE. */

/* Partial view of the item record the effect hangs from (catalog
   section 6); its flags word reads 0x80 once the record is released. */
struct actor_record {
    struct actor_record far *next;     /* +0x00: pool-record chain */
    struct actor_record far *previous; /* +0x04 */
    int level;                         /* +0x08: the clamped level the factory fills */
    unsigned char quality;             /* +0x0a */
    unsigned char appearance;          /* +0x0b: copied from the descriptor */
    unsigned char grade;               /* +0x0c: copied from the descriptor */
    unsigned char row;                 /* +0x0d: the square it lies on */
    unsigned char column;              /* +0x0e */
    unsigned char variant;             /* +0x0f: variant within the kind's table */
    int flags;                         /* +0x10: item flags; 0x80 marks a released record */
};

/* The expiring effect record: kind 0x8010/0x8011 name the light/darkness
   master variants, and the flags word reads 0x80 once released. */
struct effect_record {
    struct effect_record far *next;     /* +0x00: pool-record chain */
    struct effect_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind (top bit = master-variant index) */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: flags word; 0x80 marks a released record */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct shared_actor_state_record {
    unsigned char dgroup_head[10];      /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;   /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                     /* +0x0c: map-view squares across */
    int view_height;                    /* +0x0e: map-view squares down */
    int column_steps[10];               /* +0x10: per-direction column deltas */
    int row_steps[10];                  /* +0x24: per-direction row deltas */
    int direction_pairs[20];            /* +0x38: direction-walk word pairs (see gridcalc.c) */
    char glyph_echo[2];                 /* +0x60: one-character string glyphs are drawn through */
    int spare_view_words[5];            /* +0x62: role unrecorded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    char far *state_texts[36];          /* +0x6e: far pointers into the state string block */
    int spare_text_word;                /* +0xfe: role unrecorded */
    void far *run_image;                /* +0x100: run image / wipe tile */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte entries */
    void far *spare_pointer;            /* +0x10c: role unrecorded */
    void far *wipe_image;               /* +0x110: saved square image the view is repaired with */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char spare_clock_bytes[6];          /* +0x118: role unrecorded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    char spare_level_bytes[7];          /* +0x122: role unrecorded */
    int shown_top;                      /* +0x129: last-drawn view corner */
    int shown_left;                     /* +0x12b */
    char spare_shown_bytes[4];          /* +0x12d: role unrecorded */
    void far *event_queue;              /* +0x131: event/holder list head */
    void far *focus_actor;              /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen_cells;             /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct actor_record far *hero;      /* +0x143: the hero (player) pointer */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int path_reaches_coordinate();
extern int strcpy();
extern int strcat();
extern char far *format_item_display_name(struct actor_record far *actor);
extern int write_message_line();
extern void dispatch_action_chain(struct actor_record far *actor,
                               struct effect_record far *effect);

#ifndef QMAJIK_NATIVE_DATA_STAT
char visible_effect_message[64];
char visible_effect_prefix_one[] = "the light from the";
char visible_effect_prefix_two[] = "the darkness from the";
char visible_effect_suffix[] = " goes out!";
#endif

/* When a placed item's light (kind 0x8010, -32752) or darkness (0x8011,
   -32751) effect expires within the hero's sight, report "the light/
   darkness from the <item> goes out!", then dispatch the effect's action
   chain.  Released records (flag word 0x80) are skipped. */
int report_visible_effect(struct actor_record far *actor,
                          struct effect_record far *effect)
{
    if (actor != 0 && actor->flags != 0x80 && effect->flags != 0x80 &&
        actor->row != 0 && actor->column != 0) {
        if (path_reaches_coordinate(shared_actor_state.hero,
                             actor->row, actor->column) != 0) {
            if (effect->kind == -32752)
                strcpy(visible_effect_message,
                                visible_effect_prefix_one);
            if (effect->kind == -32751)
                strcpy(visible_effect_message,
                                visible_effect_prefix_two);
            strcat(visible_effect_message,
                              format_item_display_name(actor));
            strcat(visible_effect_message,
                              visible_effect_suffix);
            write_message_line(visible_effect_message);
        }
        dispatch_action_chain(actor, effect);
    }
    return 1;
}
