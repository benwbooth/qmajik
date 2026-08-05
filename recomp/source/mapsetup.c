#include "qapi.h"
#include "gstate.h"
/* Top-level map-generation selector recovered from MAJIK.EXE. */

#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int choose_rubble_glyph(void);
#endif
#ifndef __clang__
extern int initialize_map_grid(void);
#endif
#ifndef __clang__
extern int clear_all_cells(void);
#endif
#ifndef __clang__
extern int build_structured_map(void);
#endif
#ifndef __clang__
extern int create_random_map_paths(void);
#endif
#ifndef __clang__
extern int build_varied_map(void);
#endif
#ifndef __clang__
extern int populate_generated_items(int level);
#endif
#ifndef __clang__
extern int populate_level_actors(int level, int mode);
#endif
#ifndef __clang__
extern int spawn_level_supplies(int level);
#endif
extern unsigned char item_definition_data;
/* The two homes of the level's rubble glyph (see mapcode.c). */
#define map_code_byte (*(unsigned char far *)(&item_definition_data + 16600U))
#define chosen_rubble_word (*(int far *)(QMAJIK_GAME_DATA_BASE + 10U))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

/* Roll which of the three layouts this level gets, and build it. Two in
   twenty: the structured town - rubble forced to the primary rubble glyph,
   (initialize_map_grid binds to the razing pass), every square flooded
   open, and the walled buildings laid out. Otherwise two in twenty of
   the rest: the corridor web over a razed map. Everything else: the
   varied dungeon (build_varied_map binds to generate_large_map). Each
   path stocks the level's items - the structured town skips
   populate_generated_items and passes mode 1 to the stocker - and
   every path ends by placing the four origin things. */
int generate_level_map(void)
{
    if (random_below(20) < 3) {
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH;
        initialize_map_grid();
        clear_all_cells();
        build_structured_map();
        goto finish_mode_one;
    }

    if (random_below(20) >= 3)
        goto finish_mode_zero;

    choose_rubble_glyph();
    initialize_map_grid();
    create_random_map_paths();
    populate_generated_items(current_level);

finish_mode_one:
    populate_level_actors(current_level, 1);
    goto map_ready;

finish_mode_zero:
    choose_rubble_glyph();
    initialize_map_grid();
    build_varied_map();
    populate_generated_items(current_level);
    populate_level_actors(current_level, 0);

map_ready:
    spawn_level_supplies(current_level);
    return 0;
}
