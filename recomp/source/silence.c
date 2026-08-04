#include "gstate.h"
/* Cell-applied silence effect recovered from MAJIK.EXE. */

/* One 8-byte grid entry (catalog section 9). */
struct map_cell {
    int floor_index;      /* +0x00: slot in the owner/floor list table */
    int actor_index;      /* +0x02: slot in the creature list table at 0x40ace */
    int effect_index;     /* +0x04: slot in the record list table at 0x40ad2 */
    int terrain;          /* +0x06: the position's kind word */
};

typedef struct map_cell map_row[50];

/* Partial view of a creature record (catalog section 3); only its state
   bits are read here. */
struct actor_record {
    struct actor_record far *next;     /* +0x00: pool-record chain */
    struct actor_record far *previous; /* +0x04 */
    void far *effects;                 /* +0x08: the creature's effect chain */
    void far *target;                  /* +0x0c: actor link (chase target) */
    void far *quarry;                  /* +0x10: what it has fixed on */
    void far *stats;                   /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;             /* +0x18: role unrecorded */
    void far *slots;                   /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;             /* +0x20: role unrecorded */
    int stored_moves;                  /* +0x24: banked turn credit */
    unsigned char variant;             /* +0x26: variant template index */
    unsigned char kind_index;          /* +0x27: creature-kind index */
    unsigned char level;               /* +0x28 */
    unsigned char armour;              /* +0x29 */
    unsigned char shield;              /* +0x2a */
    unsigned char row;                 /* +0x2b: the square it stands on */
    unsigned char column;              /* +0x2c */
    unsigned char state_flags;         /* +0x2d: bit 4 is one of the exclusive mode bits */
};

/* Effect record whose magnitude carries the silence strength. */
struct source_record {
    struct source_record far *next;     /* +0x00: pool-record chain */
    struct source_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude - the silence strength */
};

/* Effect record head as walked by the finder. */
struct effect_record {
    struct effect_record far *next;     /* +0x00: pool-record chain */
    void far *previous;                 /* +0x04 */
    int kind;                           /* +0x08: record kind */
};

struct record_slot {
    void far *record;
};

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

/* Partial view of the list-table region at 0x40ac0 (catalog section 9). */
struct shared_record_tables {
    char table_head[10];                    /* +0x00: bytes ahead of the tables; role unrecorded */
    struct record_slot far *floor_slots;    /* +0x0a: owner/floor lists at 0x40aca */
    struct record_slot far *actor_slots;    /* +0x0e: creature lists at 0x40ace */
    struct record_slot far *effect_slots;   /* +0x12: record lists at 0x40ad2 */
};

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
#define shared_record_tables \
    (*(struct shared_record_tables far *)(&actor_detach_error - 10U))
extern void far *find_record_by_key_8();
extern void far *create_word_record();
extern void add_node_chain_to_cell();
extern int write_message_line();
extern int select_record_mode();

#ifndef QMAJIK_NATIVE_DATA_STAT
char silenced_message[] = "you are silenced!";
char muffled_spell_message[] = "the spellcast is muffled!";
#endif

/* Silence the square: unless it already carries a muffling record (kind
   0x98), drop one holding the strength; a hero standing there is told,
   and one caught mid-spellcast (state bit 4) has the cast muffled. */
int apply_cell_silence(struct source_record far *source,
                       int row, int column)
{
    struct effect_record far *effect;
    struct actor_record far *actor;

    if (shared_record_tables.effect_slots[
            shared_map_state.map_cells[row][column].effect_index].record != 0 &&
        find_record_by_key_8(
            (struct effect_record far *)shared_record_tables.effect_slots[
                shared_map_state.map_cells[row][column].effect_index].record,
            0x98) != 0)
        return 1;

    effect = create_word_record(0x98, 0, source->amount, 0, 0);
    add_node_chain_to_cell(row, column, effect);

    actor = (struct actor_record far *)
        shared_record_tables.actor_slots[
            shared_map_state.map_cells[row][column].actor_index].record;
    if (actor != 0 && actor == shared_map_state.hero) {
        write_message_line(silenced_message);
        if ((actor->state_flags & 4) != 0) {
            select_record_mode(actor, 1);
            write_message_line(muffled_spell_message);
        }
    }
    return 1;
}
