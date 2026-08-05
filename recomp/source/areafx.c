#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Bounded radial action application recovered from MAJIK.EXE. */

typedef qmajik_effect_record area_action;

#define AREA_DEFINITION_DRAWS_BOUNDARY 0x10U

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the flag word is read here. */
/* Screen/terrain grid cell: glyph plus attribute bits; bit 2 is the
   scratch mark the boundary pass leaves and this pass consumes. */
/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define area_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#else
qmajik_action_definition area_definitions[177];
#endif

#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define clamp_area_row clamp_map_row
#define clamp_area_column clamp_map_column
#define prepare_area_boundary mark_line_path
#define apply_area_cell execute_cell_position_callbacks
#else
#ifndef __clang__
extern int clamp_area_row(int row);
#endif
#ifndef __clang__
extern int clamp_area_column(int column);
#endif
#ifndef __clang__
extern void prepare_area_boundary(int center_row, int center_column,
                                  int row, int column,
                                  int draw_boundary);
#endif
#ifndef __clang__
extern void apply_area_cell(int row, int column,
                            area_action far *action);
#endif
#endif

/* Apply an action over a square area around the centre: mark every
   line from the centre to the clamped box edges (the marks stop at
   blocking terrain), then visit the marked squares ring by ring from
   the centre outward, running the action's cell callbacks and clearing
   each mark.  The radius is capped at 5 for definitions past 5. */
int apply_bounded_area(area_action far *action, int radius,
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

    if (radius > 4 && ((int)action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK) > 5)
        radius = 5;

    if ((area_definitions[
             (int)action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].flags &
         AREA_DEFINITION_DRAWS_BOUNDARY) == 0)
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
                    (shared_game_state.screen_cells[scan_row]
                        [center_column - distance].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(scan_row, center_column - distance,
                                    action);
                    shared_game_state.screen_cells[scan_row]
                        [center_column - distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (center_column + distance <= maximum_column &&
                    (shared_game_state.screen_cells[scan_row]
                        [center_column + distance].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(scan_row, center_column + distance,
                                    action);
                    shared_game_state.screen_cells[scan_row]
                        [center_column + distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
            scan_row++;
        }

        scan_column = center_column - distance;
        while (scan_column <= center_column + distance) {
            if (scan_column >= minimum_column &&
                scan_column <= maximum_column) {
                if (center_row - distance >= minimum_row &&
                    (shared_game_state.screen_cells[center_row - distance]
                        [scan_column].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(center_row - distance, scan_column,
                                    action);
                    shared_game_state.screen_cells[center_row - distance]
                        [scan_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (center_row + distance <= maximum_row &&
                    (shared_game_state.screen_cells[center_row + distance]
                        [scan_column].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(center_row + distance, scan_column,
                                    action);
                    shared_game_state.screen_cells[center_row + distance]
                        [scan_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
            scan_column++;
        }
        distance++;
    }
    return 0;
}
