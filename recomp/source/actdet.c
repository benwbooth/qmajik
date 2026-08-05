#include "gstate.h"
/* Square creature detachment and redraw recovered from MAJIK.EXE. */

/*
 * Overlay of the equipment block and of a wielded item: pointed at a
 * creature's slot block, next/previous are the main- and off-hand
 * items; pointed at an item record, row/column are the square it is
 * carried over.
 */
struct actor_node {
    struct actor_node far *next;        /* +0x00 chain link / main-hand slot */
    struct actor_node far *previous;    /* +0x04 backward link / off-hand slot */
    char before_row[5];                 /* +0x08 level, quality, appearance, grade */
    unsigned char row;                  /* +0x0d the square it lies on */
    unsigned char column;               /* +0x0e */
};

/* Creature-record view of the departing creature (recomp/NAMING.md). */
struct map_actor {
    struct map_actor far *next;         /* +0x00 chain link */
    struct map_actor far *previous;     /* +0x04 backward link */
    void far *effects;                  /* +0x08 the creature's effect chain */
    void far *owner;                    /* +0x0c the creature it serves */
    void far *quarry;                   /* +0x10 what it has fixed on */
    void far *stats;                    /* +0x14 the 28-byte stats block */
    void far *inventory;                /* +0x18 carried-item chain */
    struct actor_node far *slots;       /* +0x1c equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];            /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                   /* +0x24 banked turn credit */
    unsigned char variant;              /* +0x26 variant template index */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
};

/* Grid entry; only the creature-slot index is used. */
struct actor_cell {
    int floor_list;                     /* +0x00 floor-list table index */
    int creature;                       /* +0x02 creature-list table index */
    char rest_of_entry[4];              /* +0x04 record list and terrain */
};

struct actor_row {
    struct actor_cell cells[QMAJIK_MAP_COLUMNS];
};

/* Screen/terrain grid cell: glyph plus change/seen bits. */
extern int far video_class;
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define actor_display \
    (*(qmajik_display_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define actor_grid \
    (*(struct actor_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#ifdef QMAJIK_NATIVE_DATA_CELL
/* The creature-list table at 0x4_0ACE (catalog 9). */
#define actor_groups (*(struct map_actor far * far * near *)((unsigned char near *)&cell_list_data_base + 14))
#else
struct map_actor far * far *actor_groups;
#endif

/* Zero until the dungeon view is on screen (DGROUP+0x6c). */
#define map_showing \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + 108U))
/* The hero pointer at DGROUP+0x143 (flat 0x4_06B3). */
#define hero \
    (*(struct map_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The map corner the view shows (DGROUP+0x114/+0x116). */
#define view_top (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_left (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
/* The saved square image handed to putimage (DGROUP+0x110). */
#define wipe_image \
    (*(long far *)(QMAJIK_GAME_DATA_BASE + 272U))
/* A square's pixel steps across/down (0x5_22CB / 0x5_22E3). */
#define step_across \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define step_down \
    (*(int far *)((unsigned char far *)&video_class + 50U))
/* The one-character string glyphs are drawn through (DGROUP+0x60). */
#define glyph_text (*(char far *)(QMAJIK_GAME_DATA_BASE + 96U))

extern int run_tag_holder(void far *actor, int flags);
extern int run_tag_items(void far *node, int flags);
extern int can_see_coordinate(struct map_actor far *actor,
                                   int row, int column);
extern int position_is_in_view(int row, int column);
extern int map_cell_glyph(int row, int column);
extern void putimage();
extern void moveto();
extern void draw_game_text();
extern int report_cell_group_failure(char far *message);

/* "lmmx": the square's creature slot does not hold this creature. */
static char actor_detach_error_text[] = "lmmx";

/* Take a creature down from its square: mark the screen cell changed,
   run the leaving actions (tag 0x3ee) for it and its wielded items,
   free the square's creature-table slot ("lmmx" when the slot does
   not hold it) and zero the creature's square.  With the map up, a
   seen in-view square is redrawn with what lies beneath — the hero's
   own coordinates are put back for the path test, then cleared
   again. */
int detach_actor_from_cell(struct map_actor far *actor)
{
    struct map_actor far *head;
    unsigned int row;
    unsigned int column;
    register int glyph;

    row = actor->row;
    column = actor->column;
    actor_display[actor->row].cells[actor->column].flags |= 1;
    run_tag_holder(actor, QMAJIK_TAG_DEPARTURE);

    if (actor->slots != 0) {
        if (actor->slots->next != 0) {
            actor->slots->next->row = (unsigned char)row;
            actor->slots->next->column = (unsigned char)column;
            run_tag_items(actor->slots->next, QMAJIK_TAG_DEPARTURE);
        }
        if (actor->slots->previous != 0) {
            if (actor->slots->next != actor->slots->previous) {
                actor->slots->previous->row = (unsigned char)row;
                actor->slots->previous->column = (unsigned char)column;
                run_tag_items(actor->slots->previous,
                                            QMAJIK_TAG_DEPARTURE);
            }
        }
    }

    head = actor_groups[
        actor_grid[actor->row].cells[actor->column].creature];
    if (head == actor) {
        actor_groups[
            actor_grid[actor->row].cells[actor->column].creature] = 0;
        actor_grid[actor->row].cells[actor->column].creature = 0;
        actor->row = 0;
        actor->column = 0;

        if (map_showing != 0) {
            if (hero == actor) {
                actor->row = (unsigned char)row;
                actor->column = (unsigned char)column;
            }

            if (can_see_coordinate(hero, row, column) != 0 &&
                position_is_in_view(row, column) != 0) {
                glyph = map_cell_glyph(row, column);
                actor_display[row].cells[column].glyph = glyph & QMAJIK_LOW_BYTE_MASK;
                putimage(
                    (row - view_top + 1) * step_across,
                    (column - view_left + 1) * step_down,
                    wipe_image, 0);
                moveto(
                    (row - view_top + 1) * step_across,
                    (column - view_left + 1) * step_down);
                glyph_text = glyph & QMAJIK_LOW_BYTE_MASK;
                draw_game_text(glyph >> 8, &glyph_text);
                actor_display[row].cells[column].flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
            }

            if (hero == actor) {
                actor->row = 0;
                actor->column = 0;
            }
        }
    } else {
        report_cell_group_failure(actor_detach_error_text);
    }
    return 0;
}
