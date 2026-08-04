#include "gstate.h"
/* Map entity-chain creation recovered from MAJIK.EXE. */

/* Eight-byte grid square (recomp/NAMING.md); only the creature-list
   slot at +0x02 is read here. */
struct map_cell {
    int floor_slot;                     /* +0x00: indexes the floor-list table (0x40ACA) */
    int creature_slot;                  /* +0x02: indexes the creature-list table (0x40ACE) */
    int record_slot;                    /* +0x04: indexes the record-list table (0x40AD2) */
    int terrain;                        /* +0x06: the square's kind word */
};

typedef struct map_cell map_row[50];

/* Partial creature-record view (recomp/NAMING.md). */
struct entity_node {
    struct entity_node far *next;       /* +0x00 */
    struct entity_node far *previous;   /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    void far *leader;                   /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit, seeded from the clock */
};

/* One slot of the creature-list table: the square's creature chain. */
struct object_slot {
    struct entity_node far *creature;
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.
 */
struct entity_state_record {
    unsigned char dgroup_prefix[10];    /* DGROUP starts ten bytes before its first C object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[10];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char undecoded_a[0x28];    /* +0x38: not yet decoded */
    unsigned char output_glyph;         /* +0x60: one-character string glyphs are drawn through */
    unsigned char undecoded_b[0x0b];    /* +0x61: not yet decoded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char undecoded_c[0x92];    /* +0x6e: message and glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    map_row far *grid;                  /* +0x108: the 100x50 grid of 8-byte squares */
    unsigned char undecoded_d[4];       /* +0x10c: not yet decoded */
    void far *wipe_image;               /* +0x110: saved square image */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    unsigned char undecoded_e[6];       /* +0x118: not yet decoded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    unsigned char undecoded_f[7];       /* +0x122: not yet decoded */
    int shown_top;                      /* +0x129: last-drawn corner */
    int shown_left;                     /* +0x12b */
    unsigned char undecoded_g[4];       /* +0x12d: not yet decoded */
    void far *holders;                  /* +0x131: event queue / holder list head */
    void far *acting_creature;          /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen;                   /* +0x13b: glyph+attribute cell grid */
    struct entity_node far *creatures_alive; /* +0x13f: head of the creature chain */
};

extern unsigned char actor_detach_error;
#define entity_state \
    (*(struct entity_state_record far *)QMAJIK_GAME_DATA_BASE)
/* The creature-list table at 0x40ACE (catalog section 9). */
#define middle_slots \
    (*(struct object_slot far * far *)(&actor_detach_error + 4U))
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern struct entity_node far *allocate_entity(int kind_index, int variant,
                                               int form, int level);
#endif
extern int select_record_mode();
extern int place_cell_payload();

/* If the square holds no creature, makes one of kind 0x16 (the umbrella
   unit binds allocate_entity to create_class_object), arms it with mode
   1, banks it until ten turns from now, and prepends its whole band to
   the creatures-alive chain before placing it on the square. */
int create_chained_cell_entity(int row, int column)
{
    struct entity_node far *entity;
    struct entity_node far *cursor;

    if (middle_slots[
            entity_state.grid[row][column].creature_slot].creature == 0) {
        entity = allocate_entity(0x16, -1, -1, -1);
        if (entity != 0) {
            select_record_mode(entity, 1);
            entity->stored_moves = entity_state.game_clock + 10;
            cursor = entity;
            while (cursor->next != 0)
                cursor = cursor->next;
            cursor->next = entity_state.creatures_alive;
            if (entity_state.creatures_alive != 0)
                cursor->next->previous = cursor;
            entity_state.creatures_alive = entity;
            place_cell_payload(row, column, entity);
        }
    }
    return 0;
}

/* Makes the kind-0 variant-0x11 creature (the one whose death clears
   the hero's mode-4 bit in actdeath.c) at level dungeon_level+10 capped
   at 30 (10 on the first level), banks it ten turns, places it on the
   square, and prepends it to the creatures-alive chain. */
int create_level_cell_entity(int row, int column)
{
    struct entity_node far *entity;
    register int limit;

    limit = 0;
    if (entity_state.dungeon_level > 1) {
        limit = entity_state.dungeon_level + 10;
        limit = limit > 30 ? 30 : limit;
    } else {
        limit = 10;
    }
    entity = allocate_entity(0, 0x11, 0, limit);
    if (entity != 0) {
        select_record_mode(entity, 1);
        entity->stored_moves = entity_state.game_clock + 10;
        place_cell_payload(row, column, entity);
        entity->next = entity_state.creatures_alive;
        if (entity_state.creatures_alive != 0)
            entity->next->previous = entity;
        entity_state.creatures_alive = entity;
    }
    return 0;
}
