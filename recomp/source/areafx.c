#include "gstate.h"
/* Bounded radial action application recovered from MAJIK.EXE. */

/* Pool-record header view (catalog 1); the action being spread. */
struct area_action {
    struct area_action far *next;         /* +0x00 chain link */
    struct area_action far *previous;     /* +0x04 backward link */
    int definition;                       /* +0x08 kind word; low bits index the variant table */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the flag word is read here. */
struct area_definition {
    unsigned char before_divisor[3];      /* +0x00 small constants; no reader recovered here */
    unsigned char amount_divisor;         /* +0x03 scales a record's magnitude down */
    unsigned char glyph;                  /* +0x04 glyph drawn while the effect travels */
    char far *name;                       /* +0x05 the variant's display name */
    unsigned int flags;                   /* +0x09 flag word; 0x10 = marks cross kind-3 squares */
    unsigned int strength;                /* +0x0b master strength word */
    int handler;                          /* +0x0d handler-table index (table at 0x4E121) */
    int on_lying_handler;                 /* +0x0f handler run on what lies at the square */
    int on_creature_handler;              /* +0x11 handler run on the creature at the square */
    int always_handler;                   /* +0x13 handler always run for the square */
    int effect_kind;                      /* +0x15 kind of the per-square record a spread updates */
    unsigned int clear_mask;              /* +0x17 expiry clear mask */
    char before_gone_text[2];             /* +0x19 no reader recovered */
    char far *gone_text;                  /* +0x1b expiry message */
    char entry_tail[2];                   /* +0x1f no reader recovered */
};

/* Screen/terrain grid cell: glyph plus attribute bits; bit 2 is the
   scratch mark the boundary pass leaves and this pass consumes. */
struct area_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct area_display_cell area_display_row[50];

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct area_shared_state {
    char before_display[0x13b];           /* game state up to the screen grid — unread here */
    area_display_row far *display;        /* +0x13b screen/terrain grid pointer */
};

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define area_definitions ((struct area_definition near *)QMAJIK_TYPE_BYTES)
#else
struct area_definition area_definitions[177];
#endif

#define area_shared \
    (*(struct area_shared_state far *)QMAJIK_GAME_DATA_BASE)
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define clamp_area_row clamp_map_row
#define clamp_area_column clamp_map_column
#define prepare_area_boundary mark_line_path
#define apply_area_cell execute_cell_position_callbacks
#else
extern int clamp_area_row(int row);
extern int clamp_area_column(int column);
extern void prepare_area_boundary(int center_row, int center_column,
                                  int row, int column,
                                  int draw_boundary);
extern void apply_area_cell(int row, int column,
                            struct area_action far *action);
#endif

/* Apply an action over a square area around the centre: mark every
   line from the centre to the clamped box edges (the marks stop at
   blocking terrain), then visit the marked squares ring by ring from
   the centre outward, running the action's cell callbacks and clearing
   each mark.  The radius is capped at 5 for definitions past 5. */
int apply_bounded_area(struct area_action far *action, int radius,
                       int center_row, int center_column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int draw_boundary;
    int scan_column;
    register int distance;
    register int scan_row;

    minimum_row = center_row - radius;
    minimum_row = clamp_area_row(minimum_row);
    maximum_row = center_row + radius;
    maximum_row = clamp_area_row(maximum_row);
    minimum_column = center_column - radius;
    minimum_column = clamp_area_column(minimum_column);
    maximum_column = center_column + radius;
    maximum_column = clamp_area_column(maximum_column);

    if (radius > 4 && (action->definition & 0x7fff) > 5)
        radius = 5;

    if ((area_definitions[action->definition & 0x7fff].flags & 0x10) == 0)
        draw_boundary = 0;
    else
        draw_boundary = 1;

    scan_row = minimum_row;
    while (scan_row <= maximum_row) {
        prepare_area_boundary(center_row, center_column, scan_row,
                              minimum_column, draw_boundary);
        prepare_area_boundary(center_row, center_column, scan_row,
                              maximum_column, draw_boundary);
        scan_row++;
    }
    scan_column = minimum_column;
    while (scan_column <= maximum_column) {
        prepare_area_boundary(center_row, center_column, minimum_row,
                              scan_column, draw_boundary);
        prepare_area_boundary(center_row, center_column, maximum_row,
                              scan_column, draw_boundary);
        scan_column++;
    }

    distance = 0;
    while (distance <= radius) {
        scan_row = center_row - distance;
        while (scan_row <= center_row + distance) {
            if (scan_row >= minimum_row && scan_row <= maximum_row) {
                if (center_column - distance >= minimum_column &&
                    (area_shared.display[scan_row]
                        [center_column - distance].flags & 2) != 0) {
                    apply_area_cell(scan_row, center_column - distance,
                                    action);
                    area_shared.display[scan_row]
                        [center_column - distance].flags &= 0xfd;
                }
                if (center_column + distance <= maximum_column &&
                    (area_shared.display[scan_row]
                        [center_column + distance].flags & 2) != 0) {
                    apply_area_cell(scan_row, center_column + distance,
                                    action);
                    area_shared.display[scan_row]
                        [center_column + distance].flags &= 0xfd;
                }
            }
            scan_row++;
        }

        scan_column = center_column - distance;
        while (scan_column <= center_column + distance) {
            if (scan_column >= minimum_column &&
                scan_column <= maximum_column) {
                if (center_row - distance >= minimum_row &&
                    (area_shared.display[center_row - distance]
                        [scan_column].flags & 2) != 0) {
                    apply_area_cell(center_row - distance, scan_column,
                                    action);
                    area_shared.display[center_row - distance]
                        [scan_column].flags &= 0xfd;
                }
                if (center_row + distance <= maximum_row &&
                    (area_shared.display[center_row + distance]
                        [scan_column].flags & 2) != 0) {
                    apply_area_cell(center_row + distance, scan_column,
                                    action);
                    area_shared.display[center_row + distance]
                        [scan_column].flags &= 0xfd;
                }
            }
            scan_column++;
        }
        distance++;
    }
    return 0;
}
