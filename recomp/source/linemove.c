#include "qapi.h"
#include "gstate.h"
/* Grid-line actor movement and collision dispatch recovered from MAJIK.EXE. */

enum line_movement_rule {
    LINE_MOVEMENT_STEP_DIVISOR = 10,
    LINE_COLLISION_APPEARANCE = 50,
    LINE_DIRECTION_DIAGONAL = 1,
    LINE_DIRECTION_HORIZONTAL = 2,
    LINE_DIRECTION_VERTICAL = 4,
    LINE_DIRECTION_COLUMN_DOMINANT = 8,
    LINE_DIRECTION_ROW_DOMINANT = 16,
    LINE_SCROLL_MARGIN = 4
};

extern unsigned char floor_list_table;
#define line_object_groups \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define line_actor_groups \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))

#ifndef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#ifndef __clang__
extern void finish_special_line_actor(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int __abs__(int operand);
#endif

/* Walk a creature along the Bresenham-style line to the destination
   packed in the record after this one (row<<8|column), one square at a
   time.  A square that refuses the mover ends the flight: a creature
   there gets resolve_actor_collision, a floor occupant with appearance
   50+ gets apply_position_damage.  Kind-11 records pace the walk to
   amount/10 steps.  Afterwards the mover is re-seated, the record
   removed, the view rescrolled for the hero, and mode 0x40 hands off
   to the cell scan. */
int move_actor_along_line(qmajik_actor far *actor,
                          qmajik_pool_record far *record)
{
    int remaining;
    qmajik_actor far *cell_actor;
    qmajik_item far *cell_object;
    qmajik_pool_record far *target;
    int target_row;
    int target_column;
    int saved_row;
    int saved_column;
    int row_difference;
    int column_difference;
    int absolute_row;
    int absolute_column;
    int row_step;
    int column_step;
    int line_constant;
    int direction_mode;
    int original_row;
    int original_column;
    register int row;
    register int column;

    row = actor->row;
    original_row = saved_row = row;
    column = actor->column;
    original_column = saved_column = column;

    if (record->kind == QMAJIK_EFFECT_ITEM_FLIGHT) {
        if (record->magnitude == 0)
            return 0;
        remaining = record->magnitude / LINE_MOVEMENT_STEP_DIVISOR;
    }

    if (find_visible_actor(
            shared_game_state.hero->row, shared_game_state.hero->column,
            actor->row, actor->column) != 0)
        play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

    target = record->next;
    target_row = target->magnitude >> QMAJIK_FLIGHT_TARGET_ROW_SHIFT;
    target_column = target->magnitude & QMAJIK_LOW_BYTE_MASK;
    row_difference = target_row - row;
    column_difference = target_column - column;
    absolute_row = __abs__(row_difference);
    absolute_column = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    line_constant = column_difference * row * -1 +
                    row_difference * column;

    if (absolute_row == absolute_column)
        direction_mode = LINE_DIRECTION_DIAGONAL;
    if (absolute_column > absolute_row)
        direction_mode = LINE_DIRECTION_COLUMN_DOMINANT;
    if (absolute_row > absolute_column)
        direction_mode = LINE_DIRECTION_ROW_DOMINANT;
    if (absolute_row == 0)
        direction_mode = LINE_DIRECTION_HORIZONTAL;
    if (absolute_column == 0)
        direction_mode = LINE_DIRECTION_VERTICAL;

    absolute_row = row_difference;
    absolute_column = column_difference;

    while (row_difference != 0 || column_difference != 0) {
        switch (direction_mode) {
    case LINE_DIRECTION_DIAGONAL:
        row += row_step;
    case LINE_DIRECTION_HORIZONTAL:
        column += column_step;
        break;
    case LINE_DIRECTION_VERTICAL:
        row += row_step;
        break;
    case LINE_DIRECTION_COLUMN_DOMINANT:
        column += column_step;
        row = (line_constant - absolute_row * column) /
              (absolute_column * -1);
        break;
    case LINE_DIRECTION_ROW_DOMINANT:
        row += row_step;
        column = (absolute_column * row + line_constant) /
                 absolute_row;
        break;
        }

        if (cell_accepts_object(row, column) == 0) {
            if (original_row != saved_row ||
                original_column != saved_column) {
                detach_actor_from_cell(actor);
                add_actor_to_cell(saved_row, saved_column, actor);
            }

            if ((cell_actor = line_actor_groups[
                     shared_game_state.grid[row][column].creature]) != 0) {
                resolve_actor_collision(actor, cell_actor);
                goto collision_complete;
            }

            if ((cell_object = line_object_groups[
                     shared_game_state.grid[row][column].floor_list]) != 0 &&
                cell_object->appearance >= LINE_COLLISION_APPEARANCE) {
                apply_position_damage(actor, cell_object);
collision_complete:
                if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
                    return 0;
            }

            detach_and_free_effect(actor, record);
            return 0;
        }

        saved_row = row;
        saved_column = column;
        if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
            return 0;
        if (remaining-- <= 0)
            break;
        row_difference = target_row - row;
        column_difference = target_column - column;
    }

    if (original_row != row || original_column != column) {
        detach_actor_from_cell(actor);
        add_actor_to_cell(row, column, actor);
    }
    detach_and_free_effect(actor, record);

    if (shared_game_state.hero == actor) {
        if (record_is_in_view(actor) == 0)
            adjust_scrolling_view(actor->row, actor->column, 0,
                                  LINE_SCROLL_MARGIN,
                                  actor->glyph);
        refresh_actor_view_edges(actor);
    }
    if ((actor->modes & QMAJIK_CREATURE_SCANS_FLOOR) != 0)
        finish_special_line_actor(actor);
    return 0;
}


#undef line_actor_groups
#undef line_object_groups
