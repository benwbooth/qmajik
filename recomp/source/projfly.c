#include "qapi.h"
#include "gstate.h"
/* Projectile flight, animation, and impact recovery from MAJIK.EXE. */

#include <stdlib.h>

enum projectile_rule {
    PROJECTILE_RANGE_COST_PER_SQUARE = 10,
    PROJECTILE_TARGET_ROW_SHIFT = 8,
    PROJECTILE_BLOCKING_APPEARANCE = 50,
    PROJECTILE_VIEW_COORDINATE_BIAS = 1,
    PROJECTILE_STEP_ACROSS_OFFSET = 26,
    PROJECTILE_DRAW_STYLE_OFFSET = 40,
    PROJECTILE_STEP_DOWN_OFFSET = 50,
    PROJECTILE_DEFAULT_DRAW_STYLE = 0,
    PROJECTILE_COPY_IMAGE_OPERATION = 0
};

#define PROJECTILE_SCREEN_CELL_CHANGED 0x01U

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
extern int option_dwell_rate;
#define projectile_runtime shared_game_state
#define projectile_glyph_groups \
    ((qmajik_item_kind far * far * far)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define hit_floor_heads \
    (*(volatile unsigned long far * far * far *)&floor_list_table)
#define hit_creature_heads \
    (*(volatile unsigned long far * far * far *)(&floor_list_table + 4U))
#define projectile_row_scale \
    (*(unsigned int far *)(&video_class + PROJECTILE_STEP_ACROSS_OFFSET))
#define projectile_style \
    (*(int far *)(&video_class + PROJECTILE_DRAW_STYLE_OFFSET))
#define projectile_column_scale \
    (*(unsigned int far *)(&video_class + PROJECTILE_STEP_DOWN_OFFSET))

/* Fly a projectile along the line to the destination packed in the
   record after the flight record (row<<8|column), pacing itself to
   value/10 steps.  A refusing square ends the flight: a creature there
   takes the dispatched impact, a floor occupant with appearance 50+
   the mode-four action, anything else drops the projectile short.  In
   view, each step draws the projectile's kind glyph, dwells for the
   option_dwell_rate spin loop, then restores the square from the wipe
   image.  The flight record is freed on the way out. */
int projectile_fly_to_target(qmajik_item far *projectile,
                             qmajik_pool_record far *flight)
{
    int count;
    int glyph;
    unsigned long hit_object_address;
    unsigned long hit_feature_address;
    qmajik_pool_record far *target_record;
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

    if (can_see_coordinate(
            projectile_runtime.hero,
            projectile->row, projectile->column) != 0)
        play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

    if (flight != 0) {
        if (flight->magnitude == 0) {
            place_on_map(projectile->row, projectile->column,
                             projectile);
            goto release;
        }
        count = flight->magnitude / PROJECTILE_RANGE_COST_PER_SQUARE;
    }

    target_record = flight->next;
    if (target_record != 0) {
        target_row = target_record->magnitude >> PROJECTILE_TARGET_ROW_SHIFT;
        target_column = target_record->magnitude & QMAJIK_LOW_BYTE_MASK;
    }

    glyph = projectile_glyph_groups[projectile->item_class]
                [projectile->kind].glyph;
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
        selector = QMAJIK_LINE_DIAGONAL;
    if (absolute_column > absolute_row)
        selector = QMAJIK_LINE_COLUMN_MAJOR;
    if (absolute_row > absolute_column)
        selector = QMAJIK_LINE_ROW_MAJOR;
    if (absolute_row == 0)
        selector = QMAJIK_LINE_VERTICAL;
    if (absolute_column == 0)
        selector = QMAJIK_LINE_HORIZONTAL;

    absolute_row = delta_row;
    absolute_column = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        previous_row = row;
        previous_column = column;
        switch (selector) {
        case QMAJIK_LINE_DIAGONAL:
            row += row_step;
            column += column_step;
            break;
        case QMAJIK_LINE_VERTICAL:
            column += column_step;
            break;
        case QMAJIK_LINE_HORIZONTAL:
            row += row_step;
            break;
        case QMAJIK_LINE_COLUMN_MAJOR:
            column += column_step;
            row = (determinant - absolute_row * column) /
                  (absolute_column * -1);
            break;
        case QMAJIK_LINE_ROW_MAJOR:
            row += row_step;
            column = (absolute_column * row + determinant) /
                     absolute_row;
            break;
        }

        if (cell_accepts_object(row, column) == 0) {
            if ((hit_object_address = hit_creature_heads[
                    projectile_runtime.grid[row][column].creature]) != 0 &&
                run_to_hit_handlers(
                    (void far *)hit_object_address, projectile, 0) != 0) {
                resolve_item_impact(
                    (void far *)hit_object_address, projectile);
                goto retire;
            }

            if ((hit_feature_address = hit_floor_heads[
                    projectile_runtime.grid[row][column].floor_list]) != 0 &&
                ((qmajik_item far *)hit_feature_address)->appearance >=
                    PROJECTILE_BLOCKING_APPEARANCE) {
                apply_mode_four_action(
                    projectile,
                    (qmajik_item far *)hit_feature_address);
                goto retire;
            }

            place_on_map(previous_row, previous_column, projectile);
            goto retire;
        }

        if (projectile == 0 || projectile->flags == QMAJIK_RECORD_FREED)
            return 0;

        if (position_is_in_view(row, column) != 0 &&
            can_see_coordinate(
                projectile_runtime.hero, row, column) != 0) {
            moveto(
                (row - projectile_runtime.view_top +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_row_scale,
                (column - projectile_runtime.view_left +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_column_scale);
            projectile_runtime.glyph_echo.bytes[0] = (unsigned char)glyph;
            draw_game_text(
                projectile_style,
                &projectile_runtime.glyph_echo.bytes[0]);

            under_glyph = projectile_runtime.screen_cells[row][column].glyph;
            for (delay = 0; delay < option_dwell_rate; ++delay)
                ;

            moveto(
                (row - projectile_runtime.view_top +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_row_scale,
                (column - projectile_runtime.view_left +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_column_scale);
            projectile_runtime.glyph_echo.bytes[0] =
                (unsigned char)under_glyph;
            putimage(
                (row - projectile_runtime.view_top +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_row_scale,
                (column - projectile_runtime.view_left +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_column_scale,
                projectile_runtime.view_wipe_image,
                PROJECTILE_COPY_IMAGE_OPERATION);

            projectile_runtime.screen_cells[row][column].glyph =
                projectile_runtime.glyph_echo.bytes[0];
            if (projectile_runtime.glyph_echo.bytes[0] != ' ')
                draw_game_text(PROJECTILE_DEFAULT_DRAW_STYLE,
                               &projectile_runtime.glyph_echo.bytes[0]);
            projectile_runtime.screen_cells[row][column].flags |=
                PROJECTILE_SCREEN_CELL_CHANGED;
        }

        if (count-- <= 0)
            break;
        delta_row = target_row - row;
        delta_column = target_column - column;
    }

    place_on_map(row, column, projectile);

retire:
    if (projectile->flags == QMAJIK_RECORD_FREED)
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
