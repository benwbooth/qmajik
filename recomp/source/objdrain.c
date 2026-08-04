#include "gstate.h"
/* Spoiled-food drain on the square's occupant recovered from MAJIK.EXE. */

/* Partial view of the 28-byte stats block at creature+0x14 (catalog
   section 4). */
struct actor_status {
    unsigned char stat_copy[6];        /* +0x00: working copies of the six base stats */
    unsigned char stats_base[6];       /* +0x06: the six base stats */
    unsigned char to_hit;              /* +0x0c: seventh stat (to-hit in combat) */
    unsigned char damage;              /* +0x0d: eighth stat (damage in combat) */
    int maximum_hit_points;            /* +0x0e */
    int hit_points;                    /* +0x10: current hit points */
};

/* Partial view of a creature record (catalog section 3). */
struct actor_record {
    struct actor_record far *next;     /* +0x00: pool-record chain */
    struct actor_record far *previous; /* +0x04 */
    void far *effects;                 /* +0x08: the creature's effect chain */
    void far *target;                  /* +0x0c: actor link (chase target) */
    void far *quarry;                  /* +0x10: what it has fixed on */
    struct actor_status far *status;   /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;             /* +0x18: role unrecorded */
    void far *slots;                   /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;             /* +0x20: role unrecorded */
    int stored_moves;                  /* +0x24: banked turn credit */
    unsigned char variant;             /* +0x26: variant template index */
    unsigned char kind_index;          /* +0x27: creature-kind index */
    unsigned char level;               /* +0x28: gates the follow-up poisoning */
};

/* Partial view of the record naming the square (item family, catalog
   section 6); only its coordinates are read. */
struct position_record {
    struct position_record far *next;     /* +0x00: pool-record chain */
    struct position_record far *previous; /* +0x04 */
    int level;                            /* +0x08: the clamped level the factory fills */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b: copied from the descriptor */
    unsigned char grade;                  /* +0x0c: copied from the descriptor */
    unsigned char row;                    /* +0x0d: the square it lies on */
    unsigned char column;                 /* +0x0e */
};

/* Effect record whose magnitude carries the spoiled-food strength. */
struct source_effect {
    struct source_effect far *next;     /* +0x00: pool-record chain */
    struct source_effect far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude - the drain strength */
};

/* One 8-byte grid entry (catalog section 9). */
struct map_cell {
    int floor_index;      /* +0x00: slot in the owner/floor list table */
    int actor_index;      /* +0x02: slot in the creature list table at 0x40ace */
    int record_index;     /* +0x04: slot in the record list table */
    int terrain;          /* +0x06: the position's kind word */
};

typedef struct map_cell map_row[50];

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct shared_map_state_record {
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
    map_row far *map_cells;             /* +0x108: the 100x50 grid of 8-byte entries */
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

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
/* The creature list table at 0x40ace (the anchor public sits at 0x40aca). */
#define creature_lists \
    (*(struct actor_record far * far * far *)(&actor_detach_error + 4U))
extern int write_message_line();
extern int add_random_rolls(int count, int sides, int bonus);
extern void far *destroy_actor();
extern int apply_poison_damage();

#ifndef QMAJIK_NATIVE_DATA_STAT
char object_missing_message[] = "sd1";
char object_self_message[] = "you ate the spoiled food!";
char object_other_message[] = "it ate the spoiled food!";
#endif

/* Make whoever stands on the square eat the spoiled food: report it,
   drain d10 hit points (dying below zero), and poison the eater when the
   drain strength beats its level.  "sd1" is the debug marker for an
   empty square. */
int drain_positioned_actor(struct position_record far *position,
                           struct source_effect far *source)
{
    struct actor_record far *actor;

    actor = creature_lists[
        shared_map_state.map_cells[position->row][position->column]
            .actor_index];
    if (actor == 0) {
        write_message_line(object_missing_message);
        return 0;
    }
    if (shared_map_state.hero == actor)
        write_message_line(object_self_message);
    else
        write_message_line(object_other_message);

    actor->status->hit_points -= add_random_rolls(1, 1, 10);
    if (actor->status->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }
    if (source->amount > actor->level)
        apply_poison_damage(actor, source);
    return 0;
}
