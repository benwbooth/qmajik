#include "gstate.h"
/* Projectile flight, animation, and impact recovery from MAJIK.EXE. */

#include <stdlib.h>

struct projectile {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
    char unused_0f;
    int state;
    unsigned char glyph_index;
    unsigned char glyph_group;
};

struct flight_record {
    struct flight_record far *next;
    char unused_04[0x0e];
    int value;
};

struct world_cell {
    int feature_group;
    int object_group;
    char unused_04[4];
};

struct world_row {
    struct world_cell cells[50];
};

struct visual_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct visual_row {
    struct visual_cell cells[50];
};

struct hit_feature {
    char unused_00[0x0b];
    unsigned char kind;
};

struct glyph_entry {
    unsigned char glyph;
    char unused_01[10];
};

struct projectile_runtime {
    char unused_000[0x60];
    unsigned char glyph;
    char unused_061[0xa7];
    struct world_row far *world;
    char unused_10c[4];
    int viewport_pixels[2];
    int row_origin;
    int column_origin;
    char unused_118[0x23];
    struct visual_row far *visual;
    char unused_13f[4];
    long focus;
};

struct projectile_timing {
    char unused_000[0x12];
    int delay;
    char unused_014[0x977];
    unsigned int row_scale;
    char unused_98d[0x0c];
    int projectile_style;
    char unused_99b[8];
    unsigned int column_scale;
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern unsigned char display_mode;
extern int option_dwell_rate;
#define projectile_runtime \
    (*(struct projectile_runtime far *)QMAJIK_GAME_DATA_BASE)
#define projectile_glyph_groups \
    ((struct glyph_entry far * far * far)(&nd003a + 16765U))
#define hit_feature_addresses \
    (*(volatile unsigned long far * far * far *)&actor_detach_error)
#define hit_object_addresses \
    (*(volatile unsigned long far * far * far *)(&actor_detach_error + 4U))
#define projectile_row_scale \
    (*(unsigned int far *)(&display_mode + 26U))
#define projectile_style (*(int far *)(&display_mode + 40U))
#define projectile_column_scale \
    (*(unsigned int far *)(&display_mode + 50U))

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
            projectile_runtime.focus,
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
            if ((hit_object_address = hit_object_addresses[
                    projectile_runtime.world[row].cells[column]
                        .object_group]) != 0 &&
                dispatch_linked_effects(
                    (void far *)hit_object_address, projectile, 0) != 0) {
                resolve_item_impact(
                    (void far *)hit_object_address, projectile);
                goto retire;
            }

            if ((hit_feature_address = hit_feature_addresses[
                    projectile_runtime.world[row].cells[column]
                        .feature_group]) != 0 &&
                ((struct hit_feature far *)hit_feature_address)->kind >= 50) {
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
                projectile_runtime.focus, row, column) != 0) {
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
#undef hit_object_addresses
#undef hit_feature_addresses
#undef projectile_glyph_groups
#undef projectile_runtime
