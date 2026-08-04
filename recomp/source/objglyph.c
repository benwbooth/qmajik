#include "gstate.h"
/* Master-variant-marked object glyph refresh recovered from MAJIK.EXE. */

/* Partial pool-record view of one effect; +0x08 is the kind word. */
struct glyph_record {
    struct glyph_record far *next;      /* +0x00 */
    struct glyph_record far *previous;  /* +0x04 */
    unsigned int kind;                  /* +0x08: top bit = master-variant index */
};

/*
 * Partial item-family view of a record lying on the square: kind/class
 * bytes at +0x12/+0x13, effect chain at +0x14.
 */
struct glyph_object {
    struct glyph_object far *next;      /* +0x00: rest of the square's chain */
    struct glyph_object far *previous;  /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10 */
    unsigned char kind;                 /* +0x12: kind within the class table */
    unsigned char item_class;           /* +0x13: which class table */
    struct glyph_record far *records;   /* +0x14: the record's effect chain */
};

/* One 11-byte kind-glyph entry; only the glyph byte is read here. */
struct glyph_variant {
    unsigned char glyph;
    unsigned char rest[10];             /* rest of the eleven-byte entry, not read here */
};

/* One 8-byte grid entry (recomp/NAMING-catalog.md section 9). */
struct glyph_cell {
    unsigned int floor_list;            /* +0x00: slot in the floor-list table (0x40ACA) */
    unsigned int creature_slot;         /* +0x02: slot in the creature-list table (0x40ACE) */
    unsigned int record_list;           /* +0x04: slot in the record-list table (0x40AD2) */
    unsigned int terrain;               /* +0x06: the square's kind word */
};

typedef struct glyph_cell glyph_row[50];

/* One screen cell: glyph plus change/seen flag bits. */
struct glyph_display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1: changed, redraw pass picks it up */
};

typedef struct glyph_display_cell glyph_display_row[50];

union glyph_output {
    unsigned int word;
    struct {
        unsigned char low;              /* the one-character draw-through string */
        unsigned char high;
    } bytes;
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The draw-through glyph word, the
 * grid, the view corner and the screen grid are read here.
 */
struct glyph_shared_state {
    unsigned char dgroup_prefix[10];    /* DGROUP starts ten bytes before its first C object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[10];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char undecoded_a[0x28];    /* +0x38: not yet decoded */
    union glyph_output output;          /* +0x60: the glyph drawn below */
    unsigned char undecoded_b[0x0a];    /* +0x62: not yet decoded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char undecoded_c[0x92];    /* +0x6e: message and glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    glyph_row far *grid;                /* +0x108: the 100x50 grid of 8-byte squares */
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
    glyph_display_row far *display;     /* +0x13b: the screen cell grid */
};

/*
 * View of the display setup block (flat 0x51940) and the presentation
 * context inside it; offsets follow recomp/NAMING-catalog.md section 12.
 */
struct glyph_screen_state {
    unsigned char setup_block[0x971];   /* 0x51940: line limits, glyph remap (0x51964), layer table */
    unsigned char video_class;          /* +0x971 = 0x522B1: 0 CGA mono, 1 EGA/VGA, 2 CGA colour */
    unsigned char undecoded_a;          /* +0x972: not yet decoded */
    void far *tile_images[5];           /* +0x973 = 0x522B3: tile images from the tile file */
    void far *box_image;                /* +0x987 = 0x522C7 */
    unsigned int step_across;           /* +0x98b = 0x522CB: square's pixel step across */
    int region_squares;                 /* +0x98d = 0x522CD */
    unsigned char undecoded_b[4];       /* +0x98f: not yet decoded */
    int message_x;                      /* +0x993 = 0x522D3 */
    int char_width;                     /* +0x995 = 0x522D5 */
    unsigned char undecoded_c[2];       /* +0x997: not yet decoded */
    int ring_colour;                    /* +0x999 = 0x522D9: the colour handed to the draw call */
    int inner_colour;                   /* +0x99b = 0x522DB */
    int text_colour;                    /* +0x99d = 0x522DD */
    unsigned char undecoded_d[2];       /* +0x99f: not yet decoded */
    int second_colour;                  /* +0x9a1 = 0x522E1 */
    unsigned int step_down;             /* +0x9a3 = 0x522E3: square's pixel step down */
};

#define glyph_shared \
    (*(struct glyph_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char display_mode;
/* display_mode is the video-class byte at flat 0x522B1; the setup block
   starts 2417 bytes before it (0x51940). */
#define glyph_screen \
    (*(struct glyph_screen_state far *) \
      ((unsigned char far *)&display_mode - 2417U))
extern unsigned char actor_detach_error;
/* &actor_detach_error anchors the list-table region: +0 is the pointer to
   the floor-list table (0x40ACA), whose slots head each square's chain of
   lying records. */
#define glyph_object_groups \
    (*(struct glyph_object far * far * far *)&actor_detach_error)
extern unsigned char nd003a;
/* Per-class tables of 11-byte kind-glyph entries (pointer table at
   nd003a+16765, just past the terrain glyph entries at nd003a+16578). */
#define glyph_variant_groups \
    ((struct glyph_variant far * far *)(&nd003a + 16765U))
/* Entries 4, 5, 6 and 15 of the glyph-entry table at nd003a+16578: things
   whose glyph entry is one of these are never drawn by this pass. */
#define undrawn_glyph_entry_four \
    (*(struct glyph_variant far *)(&nd003a + 16622U))
#define undrawn_glyph_entry_five \
    (*(struct glyph_variant far *)(&nd003a + 16633U))
#define undrawn_glyph_entry_six \
    (*(struct glyph_variant far *)(&nd003a + 16644U))
#define undrawn_glyph_entry_fifteen \
    (*(struct glyph_variant far *)(&nd003a + 16743U))
extern int position_is_in_view();
extern int blink_map_position();
extern int draw_game_text_at();

/* Draw the first lying record on the square that carries an effect whose
   kind word has the top bit set (a master-variant effect), skipping the
   four undrawn glyph entries.  Its kind glyph lands in the screen cell,
   blinks in place when on view (drawn in the ring colour), and the cell
   is marked changed. */
int refresh_object_glyph(int unused_actor, int unused_record,
                         int row_argument, int column_argument)
{
    struct glyph_object far *object;
    struct glyph_record far *record;
    register int row;
    register int column;

    (void)unused_actor;
    (void)unused_record;
    column = column_argument;
    row = row_argument;
    object = glyph_object_groups[
        glyph_shared.grid[row][column].floor_list];
    while (object != 0) {
        if (glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_four &&
            glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_five &&
            glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_six &&
            glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_fifteen) {
            record = object->records;
            while (record != 0) {
                if ((record->kind & 0x8000) != 0) {
                    glyph_shared.display[row][column].glyph =
                        glyph_variant_groups[object->item_class]
                            [object->kind].glyph;
                    glyph_shared.display[row][column].flags |= 1;
                    if (position_is_in_view(row, column) != 0) {
                        glyph_shared.output.bytes.low =
                            glyph_shared.display[row][column].glyph;
                        blink_map_position(glyph_shared.output.word,
                                             row, column);
                        draw_game_text_at(
                            glyph_screen.ring_colour,
                            (row - glyph_shared.view_top + 1) *
                                glyph_screen.step_across,
                            (column - glyph_shared.view_left + 1) *
                                glyph_screen.step_down,
                            &glyph_shared.output.bytes.low);
                    }
                    else
                        glyph_shared.display[row][column].flags |= 1;
                    return 0;
                }
                record = record->next;
            }
        }
        object = object->next;
    }
    return 0;
}
