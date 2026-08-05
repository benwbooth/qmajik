#include "qapi.h"
#include "gstate.h"
/* The move-object command recovered from MAJIK.EXE. */

/* Partial creature-record view of the mover (49 bytes; recomp/NAMING.md). */
typedef qmajik_actor move_actor;

/*
 * Partial item-family view of the thing being moved: grade at +0x0c, the
 * square it lies on at +0x0d/+0x0e.
 */
typedef qmajik_item movable_record;

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The grid, the acting creature at
 * +0x135 and the hero at +0x143 are read here.
 */

extern unsigned char floor_list_table;
#define move_grid ((qmajik_index_row far *)shared_game_state.grid)
/* &floor_list_table anchors the list-table region: +0 is the pointer to
   the floor-list table (0x40ACA), whose slots head each square's chain of
   lying records. */
#define move_object_lists \
    (*(movable_record far * far * far *)&floor_list_table)
#ifndef __clang__
extern movable_record far *find_random_nearby_object(
    unsigned far *row, unsigned far *column);
#endif
#ifndef __clang__
extern int detach_object_chain();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int resolve_record_position();
#endif
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern int create_move_effect(move_actor far *actor,
                              movable_record far *record,
                              int row, int column);
#endif
#ifndef __clang__
extern int move_actor_minimum_value(move_actor far *actor);
#endif
#endif

static char message_what_object[] = "what object?";
static char message_aborted[] = "aborted";
static char message_no_object[] = "no object there";
char message_move_where[] = "move where?";

/* The move-object command.  A creature that is not the hero grabs a random
   object near its quarry and flings it at the quarry's square (the fling
   is start_item_flight in this unit), paying its pace into its stored
   moves.  The hero is prompted for an object square and a destination;
   the first lying record there is detached (position preserved across the
   detach) and flung likewise.  Answers 1 when a command was spent. */
int move_selected_object(void)
{
    unsigned far *row_pointer;
    unsigned far *column_pointer;
    unsigned row;
    unsigned column;
    unsigned old_row;
    unsigned old_column;
    movable_record far *record;

    row_pointer = &row;
    column_pointer = &column;

    if (shared_game_state.focus_actor != shared_game_state.hero) {
        if (shared_game_state.focus_actor->quarry == 0)
            return 0;
        *row_pointer = shared_game_state.focus_actor->quarry->row;
        *column_pointer = shared_game_state.focus_actor->quarry->column;
        record = find_random_nearby_object(row_pointer, column_pointer);
        if (record == 0)
            return 0;
        /* hold the position across the detach, which clears it */
        row = record->row;
        column = record->column;
        detach_object_chain(record);
        record->row = row;
        record->column = column;
        create_move_effect(shared_game_state.focus_actor, record,
                           shared_game_state.focus_actor->quarry->row,
                           shared_game_state.focus_actor->quarry->column);
        shared_game_state.focus_actor->stored_moves +=
            move_actor_minimum_value(shared_game_state.focus_actor);
        goto command_succeeded;
    }

    write_message_line(message_what_object);
    *row_pointer = shared_game_state.focus_actor->row;
    *column_pointer = shared_game_state.focus_actor->column;
    if (resolve_record_position(shared_game_state.focus_actor,
                              row_pointer, column_pointer) == 0)
        goto command_aborted;

    record = move_object_lists[move_grid[*row_pointer][*column_pointer]
                                   .floor_list];
    if (record == 0) {
        write_message_line(message_no_object);
        goto command_succeeded;
    }

    old_row = *row_pointer;
    old_column = *column_pointer;
    write_message_line(message_move_where);
    if (resolve_record_position(shared_game_state.focus_actor,
                              row_pointer, column_pointer) == 0) {
command_aborted:
        write_message_line(message_aborted);
        return 0;
    }

    detach_object_chain(record);
    record->row = old_row;
    record->column = old_column;
    create_move_effect(shared_game_state.focus_actor, record,
                       *row_pointer, *column_pointer);

command_succeeded:
    return 1;
}

#undef move_grid
