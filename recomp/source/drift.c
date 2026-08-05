#include "qapi.h"
#include "gstate.h"
/* Drifting field-record decay and wander recovered from MAJIK.EXE. */

/* Contextual names for the canonical field and position effects. */
typedef qmajik_effect_record drift_record;

/* Its position child; the magnitude packs row<<8|column. */
typedef qmajik_effect_record drift_position;

/* One screen cell: glyph plus change/seen flag bits. */
/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The grid pointer at +0x108 and the
 * screen grid pointer at +0x13b are read here.
 */

/* "dcl"/"dcl2": leftover debug markers for a missing position child. */
static char drift_missing_position[] = "dcl";
static char drift_missing_new_position[] = "dcl2";

extern unsigned char movement_and_startup_data;
/* The per-direction step tables (0x40580/0x40594), the same pair gameutil.c
   reaches as direction_columns/direction_rows. */
#define drift_column_delta ((int far *)(&movement_and_startup_data - 20))
#define drift_row_delta ((int far *)(&movement_and_startup_data))
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#ifndef __clang__
extern int unlink_cell_link();
#endif
#ifndef __clang__
extern int free_record_chain();
#endif
#ifndef __clang__
extern int position_in_bounds();
#endif
#ifndef __clang__
extern int add_node_chain_to_cell();
#endif
#ifndef __clang__
extern int write_message_line();
#endif

/* One tick of a drifting field (gas cloud style): on most rolls it loses a
   third of its magnitude plus one -- under two it is unlinked, recycled and
   its square marked changed -- and it usually also drifts one step in a
   random direction (numpad die, 5 = stay), refused off-map squares and
   terrain kinds 3 and 8, repacking its position child when it moves.
   Answers 1 when the record is gone. */
int update_decaying_record(drift_record far *record)
{
    drift_position far *position;
    int new_row;
    int new_column;
    int direction;
    int terrain_kind;
    register int row;
    register int column;

    if (record->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(20) >= 2) {
        record->magnitude = record->magnitude - record->magnitude / 3 - 1;
        if ((position = find_record_by_kind(
                 record, QMAJIK_EFFECT_FIELD_POSITION)) == 0) {
            write_message_line(drift_missing_position);
            return 1;
        }

        row = position->magnitude >> 8;
        column = position->magnitude & QMAJIK_LOW_BYTE_MASK;
        if (record->magnitude < 2) {
            unlink_cell_link(record, row, column);
            free_record_chain(record);
            shared_game_state.screen_cells[row][column].flags |=
                QMAJIK_DISPLAY_CELL_CHANGED;
            return 1;
        }

        if (random_below(20) < 15) {
            do {
                direction = random_below(9);
            } while (direction == QMAJIK_DIRECTION_CENTER);
            new_row = drift_row_delta[direction] + row;
            new_column = drift_column_delta[direction] + column;
            if (position_in_bounds(new_row, new_column) != 0) {
                terrain_kind =
                    shared_game_state.grid[new_row][new_column].terrain;
                if (terrain_kind != QMAJIK_TERRAIN_WALLED &&
                    terrain_kind != QMAJIK_TERRAIN_WALL) {
                    unlink_cell_link(record, row, column);
                    shared_game_state.screen_cells[row][column].flags |=
                        QMAJIK_DISPLAY_CELL_CHANGED;
                    add_node_chain_to_cell(new_row, new_column, record);
                    shared_game_state.screen_cells[new_row][new_column].flags |=
                        QMAJIK_DISPLAY_CELL_CHANGED;
                    if ((position =
                             find_record_by_kind(
                                 record,
                                 QMAJIK_EFFECT_FIELD_POSITION)) == 0) {
                        write_message_line(drift_missing_new_position);
                        return 1;
                    }
                    position->magnitude =
                        new_row << 8 | new_column;
                }
            }
        }
    }
    return 0;
}
