#include "gstate.h"
/* Actor relocation and display repair recovered from MAJIK.EXE. */

#ifndef QMAJIK_RELOCATE_DECLARATIONS
#define QMAJIK_RELOCATE_DECLARATIONS

/* Opaque view of the 28-byte stats block at creature+0x14 (catalog
   section 4); nothing in it is read here. */
struct relocate_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];        /* +0x00: working copies of the six base stats */
    unsigned char stats_base[QMAJIK_BASE_STAT_COUNT];       /* +0x06: the six base stats */
    unsigned char to_hit;              /* +0x0c: seventh stat (to-hit in combat) */
    unsigned char damage;              /* +0x0d: eighth stat (damage in combat) */
    int maximum_hit_points;            /* +0x0e */
    int hit_points;                    /* +0x10: current hit points */
    unsigned char morale;              /* +0x12 */
    unsigned char mana;                /* +0x13 */
};

/* Partial view of a creature record (catalog section 3). */
struct relocate_actor {
    struct relocate_actor far *next;     /* +0x00: pool-record chain */
    struct relocate_actor far *previous; /* +0x04 */
    void far *effects;                   /* +0x08: the creature's effect chain */
    void far *target;                    /* +0x0c: actor link (chase target) */
    void far *quarry;                    /* +0x10: what it has fixed on */
    struct relocate_stats far *stats;    /* +0x14: 28-byte stats/kind block */
    void far *inventory;               /* +0x18 carried-item chain */
    void far *slots;                     /* +0x1c: sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];               /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                    /* +0x24: banked turn credit */
    unsigned char variant;               /* +0x26: variant template index */
    unsigned char kind_index;            /* +0x27: creature-kind index */
    unsigned char level;                 /* +0x28 */
    unsigned char armour;                /* +0x29 */
    unsigned char shield;                /* +0x2a */
    unsigned char row;                   /* +0x2b: the square it stands on */
    unsigned char column;                /* +0x2c */
    unsigned char state_flags;           /* +0x2d: hunting/asleep/confused/... bits */
    unsigned char glyph;                 /* +0x2e: display code */
    unsigned char temperament;           /* +0x2f: chase-ladder rank */
    unsigned char modes;                 /* +0x30: second flags byte; bit 4 cleared on arrival */
};

/* One drawn character cell: glyph plus its seen/changed flag byte. */
typedef struct qmajik_display_cell relocate_row[QMAJIK_MAP_COLUMNS];

/* Game-state block fields (catalog section 11), taken as macros because
   the two halves of this file want different record types over the same
   words: +0x135 the focus actor, +0x143 the hero, +0x13b the drawn
   character grid, +0x60 the one-character glyph string, +0x114/+0x116
   the view corner, +0x110 the saved square image. */
#define relocate_focus \
    (*(struct relocate_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
#define relocate_hero \
    (*(struct relocate_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define relocate_screen \
    (*(relocate_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define relocate_glyph_echo \
    (*(unsigned char far *)(QMAJIK_GAME_DATA_BASE + 96U))
#define relocate_view_top (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define relocate_view_left (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
#define relocate_wipe_image (*(long far *)(QMAJIK_GAME_DATA_BASE + 272U))
/* Display-constants words around the public video_class: square pixel
   width at +26 and height at +50. */
#define relocate_cell_width \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define relocate_cell_height \
    (*(int far *)((unsigned char far *)&video_class + 50U))

/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;
extern void far *find_record_by_kind(void far *records, int kind);
extern int read_key_code(void);
extern void pick_map_target(struct relocate_actor far *actor,
                            int far *row, int far *column);
extern int random_below(int upper);

/* Partial view of the relocated feature record (item family); only the
   square it lies on is read. */
struct relocated_feature {
    struct relocated_feature far *next;     /* +0x00: pool-record chain */
    struct relocated_feature far *previous; /* +0x04 */
    int level;                              /* +0x08: the clamped level the factory fills */
    unsigned char quality;                  /* +0x0a */
    unsigned char appearance;               /* +0x0b: copied from the descriptor */
    unsigned char grade;                    /* +0x0c: copied from the descriptor */
    unsigned char row;                      /* +0x0d: the square it lies on */
    unsigned char column;                   /* +0x0e */
};

/* Second view of the drawn character grid, kept separate because the
   original translation unit declared it twice. */
typedef struct qmajik_display_cell relocate_dirty_row[QMAJIK_MAP_COLUMNS];

#define relocate_feature_screen \
    (*(relocate_dirty_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
extern void detach_object_chain(struct relocated_feature far *feature);
extern int place_on_map();

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Teleport a map feature to a random accepting square at least ten rows
   and columns away, marking its old square for redraw. */
int relocate_feature_distant(struct relocated_feature far *feature)
{
    int old_row;
    int old_column;
    register int row;
    register int column;

    old_row = feature->row;
    old_column = feature->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_object_chain(feature);
    relocate_feature_screen[old_row][old_column].flags |= 1;

    row = column = -1;
    while (abs(row - old_row) < 10 ||
           abs(column - old_column) < 10 ||
           position_in_bounds(row, column) == 0 ||
           cell_accepts_object(row, column) == 0) {
        row = random_below(0x62) + 1;
        column = random_below(0x30) + 1;
    }
    place_on_map(row, column, feature);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
static char relocate_target_prompt[] = "teleport to where? (hit any key)";
char relocate_missing_text[] = "sorry...";
char relocate_depart_text[] = "you teleport away";

/* Teleport the actor.  A hero who both acts and carries a kind-0x8a
   effect (controlled teleport) may pick the square; otherwise - or when
   the pick is refused with "sorry..." - a random accepting square at
   least ten rows and columns away is used.  A teleporting hero's old
   square is repainted from the saved image and the view re-centered. */
int relocate_actor(struct relocate_actor far *actor)
{
    int new_row;
    int new_column;
    int old_glyph;
    int far *row_pointer;
    int far *column_pointer;
    register int old_row;
    register int old_column;

    if (relocate_focus == actor && relocate_hero == actor &&
        find_record_by_kind(actor->effects, 0x8a) != 0) {
        write_message_line(relocate_target_prompt);
        read_key_code();
        row_pointer = &new_row;
        column_pointer = &new_column;
        *row_pointer = actor->row;
        *column_pointer = actor->column;
        pick_map_target(actor, row_pointer, column_pointer);
        new_row = *row_pointer;
        new_column = *column_pointer;
        if (cell_accepts_object(new_row, new_column) == 0) {
            new_row = 0;
            new_column = 0;
            write_message_line(relocate_missing_text);
            goto choose_random_position;
        } else {
            play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
            detach_actor_from_cell(actor);
            goto place_actor;
        }
    }

choose_random_position:
    old_row = actor->row;
    old_column = actor->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_actor_from_cell(actor);

    if (relocate_hero == actor) {
        moveto((old_row - relocate_view_top + 1) * relocate_cell_width,
                             (old_column - relocate_view_left + 1) *
                                 relocate_cell_height);
        old_glyph = map_cell_glyph(old_row, old_column);
        if (position_is_in_view(old_row, old_column) != 0) {
            putimage(
                (old_row - relocate_view_top + 1) * relocate_cell_width,
                (old_column - relocate_view_left + 1) * relocate_cell_height,
                relocate_wipe_image, 0);
            relocate_glyph_echo = old_glyph;
            draw_game_text(0, (char far *)&relocate_glyph_echo);
        }
        write_message_line(relocate_depart_text);
        relocate_screen[old_row][old_column].glyph = old_glyph;
    }
    relocate_screen[old_row][old_column].flags |= 1;

    do {
        new_row = random_below(0x61) + 1;
        new_column = random_below(0x2f) + 1;
    } while (abs(new_row - old_row) < 10 ||
             abs(new_column - old_column) < 10 ||
             position_in_bounds(new_row, new_column) == 0 ||
             cell_accepts_object(new_row, new_column) == 0);

place_actor:
    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
    place_cell_payload(new_row, new_column, actor);

    if (relocate_hero == actor) {
        if (record_is_in_view(relocate_hero) == 0)
            adjust_scrolling_view(relocate_hero->row, relocate_hero->column,
                                 0, 4, relocate_hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
#endif
