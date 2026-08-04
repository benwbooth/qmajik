#include "gstate.h"
/* Definition-linked kind-0x429 map field recovered from MAJIK.EXE. */

/*
 * Partial pool-record view of the trigger: its kind word selects the
 * master-variant definition (top bit set, low fifteen bits the index),
 * its magnitude the new field's strength.
 */
struct field429_source {
    struct field429_source far *next;   /* +0x00 */
    struct field429_source far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08: 0x8000 | definition index */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: the field's strength */
};

/* Partial pool-record view of the records raised below. */
struct field429_record {
    struct field429_record far *next;   /* +0x00 */
    struct field429_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c: bit 1 / bit 2 set as attached */
};

/*
 * One 33-byte master variant-table entry (master_variant_table in typedata.c, flat
 * 0x4CA50, stride 33); field names follow recomp/NAMING-catalog.md
 * section 7 where the catalog names them.
 */
struct field429_definition {
    unsigned char prefix[5];            /* +0x00 */
    char far *name;                     /* +0x05: the variant's name text */
    int expiry_flags;                   /* +0x09 */
    int strength;                       /* +0x0b: master strength word */
    int variant_handler;                /* +0x0d */
    int on_lying_handler;               /* +0x0f: handler run against lying things */
    int on_creature_handler;            /* +0x11: handler run against creatures */
    int always_handler;                 /* +0x13 */
    int field_kind;                     /* +0x15: kind word for the extra record raised here */
    long expiry_clear_mask;             /* +0x17 */
    char far *gone_text;                /* +0x1b: text shown when it expires */
    unsigned char suffix[2];            /* +0x1f */
};

/* One 8-byte grid entry (recomp/NAMING-catalog.md section 9). */
struct field429_cell {
    unsigned int floor_list;            /* +0x00: slot in the floor-list table (0x40ACA) */
    unsigned int creature_slot;         /* +0x02: slot in the creature-list table (0x40ACE) */
    unsigned int record_list;           /* +0x04: slot in the record-list table (0x40AD2) */
    int terrain;                        /* +0x06: 2 solid, 3 doorway/uncarved, 6 plain, 8 wall/carved */
};

struct field429_row {
    struct field429_cell cells[50];
};

/* One screen cell: glyph plus change/seen flag bits. */
struct field429_display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1: changed, redraw pass picks it up */
};

struct field429_display_row {
    struct field429_display_cell cells[50];
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The grid pointer at +0x108 and the
 * screen grid pointer at +0x13b are read here.
 */
struct field429_shared_state {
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
    struct field429_row far *grid;      /* +0x108: the 100x50 grid of 8-byte squares */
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
    struct field429_display_row far *display; /* +0x13b: the screen cell grid */
};

#define shared_field429_state \
    (*(struct field429_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table_end;
/* The master variant table (master_variant_table, flat 0x4CA50): master_variant_table_end sits
   right past its 129 33-byte entries, 4257 bytes in. */
#define field429_definitions \
    ((struct field429_definition far *)(&master_variant_table_end - 4257U))
/* A DGROUP word at master_variant_table_end+30899 (flat 0x553A4): the strength the
   caller parks there for the field record; no writer in this unit. */
#define field429_strength \
    (*(int far *)(&master_variant_table_end + 30899U))
extern int position_in_bounds();
extern void far * make_record();
extern int insert_node_after();
extern int add_node_chain_to_cell();
extern int create_event_record();

/* Raise a kind-0x429 field (tag 0x45e, handler 0x11) on an in-bounds
   square whose terrain is not kind 3 or 8, with a kind-0x47 position
   child (row<<8|column packed) and a kind-0x48 child tagged 0x413.  When
   the master-variant entry names a field kind, an extra record of that
   kind (tag 0x3f1 to its on-creature handler) hangs off the field and
   the field's flags gain bit 2.  The square's record chain takes the
   lot, the screen cell is marked changed, and an upkeep event is queued. */
int generate_field429(struct field429_source far *source,
                      register int row, int column)
{
    struct field429_record far *field;
    struct field429_record far *position;
    struct field429_record far *event;
    int cell_type;
    register int definition;

    if (position_in_bounds(row, column) != 0) {
        definition = source->kind & 0x7fff;
        cell_type = shared_field429_state.grid[row].cells[column].terrain;
        if (cell_type != 3 && cell_type != 8) {
            /* make_record(kind, strength, magnitude, tag, handler) */
            field = make_record(0x429, field429_strength,
                                           source->magnitude, 0x45e, 0x11);
            field->flags |= 1;

            position = make_record(0x47, 0,
                                              row << 8 | column, 0, 0);
            insert_node_after(field, position);
            position->flags |= 1;

            event = make_record(0x48, 0, 0xa7, 0x413, 0);
            insert_node_after(position, event);

            if (field429_definitions[definition].field_kind != 0) {
                event = make_record(
                    field429_definitions[definition].field_kind,
                    field429_definitions[definition].strength,
                    source->magnitude, 0x3f1,
                    field429_definitions[definition].on_creature_handler);
                event->flags |= 1;
                insert_node_after(field, event);
                field->flags |= 2;
            }

            add_node_chain_to_cell(row, column, field);
            shared_field429_state.display[row].cells[column].flags |= 1;
            create_event_record(100, 0, 0, 0, 0, field,
                                    500, 0x97, 0);
        }
    }
    return 0;
}
