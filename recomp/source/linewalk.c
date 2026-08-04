#include "gstate.h"
/* Bounded visible coordinate-line walk recovered from MAJIK.EXE. */

/* Eight-byte grid entry (catalog 9); only the kind word is read. */
struct line_map_cell {
    unsigned int object_group;            /* +0x00 indexes the floor/owner list table at 0x40ACA */
    unsigned int actor_group;             /* +0x02 indexes the creature list table at 0x40ACE */
    unsigned int record_group;            /* +0x04 indexes the record list table at 0x40AD2 */
    int terrain_kind;                     /* +0x06 the position's kind word (3/8 stop the walk) */
};

typedef struct line_map_cell line_map_row[50];

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct line_display_cell {
    unsigned char glyph;
    unsigned char flags;                  /* bit 1 marks the square changed */
};

typedef struct line_display_cell line_display_row[50];

/* Opaque creature record; only its address is used here. */
struct line_actor {
    int opaque;
};

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct line_shared_state {
    char before_output_glyph[0x60];       /* leading state words — unread here */
    unsigned char output_glyph;           /* +0x60 the one-character string glyphs are drawn through */
    char before_map[0xa7];                /* messages, view metrics, tables — unread here */
    line_map_row far *map;                /* +0x108 the grid pointer */
    char before_wipe[4];                  /* +0x10c unread here */
    void far *wipe_image;                 /* +0x110 the blank-square image */
    int view_row;                         /* +0x114 top map row the view shows */
    int view_column;                      /* +0x116 left map column the view shows */
    char before_acting[0x1d];             /* clock, level, view corners — unread here */
    struct line_actor far *acting_creature; /* +0x135 creature whose turn is being taken */
    int message_line;                     /* +0x139 which message line is next */
    line_display_row far *display;        /* +0x13b screen/terrain grid pointer */
    void far *creature_list;              /* +0x13f head of the creature chain */
    struct line_actor far *hero;          /* +0x143 the hero pointer */
};

/* Display setup block view (base 0x51940; catalog 12). */
struct line_screen_state {
    char before_row_scale[0x98b];         /* driver and layout state — unread here */
    unsigned int row_scale;               /* +0x98b square pixel step across (0x522CB) */
    char before_ring_colour[0x0c];        /* unread here */
    int ring_colour;                      /* +0x999 colour effect glyphs are drawn in (0x522D9) */
    char before_column_scale[8];          /* unread here */
    unsigned int column_scale;            /* +0x9a3 square pixel step down (0x522E3) */
};

extern unsigned char display_mode;
#define line_shared \
    (*(struct line_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define line_screen                                                \
    (*(struct line_screen_state far *)                              \
         ((unsigned char far *)&display_mode - 2417U))
extern int __abs__(int value);
extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate();
extern void moveto(int x, int y);
extern void draw_game_text();
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define refresh_line_actor_edges refresh_actor_view_edges
#else
extern void refresh_line_actor_edges(struct line_actor far *actor);
#endif

/* Walk *row_pointer/*column_pointer along the line toward the target
   square, drawing the glyph on squares in the hero's view and sight;
   each square costs 10 of the budget.  Returns 0 when blocking terrain
   (kind 3 or 8) ends the walk, 1 otherwise; refreshes the hero's view
   edges when the hero is the acting creature. */
int walk_visible_coordinate_line(int far *row_pointer,
                                 int far *column_pointer,
                                 int target_row, int target_column,
                                 int budget, int glyph,
                                 int ignore_blocking_terrain)
{
    int delta_row;
    int delta_column;
    int row_step;
    int column_step;
    int line_constant;
    int direction;
    int terrain_kind;
    register int row_magnitude;
    register int column_magnitude;

    delta_row = target_row - *row_pointer;
    delta_column = target_column - *column_pointer;
    row_magnitude = __abs__(delta_row);
    column_magnitude = __abs__(delta_column);
    row_step = delta_row > 0 ? 1 : -1;
    column_step = delta_column > 0 ? 1 : -1;
    line_constant = *row_pointer * delta_column * -1 +
                    *column_pointer * delta_row;

    /* Line shapes: 1 diagonal, 2 vertical, 4 horizontal,
       8 mostly-vertical, 0x10 mostly-horizontal. */
    if (row_magnitude == column_magnitude)
        direction = 1;
    if (column_magnitude > row_magnitude)
        direction = 8;
    if (row_magnitude > column_magnitude)
        direction = 0x10;
    if (row_magnitude == 0)
        direction = 2;
    if (column_magnitude == 0)
        direction = 4;

    row_magnitude = delta_row;
    column_magnitude = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        switch (direction) {
        case 1:
            *row_pointer += row_step;
        case 2:
            *column_pointer += column_step;
            break;
        case 4:
            *row_pointer += row_step;
            break;
        case 8:
            *column_pointer += column_step;
            *row_pointer =
                (line_constant - row_magnitude * *column_pointer) /
                (column_magnitude * -1);
            break;
        case 0x10:
            *row_pointer += row_step;
            *column_pointer =
                (column_magnitude * *row_pointer + line_constant) /
                row_magnitude;
            break;
        }

        if (position_is_in_view(*row_pointer, *column_pointer) != 0 &&
            path_reaches_coordinate(line_shared.hero,
                                    *row_pointer, *column_pointer) != 0 &&
            glyph != 0) {
            moveto(
                (*row_pointer - line_shared.view_row + 1) *
                    line_screen.row_scale,
                (*column_pointer - line_shared.view_column + 1) *
                    line_screen.column_scale);
            line_shared.output_glyph = glyph;
            line_shared.display[*row_pointer][*column_pointer].glyph =
                line_shared.output_glyph;
            draw_game_text(line_screen.ring_colour,
                           &line_shared.output_glyph);
            line_shared.display[*row_pointer][*column_pointer].flags |= 1;
        }

        if (ignore_blocking_terrain == 0) {
            terrain_kind =
                line_shared.map[*row_pointer][*column_pointer].terrain_kind;
            if (terrain_kind == 3 || terrain_kind == 8)
                return 0;
        }

        if ((budget -= 10) <= 0)
            break;
        delta_row = target_row - *row_pointer;
        delta_column = target_column - *column_pointer;
    }

    if (line_shared.acting_creature == line_shared.hero)
        refresh_line_actor_edges(line_shared.hero);
    return 1;
}
