#include "gstate.h"
/* Map-field creation and fire replacement recovered from MAJIK.EXE. */

/* Effect record head down to its contents chain (catalog section 1). */
struct generated_field {
    struct generated_field far *next;     /* +0x00: pool-record chain */
    struct generated_field far *previous; /* +0x04 */
    int kind;                             /* +0x08: record kind */
    int handler;                          /* +0x0a: handler-table index */
    unsigned int flags;                   /* +0x0c: word the event pump dispatches on */
    int tag;                              /* +0x0e: second identifier */
    int strength;                         /* +0x10 */
    int magnitude;                        /* +0x12 */
    struct generated_field far *effects;  /* +0x14: the chain hanging beneath the record */
};

/* Effect record whose magnitude carries the field strength. */
struct field_source {
    struct field_source far *next;     /* +0x00: pool-record chain */
    struct field_source far *previous; /* +0x04 */
    int kind;                          /* +0x08: record kind */
    int handler;                       /* +0x0a: handler-table index */
    int flags;                         /* +0x0c: word the event pump dispatches on */
    int tag;                           /* +0x0e: second identifier */
    int strength;                      /* +0x10 */
    int amount;                        /* +0x12: magnitude - the field strength */
};

/* One 8-byte grid entry (catalog section 9). */
struct field_cell {
    unsigned int floor_index;      /* +0x00: slot in the owner/floor list table at 0x40aca */
    unsigned int creature_index;   /* +0x02: slot in the creature list table at 0x40ace */
    int record_index;              /* +0x04: slot in the record list table */
    int kind;                      /* +0x06: the position's kind word (2 = open floor) */
};

typedef struct field_cell field_row[50];

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct field_world_state {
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
    field_row far *cells;               /* +0x108: the 100x50 grid of 8-byte entries */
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
    void far *hero;                     /* +0x143: the hero (player) pointer */
};

/* Creature records are handled purely by address here. */
struct field_creature {
    char record_head;
};

#define field_world \
    (*(struct field_world_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
/* The owner/floor list table at 0x40aca and the creature list table at
   0x40ace (the anchor public sits at 0x40aca). */
#define field_floor_lists \
    (*(struct generated_field far * far * far *)&actor_detach_error)
#define field_creature_lists \
    (*(struct field_creature far * far * far *)(&actor_detach_error + 4U))
extern void far *find_record_by_key_8();
extern int random_below();
extern int detach_and_free_object_run();
extern int path_reaches_coordinate();
extern int write_message_line();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern struct generated_field far *allocate_generated_field(
    int kind, int strength, int magnitude, int tag, int handler);
extern void link_generated_fields(struct generated_field far *first,
                                  struct generated_field far *second);
#endif
extern void add_node_chain_to_cell();
extern void apply_escalating_wound();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char fire_extinguished_message[] = "the fire is extinguished";
#endif

/* On an open-floor square (kind 2): douse burning records already lying
   there (each record carrying a kind-0x8012 effect has strength*3 percent
   odds), then drop a new field chain onto the square - kind 0x429 with
   arrival tag 0x3f1, a kind-0x47 piece packing the square as row<<8 |
   column, and a kind-0x48 piece with magnitude 0xa7 on the guard tag
   0x413 - and wound any creature standing there. */
int create_map_field(struct field_source far *source,
                     register int row, register int column)
{
    struct generated_field far *first;
    struct generated_field far *second;
    struct generated_field far *third;
    struct field_creature far *creature;
    struct generated_field far *cursor;

    if (field_world.cells[row][column].kind == 2) {
        if ((cursor = field_floor_lists[
                 field_world.cells[row][column].floor_index]) != 0) {
            while (cursor != 0) {
                if ((first = find_record_by_key_8(
                         cursor->effects, 0x8012)) != 0 &&
                    random_below(100) < source->amount * 3) {
                    detach_and_free_object_run(cursor, first);
                    if (path_reaches_coordinate(
                            field_world.hero, row, column) != 0)
                        write_message_line(fire_extinguished_message);
                }
                cursor = cursor->next;
            }
        }

        first = allocate_generated_field(
            0x429, 0, source->amount, 0x3f1, 0x11);
        first->flags |= 1;
        second = allocate_generated_field(
            0x47, 0, (row << 8) | column, 0, 0);
        link_generated_fields(first, second);
        second->flags |= 1;
        third = allocate_generated_field(0x48, 0, 0xa7, 0x413, 0);
        link_generated_fields(second, third);
        add_node_chain_to_cell(row, column, first);

        if ((creature = field_creature_lists[
                 field_world.cells[row][column].creature_index]) != 0)
            apply_escalating_wound(creature, first);
    }
    return 0;
}
