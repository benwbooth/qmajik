#include "qapi.h"
#include "gstate.h"
/* Room darkening pass (sinks light records with depth) recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */

/* Contextual name for the canonical room-light effect. */
typedef qmajik_effect_record room_light_record;

/* shared_game_state / trap_record_groups are historical names, frozen with the
   fragment's manifest: this pass darkens rooms. trap_record_groups is
   the record list table at 0x40AD2, reached through the list-table
   anchor floor_list_table (0x40ACA). */
extern unsigned char floor_list_table;
#define trap_record_groups \
    (*(room_light_record far * far * far *)(&floor_list_table + 8U))
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int trap_position_is_valid(int row, int column);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern int add_node_chain_to_cell();
#endif

/* Darken the dungeon's rooms (MAJIK+0x09C9F; the shims' darken_rooms;
   its one caller only enters past dungeon level twenty). One region per
   twenty levels plus one: each region rolls the whole map for a plain
   (kind 6) base square, then lands regions-times-three marks on plain,
   in-bounds squares within the region's band of the base. A mark finds
   the square's cell-light record on the room-slot chain
   (find_record_by_kind walks the kind word) - making and attaching an
   empty one when there is none, and sinks its magnitude by 120 per ten
   levels of depth. Both search loops look at square (0,0) before their
   first roll, exactly as the original jumps straight to its tests. */
int darken_rooms(void)
{
    int base_row;
    int base_column;
    int region;
    int mark;
    room_light_record far *light;
    register int row;
    register int column;

    for (region = 0;
         region < shared_game_state.dungeon_level / 20 + 1;
         region++) {
        base_row = 0;
        base_column = 0;
        while (shared_game_state.grid[base_row][base_column].terrain != QMAJIK_TERRAIN_PLAIN) {
            base_row = random_below(96) + 2;
            base_column = random_below(46) + 2;
        }
        for (mark = 0;
             mark < (shared_game_state.dungeon_level / 20 + 1) * 3;
             mark++) {
            row = 0;
            column = row;
            while (shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_PLAIN ||
                   trap_position_is_valid(row, column) == 0) {
                row = shared_game_state.dungeon_level / 20 + base_row + 1 -
                      random_below((shared_game_state.dungeon_level / 20 + 1) * 2);
                column = shared_game_state.dungeon_level / 20 + base_column + 1 -
                         random_below((shared_game_state.dungeon_level / 20 + 1) * 2);
            }
            if ((light = (room_light_record far *)find_record_by_kind(
                     trap_record_groups[
                         shared_game_state.grid[row][column].record_list],
                     QMAJIK_EFFECT_CELL_LIGHT)) == 0) {
                light = make_record(QMAJIK_EFFECT_CELL_LIGHT, 0, 0, 0, 0);
                add_node_chain_to_cell(row, column, light);
            }
            light->magnitude -= (shared_game_state.dungeon_level / 10) * 120;
        }
    }
    return 0;
}
