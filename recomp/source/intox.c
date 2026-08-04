#include "gstate.h"
/* Randomized intoxication/status changes recovered from MAJIK.EXE. */

/* Partial view of the 28-byte stats block at creature+0x14 (catalog
   section 4); the pace byte and the first two base stats are the ones
   the intoxication erodes. */
struct intoxication_status {
    unsigned char stat_copy[6];        /* +0x00: working copies of the six base stats */
    unsigned char base_strength;       /* +0x06: first base stat ("you are weaker") */
    unsigned char base_agility;        /* +0x07: second base stat ("you are less agile") */
    unsigned char stats_base_rest[4];  /* +0x08: the remaining base stats */
    unsigned char to_hit;              /* +0x0c: seventh stat (to-hit in combat) */
    unsigned char damage;              /* +0x0d: eighth stat (damage in combat) */
    int maximum_hit_points;            /* +0x0e */
    int hit_points;                    /* +0x10: current hit points */
    unsigned char morale;              /* +0x12 */
    unsigned char mana;                /* +0x13 */
    long experience;                   /* +0x14 */
    unsigned char pace_now;            /* +0x18: working pace */
    unsigned char pace;                /* +0x19: pace trait; raised for "you are slower" */
};

/* Partial view of a creature record (catalog section 3). */
struct intoxication_actor {
    struct intoxication_actor far *next;      /* +0x00: pool-record chain */
    struct intoxication_actor far *previous;  /* +0x04 */
    void far *effects;                        /* +0x08: the creature's effect chain */
    void far *target;                         /* +0x0c: actor link (chase target) */
    void far *quarry;                         /* +0x10: what it has fixed on */
    struct intoxication_status far *status;   /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;                    /* +0x18: role unrecorded */
    void far *slots;                          /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;                    /* +0x20: role unrecorded */
    int stored_moves;                         /* +0x24: banked turn credit */
    unsigned char variant;                    /* +0x26: variant template index */
    unsigned char kind_index;                 /* +0x27: creature-kind index */
    unsigned char level;                      /* +0x28 */
    unsigned char armour;                     /* +0x29 */
    unsigned char shield;                     /* +0x2a */
    unsigned char row;                        /* +0x2b: the square it stands on */
    unsigned char column;                     /* +0x2c */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct intoxication_shared_state {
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
    struct intoxication_actor far *hero;/* +0x143: the hero (player) pointer */
};

#define shared_intoxication_state \
    (*(struct intoxication_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int random_below();
extern int write_message_line();
extern int path_reaches_coordinate();
extern int strcpy();
extern char far *describe_related_owner();
extern int strcat();
extern void process_all_stages(struct intoxication_actor far *actor);

#ifndef QMAJIK_NATIVE_DATA_STAT
char intoxication_message_buffer[160];
char intoxication_prefix[] = "the ";
char intoxication_seen_suffix[] = " is stiffening";
char intoxication_first_message[] = "you are stiffening";
char intoxication_second_message[] = "you are slower";
char intoxication_third_message[] = "you are weaker";
char intoxication_fourth_message[] = "you are less agile";
#endif

/* With 11-in-20 odds the actor stiffens (reported when visible); then
   three further 11-in-20 rolls each degrade one trait - pace up (slower),
   strength down (weaker), agility down (less agile) - and the hero's
   derived stats are recomputed. */
int apply_random_intoxication(struct intoxication_actor far *actor)
{
    if (random_below(20) < 11) {
        if (shared_intoxication_state.hero == actor) {
            write_message_line(intoxication_first_message);
        } else if (path_reaches_coordinate(
                       shared_intoxication_state.hero,
                       actor->row, actor->column) != 0) {
            strcpy(intoxication_message_buffer,
                                intoxication_prefix);
            strcat(intoxication_message_buffer,
                                 describe_related_owner(actor));
            strcat(intoxication_message_buffer,
                                 intoxication_seen_suffix);
            write_message_line(intoxication_message_buffer);
        }

        if (random_below(20) < 11) {
            if (shared_intoxication_state.hero == actor)
                write_message_line(intoxication_second_message);
            ++actor->status->pace;
        }
        if (random_below(20) < 11) {
            if (shared_intoxication_state.hero == actor)
                write_message_line(intoxication_third_message);
            --actor->status->base_strength;
        }
        if (random_below(20) < 11) {
            if (shared_intoxication_state.hero == actor)
                write_message_line(intoxication_fourth_message);
            --actor->status->base_agility;
        }

        if (shared_intoxication_state.hero == actor)
            process_all_stages(actor);
    }
    return 0;
}
