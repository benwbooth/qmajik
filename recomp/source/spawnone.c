#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Random single-record map spawning recovered from MAJIK.EXE. */

enum random_area_burst_rule {
    RANDOM_AREA_BURST_ROLL = 10,
    RANDOM_AREA_BURST_PRIMARY_A_LIMIT = 4,
    RANDOM_AREA_BURST_PRIMARY_B_LIMIT = 6,
    RANDOM_AREA_BURST_VIEW_ADJUSTMENT = 1
};

extern unsigned char master_variant_table_end;
#define effect_variants \
    ((qmajik_action_definition far *)(&master_variant_table_end - \
                                      QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#ifndef __clang__
extern int random_below(int limit);
#endif

/* Spawn one area record on a random open square of the visible screen:
   pick kind 0x803e (4 in 10), else 0x803d (6 in 10 of the rest), else
   0x803f, with magnitude level/4+1, spread it over an area scaled down
   by the variant's divisor, then free the template record. */
int spawn_random_single_record(void)
{
    int scaled_value;
    int column;
    qmajik_pool_record far *record;
    register unsigned int kind;
    register int row;

    play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
    if (random_below(RANDOM_AREA_BURST_ROLL) <
        RANDOM_AREA_BURST_PRIMARY_A_LIMIT)
        kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_PRIMARY_A_INDEX);
    else if (random_below(RANDOM_AREA_BURST_ROLL) <
             RANDOM_AREA_BURST_PRIMARY_B_LIMIT)
        kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_PRIMARY_B_INDEX);
    else
        kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_PRIMARY_C_INDEX);

    scaled_value =
        (shared_game_state.dungeon_level /
             QMAJIK_AREA_BURST_LEVEL_DIVISOR +
         QMAJIK_AREA_BURST_BASE_MAGNITUDE) /
        effect_variants[kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
            .amount_divisor;
    record = make_record(kind, 0,
                         shared_game_state.dungeon_level /
                             QMAJIK_AREA_BURST_LEVEL_DIVISOR +
                             QMAJIK_AREA_BURST_BASE_MAGNITUDE,
                         0, 0);

    do {
        row = random_below(QMAJIK_VIEW_ROWS) + shared_game_state.view_top -
              RANDOM_AREA_BURST_VIEW_ADJUSTMENT;
        column = random_below(QMAJIK_VIEW_COLUMNS) +
                 shared_game_state.view_left -
                 RANDOM_AREA_BURST_VIEW_ADJUSTMENT;
    } while (shared_game_state.grid[row][column].terrain !=
             QMAJIK_TERRAIN_OCCUPIED);

    apply_bounded_area(record, scaled_value, row, column);
    free_record_chain(record);
    return 0;
}


#undef effect_variants
