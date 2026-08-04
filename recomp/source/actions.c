#include "gstate.h"
/* S search-for-hidden-objects keyboard action recovered from MAJIK.EXE. */

/* Stats block at creature+0x14 (catalog 4); the base-stat order is
   fixed by the status panel (status.c). */
struct search_stats {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char strength;             /* +0x06 */
    unsigned char dexterity;            /* +0x07: rolled with tag 0x41e */
    unsigned char constitution;         /* +0x08 */
    unsigned char intelligence;         /* +0x09: rolled with tag 0x41b */
};

/* Partial creature record (catalog 3). */
struct search_actor {
    struct search_actor far *next;      /* +0x00 */
    struct search_actor far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    struct search_stats far *stats;     /* +0x14 */
    void far *pack;                     /* +0x18: pack chain */
    void far *hands;                    /* +0x1c: equipment-slot pointers */
    void far *pending_cast;             /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
};

/* Record header view of the hidden marker (kind 0x55): revealing wipes
   both of its identifier words. */
struct search_effect {
    struct search_effect far *next;     /* +0x00 */
    struct search_effect far *previous; /* +0x04 */
    int kind;                           /* +0x08: 0x55 while hidden; cleared to reveal */
    int handler;                        /* +0x0a */
    int flags;                          /* +0x0c */
    int tag;                            /* +0x0e: cleared with the kind */
};

/* Item record: only the chain link and effect chain matter here. */
struct search_object {
    struct search_object far *next;     /* +0x00 */
    struct search_object far *previous; /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10 */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
    struct search_effect far *effects;  /* +0x14: the item's effect chain */
};

/* One 8-byte grid entry (catalog 9). */
struct search_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct search_cell search_map_row[50];

/* One screen cell: glyph plus change/seen flag bits. */
struct search_visibility_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1: changed, redraw picks it up */
};

typedef struct search_visibility_cell search_visibility_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct search_shared_state {
    char glyph_and_view_size[0x10];     /* DGROUP prefix, chosen glyph, view size */
    int column_delta[10];
    int row_delta[10];
    char glyph_and_image_state[0xd0];   /* +0x38 output glyph, map flag, images */
    search_map_row far *map;            /* +0x108: the 100x50 grid */
    char view_and_event_state[0x2f];    /* +0x10c view corner, clock, events */
    search_visibility_row far *visibility; /* +0x13b: the screen cell grid */
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
#define search_column_delta ((int far *)(&nd000a - 20))
#define search_row_delta ((int far *)(&nd000a))
#define search_map \
    (*(search_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define search_visibility \
    (*(search_visibility_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 315U))
#define glyph_object_lists \
    (*(struct search_object far * far * far *)&actor_detach_error)

extern int position_in_bounds(int row, int column);
extern int total_actor_effect(void far *actor, int kind, int value);
extern int random_below(int upper);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
#endif
extern int write_message_line(char far *message);
extern int update_actor_rest(struct search_actor far *actor);

#ifdef QMAJIK_NATIVE_DATA_C172
#define search_found_message ((char near *)&nd006 + 669)
#else
static char search_found_message[] = "you discover something hidden";
#endif

/* The 's' command: roll dexterity plus intelligence (with their 0x41e
   and 0x41b effect totals) against d100 for each of the eight adjacent
   squares; success strips the hidden marker (kind 0x55) from every
   object there and flags the square for redraw. Always costs a turn. */
int action_s(struct search_actor far *actor)
{
    struct search_object far *object;
    struct search_effect far *effect;
    int column;
    register int direction;
    register int row;

    for (direction = 1; direction < 10; ++direction) {
        if (direction == 5)
            continue;
        row = actor->row + search_row_delta[direction];
        column = actor->column + search_column_delta[direction];
        if (position_in_bounds(row, column) != 0 &&
            (object = glyph_object_lists[
                search_map[row][column].objects]) != 0) {
            if (random_below(100) <
                total_actor_effect(actor, 0x41e,
                                   actor->stats->dexterity) +
                total_actor_effect(actor, 0x41b, actor->stats->intelligence)) {
                while (object != 0) {
                    effect = find_record_by_key_8(object->effects, 0x55);
                    if (effect != 0) {
                        effect->kind = 0;
                        effect->tag = 0;
                        write_message_line(search_found_message);
                        search_visibility[row][column].flags |= 1;
                    }
                    object = object->next;
                }
            }
        }
    }
    update_actor_rest(actor);
    return 1;
}

#undef glyph_object_lists
#undef search_visibility
#undef search_map
#undef search_row_delta
#undef search_column_delta
