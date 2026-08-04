#include "gstate.h"
/* Projectile flight, animation, and impact recovery from MAJIK.EXE. */

#include <stdlib.h>

/* Item record being flown across the map. */
struct projectile {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d the square it flies from */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f */
    int state;                            /* +0x10 item flags; 0x80 marks a reclaimed record */
    unsigned char glyph_index;            /* +0x12 kind within the class table */
    unsigned char glyph_group;            /* +0x13 which class table */
};

/* The flight effect record; the next record packs the destination. */
struct flight_record {
    struct flight_record far *next;       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int value;                            /* +0x12 magnitude; the follower packs row<<8|column */
};

/* Grid entry (8 bytes per map square). */
struct world_cell {
    int feature_group;                    /* +0x00 floor-list table index */
    int object_group;                     /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

struct world_row {
    struct world_cell cells[50];
};

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct visual_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct visual_row {
    struct visual_cell cells[50];
};

/* Floor occupant hit mid-flight; the appearance byte gates the hit. */
struct hit_feature {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b descriptor appearance; 50 and up blocks */
};

/* Kind entry (11 bytes) inside a class table; only the glyph is read. */
struct glyph_entry {
    unsigned char glyph;                  /* +0x00 the kind's ground glyph */
    char far *name;                       /* +0x01 the kind's name */
    void far *variants;                   /* +0x05 the kind's variant table */
    unsigned int rank_flags;              /* +0x09 */
};

/* Game-state block view (DGROUP, flat 0x40570). */
struct projectile_runtime {
    char before_glyph[0x60];              /* leading state words — unread here */
    unsigned char glyph;                  /* +0x60 the one-character string glyphs are drawn through */
    char before_world[0xa7];              /* messages, view metrics, tables — unread here */
    struct world_row far *world;          /* +0x108 the grid pointer */
    char before_wipe[4];                  /* +0x10c unread here */
    int viewport_pixels[2];               /* +0x110 the wipe image far pointer, kept as two words */
    int row_origin;                       /* +0x114 top map row the view shows */
    int column_origin;                    /* +0x116 left map column the view shows */
    char before_visual[0x23];             /* clock, level, view corners, queues — unread here */
    struct visual_row far *visual;        /* +0x13b screen/terrain grid pointer */
    void far *creatures;                  /* +0x13f head of the creature list */
    long hero;                            /* +0x143 the hero pointer, kept as a long */
};

/* Display setup block layout; declared for reference, unused here. */
struct projectile_timing {
    char before_delay[0x12];              /* unread here */
    int delay;                            /* +0x12 */
    char before_row_scale[0x977];         /* unread here */
    unsigned int row_scale;               /* +0x98b square pixel step across */
    char before_style[0x0c];              /* unread here */
    int projectile_style;                 /* +0x999 draw style for the flying glyph */
    char before_column_scale[8];          /* unread here */
    unsigned int column_scale;            /* +0x9a3 square pixel step down */
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern unsigned char display_mode;
extern int option_dwell_rate;
#define projectile_runtime \
    (*(struct projectile_runtime far *)QMAJIK_GAME_DATA_BASE)
#define projectile_glyph_groups \
    ((struct glyph_entry far * far * far)(&nd003a + 16765U))
#define hit_floor_heads \
    (*(volatile unsigned long far * far * far *)&actor_detach_error)
#define hit_creature_heads \
    (*(volatile unsigned long far * far * far *)(&actor_detach_error + 4U))
#define projectile_row_scale \
    (*(unsigned int far *)(&display_mode + 26U))
#define projectile_style (*(int far *)(&display_mode + 40U))
#define projectile_column_scale \
    (*(unsigned int far *)(&display_mode + 50U))

/* Fly a projectile along the line to the destination packed in the
   record after the flight record (row<<8|column), pacing itself to
   value/10 steps.  A refusing square ends the flight: a creature there
   takes the dispatched impact, a floor occupant with appearance 50+
   the mode-four action, anything else drops the projectile short.  In
   view, each step draws the projectile's kind glyph, dwells for the
   option_dwell_rate spin loop, then restores the square from the wipe
   image.  The flight record is freed on the way out. */
int projectile_fly_to_target(struct projectile far *projectile,
                             struct flight_record far *flight)
{
    int count;
    int glyph;
    unsigned long hit_object_address;
    unsigned long hit_feature_address;
    struct flight_record far *target_record;
    int previous_row;
    int previous_column;
    int target_row;
    int target_column;
    int delay;
    int under_glyph;
    int delta_row;
    int delta_column;
    int absolute_row;
    int absolute_column;
    int row_step;
    int column_step;
    int determinant;
    int selector;
    register int row;
    register int column;

    if (path_reaches_coordinate(
            projectile_runtime.hero,
            projectile->row, projectile->column) != 0)
        play_sound_effect(10);

    if (flight != 0) {
        if (flight->value == 0) {
            place_map_object(projectile->row, projectile->column,
                             projectile);
            goto release;
        }
        count = flight->value / 10;
    }

    target_record = flight->next;
    if (target_record != 0) {
        target_row = target_record->value >> 8;
        target_column = target_record->value & 0xff;
    }

    glyph = projectile_glyph_groups[projectile->glyph_group]
                [projectile->glyph_index].glyph;
    row = projectile->row;
    column = projectile->column;
    delta_row = target_row - row;
    delta_column = target_column - column;
    absolute_row = abs(delta_row);
    absolute_column = abs(delta_column);
    row_step = delta_row > 0 ? 1 : -1;
    column_step = delta_column > 0 ? 1 : -1;
    determinant = delta_column * row * -1 + delta_row * column;

    if (absolute_row == absolute_column)
        selector = 1;
    if (absolute_column > absolute_row)
        selector = 8;
    if (absolute_row > absolute_column)
        selector = 0x10;
    if (absolute_row == 0)
        selector = 2;
    if (absolute_column == 0)
        selector = 4;

    absolute_row = delta_row;
    absolute_column = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        previous_row = row;
        previous_column = column;
        switch (selector) {
        case 1:
            row += row_step;
            column += column_step;
            break;
        case 2:
            column += column_step;
            break;
        case 4:
            row += row_step;
            break;
        case 8:
            column += column_step;
            row = (determinant - absolute_row * column) /
                  (absolute_column * -1);
            break;
        case 0x10:
            row += row_step;
            column = (absolute_column * row + determinant) /
                     absolute_row;
            break;
        }

        if (cell_accepts_object(row, column) == 0) {
            if ((hit_object_address = hit_creature_heads[
                    projectile_runtime.world[row].cells[column]
                        .object_group]) != 0 &&
                dispatch_linked_effects(
                    (void far *)hit_object_address, projectile, 0) != 0) {
                resolve_item_impact(
                    (void far *)hit_object_address, projectile);
                goto retire;
            }

            if ((hit_feature_address = hit_floor_heads[
                    projectile_runtime.world[row].cells[column]
                        .feature_group]) != 0 &&
                ((struct hit_feature far *)hit_feature_address)->appearance >= 50) {
                apply_mode_four_action(
                    projectile,
                    (struct hit_feature far *)hit_feature_address);
                goto retire;
            }

            place_map_object(previous_row, previous_column, projectile);
            goto retire;
        }

        if (projectile == 0 || projectile->state == 0x80)
            return 0;

        if (position_is_in_view(row, column) != 0 &&
            path_reaches_coordinate(
                projectile_runtime.hero, row, column) != 0) {
            moveto(
                (row - projectile_runtime.row_origin + 1) *
                    projectile_row_scale,
                (column - projectile_runtime.column_origin + 1) *
                    projectile_column_scale);
            projectile_runtime.glyph = (unsigned char)glyph;
            draw_game_text(
                projectile_style,
                &projectile_runtime.glyph);

            under_glyph = projectile_runtime.visual[row]
                              .cells[column].glyph;
            for (delay = 0; delay < option_dwell_rate; ++delay)
                ;

            moveto(
                (row - projectile_runtime.row_origin + 1) *
                    projectile_row_scale,
                (column - projectile_runtime.column_origin + 1) *
                    projectile_column_scale);
            projectile_runtime.glyph = (unsigned char)under_glyph;
            putimage(
                (row - projectile_runtime.row_origin + 1) *
                    projectile_row_scale,
                (column - projectile_runtime.column_origin + 1) *
                    projectile_column_scale,
                *((long far *)&projectile_runtime.viewport_pixels[0]), 0);

            projectile_runtime.visual[row].cells[column].glyph =
                projectile_runtime.glyph;
            if (projectile_runtime.glyph != ' ')
                draw_game_text(0, &projectile_runtime.glyph);
            projectile_runtime.visual[row].cells[column].flags |= 1;
        }

        if (count-- <= 0)
            break;
        delta_row = target_row - row;
        delta_column = target_column - column;
    }

    place_map_object(row, column, projectile);

retire:
    if (projectile->state == 0x80)
        return 0;
release:
    detach_and_free_object_run(projectile, flight);
    return 0;
}


#undef projectile_column_scale
#undef projectile_style
#undef projectile_row_scale
#undef hit_creature_heads
#undef hit_floor_heads
#undef projectile_glyph_groups
#undef projectile_runtime
