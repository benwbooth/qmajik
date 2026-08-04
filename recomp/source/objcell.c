#include "gstate.h"
/* Topmost lying-object glyph selection and redraw recovered from MAJIK.EXE. */

/*
 * Partial item-family view of a record lying on the square: flags word at
 * +0x10, kind/class bytes at +0x12/+0x13, effect chain at +0x14.
 */
struct object_cell_record {
    struct object_cell_record far *next; /* +0x00: rest of the square's chain */
    struct object_cell_record far *previous; /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10: 0x10 = in a pile; bit 1 steers the pile walk */
    unsigned char kind;                 /* +0x12: kind within the class table */
    unsigned char item_class;           /* +0x13: which class table */
    void far *records;                  /* +0x14: the record's effect chain */
};

/* One 11-byte kind-glyph entry; only the glyph byte is read here. */
struct object_cell_definition {
    unsigned char glyph;
    unsigned char rest[10];             /* rest of the eleven-byte entry, not read here */
};

/* One 8-byte grid entry (recomp/NAMING-catalog.md section 9). */
struct object_map_cell {
    int floor_list;                     /* +0x00: slot in the floor-list table (0x40ACA) */
    unsigned int creature_slot;         /* +0x02: slot in the creature-list table (0x40ACE) */
    unsigned int record_list;           /* +0x04: slot in the record-list table (0x40AD2) */
    unsigned int terrain;               /* +0x06: the square's kind word */
};

struct object_map_row {
    struct object_map_cell cells[50];
};

/* One screen cell: glyph plus change/seen flag bits. */
struct object_display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1: changed, redraw pass picks it up */
};

struct object_display_row {
    struct object_display_cell cells[50];
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The draw-through glyph word, the
 * grid, the view corner and the screen grid are read here.
 */
struct object_cell_shared_state {
    unsigned char dgroup_prefix[10];    /* DGROUP starts ten bytes before its first C object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[10];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char undecoded_a[0x28];    /* +0x38: not yet decoded */
    union {
        unsigned int word;              /* +0x60: glyph and the byte after it */
        unsigned char byte;             /* +0x60: one-character string glyphs are drawn through */
    } output_glyph;
    unsigned char undecoded_b[0x0a];    /* +0x62: not yet decoded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char undecoded_c[0x92];    /* +0x6e: message and glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    struct object_map_row far *grid;    /* +0x108: the 100x50 grid of 8-byte squares */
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
    struct object_display_row far *display; /* +0x13b: the screen cell grid */
};

/*
 * Partial pool-record view of the perceiving actor: the magnitude word at
 * +0x12 is read as its level for the reveal roll.
 */
struct object_cell_actor {
    struct object_cell_actor far *next; /* +0x00 */
    struct object_cell_actor far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int level;                          /* +0x12: magnitude word, read as the perceiver's level */
};

#define object_cell_shared \
    (*(struct object_cell_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
/* &actor_detach_error anchors the list-table region: +0 is the pointer to
   the floor-list table (0x40ACA), whose slots head each square's chain of
   lying records. */
#define object_cell_heads \
    (*(struct object_cell_record far * far * far *)&actor_detach_error)
extern unsigned char nd003a;
/* Per-class tables of 11-byte kind-glyph entries (pointer table at
   nd003a+16765, just past the terrain glyph entries at nd003a+16578). */
#define object_cell_definitions \
    ((struct object_cell_definition far * far *)(&nd003a + 16765U))
/* Entries 4, 5, 9 and 6 of the glyph-entry table at nd003a+16578: things
   whose glyph entry is one of these are never drawn by this pass. */
#define undrawn_cell_entry_four \
    (*(struct object_cell_definition far *)(&nd003a + 16622U))
#define undrawn_cell_entry_five \
    (*(struct object_cell_definition far *)(&nd003a + 16633U))
#define undrawn_cell_entry_nine \
    (*(struct object_cell_definition far *)(&nd003a + 16677U))
#define undrawn_cell_entry_six \
    (*(struct object_cell_definition far *)(&nd003a + 16644U))
extern void far * find_record_by_key_8();
extern int random_below();
extern int detach_and_free_object_run();
extern int position_is_in_view();
extern int blink_map_position();
extern int draw_game_text_at();
extern unsigned char display_mode;
/* The square's pixel steps across (0x522CB) and down (0x522E3). */
#define object_cell_step_across \
    (*(unsigned int far *)(&display_mode + 26U))
#define object_cell_step_down \
    (*(unsigned int far *)(&display_mode + 50U))

/* Pick the square's topmost drawable lying record and draw its glyph.
   Skipped: records in a pile (flags & 0x10), records carrying a kind-0x56
   child, and the four undrawn glyph entries.  A record concealed by a
   kind-0x55 child (catalog: the concealment kind) needs a reveal roll
   against five times the perceiver's level; revealed, the concealment is
   detached and freed.  The chosen glyph lands in the screen cell, blinks
   in place when on view, and the cell is marked changed. */
int refresh_object_cell(struct object_cell_actor far *actor,
                        register int row, register int column)
{
    struct object_cell_record far *object;
    void far *record;
    int actor_level;

    actor_level = actor->level;
    object = object_cell_heads[
        object_cell_shared.grid[row].cells[column].floor_list];
    while (object != 0) {
        if ((object->flags & 0x10) == 0 &&
            find_record_by_key_8(object->records, 0x56) == 0) {
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_four)
                return 0;
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_five)
                return 0;
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_nine)
                return 0;
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_six)
                return 0;

            /* kind 0x55: concealment; a level roll may strip it */
            if ((record = find_record_by_key_8(object->records, 0x55)) !=
                0) {
                if (random_below(100) >= actor_level * 5)
                    return 0;
                detach_and_free_object_run(object, record);
            }

            object_cell_shared.display[row].cells[column].glyph =
                object_cell_definitions[object->item_class][object->kind].glyph;
            object_cell_shared.display[row].cells[column].flags |= 1;
            if (position_is_in_view(row, column) != 0) {
                object_cell_shared.output_glyph.byte =
                    object_cell_shared.display[row].cells[column].glyph;
                blink_map_position(object_cell_shared.output_glyph.word,
                                         row, column);
                draw_game_text_at(
                    0,
                    (row - object_cell_shared.view_top + 1) *
                        object_cell_step_across,
                    (column - object_cell_shared.view_left + 1) *
                        object_cell_step_down,
                    &object_cell_shared.output_glyph.byte);
            } else {
                object_cell_shared.display[row].cells[column].flags |= 1;
            }
            return 0;
        }

        /* the pile walk as recovered: skip a run of bit-1 records, then one more */
        while ((object->flags & 1) != 0) {
            object = object->next;
        }
        if (object != 0)
            object = object->next;
    }
    return 0;
}
