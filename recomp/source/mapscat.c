#include "qapi.h"
/* Structured layout: a lattice of walled buildings, recovered from MAJIK.EXE. */

enum structured_map_rule {
    STRUCTURED_MAP_LATTICE_ROWS = 4,
    STRUCTURED_MAP_LATTICE_COLUMNS = 9,
    STRUCTURED_MAP_BLOCK_SPACING = 10,
    STRUCTURED_MAP_BUILDING_CENTER_OFFSET = 5,
    STRUCTURED_MAP_SMALL_FEATURE_OFFSET = 7,
    STRUCTURED_MAP_LAST_DOUBLE_WIDTH_COLUMN = 7,
    STRUCTURED_MAP_LARGE_ROLL = 10,
    STRUCTURED_MAP_LARGE_ROLL_LIMIT = 6,
    STRUCTURED_MAP_SMALL_ROLL = 20,
    STRUCTURED_MAP_SMALL_ROLL_LIMIT = 8,
    STRUCTURED_MAP_ADJACENT_SMALL_LIMIT = 13,
    STRUCTURED_MAP_SQUARE_ROLL = 20,
    STRUCTURED_MAP_SQUARE_ROLL_LIMIT = 16
};

#ifndef __clang__
extern int wall_the_border(void);
#endif
#ifndef __clang__
extern int normalize_map_state_six(void);
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int build_square_map_feature(int row, int column);
#endif
#ifndef __clang__
extern int build_large_map_feature(int row, int column);
#endif
#ifndef __clang__
extern int build_small_map_feature(int row, int column);
#endif

/* Build the structured map (the mapall TU's build_structured_map): wall
   the border, then walk a four-by-nine lattice of ten-square blocks.
   Six in ten blocks (while the column allows the double width) take a
   large twenty-by-ten building - sometimes with a small one inside and
   another in the next block, which is skipped. The rest roll for a
   square building (sixteen in twenty) and a small one (eight in
   twenty). Plain squares (kind 6) are folded back to open floor at the
   end. */
int scatter_small_map_features(void)
{
    register int row;
    register int column;

    wall_the_border();
    for (row = 0; row < STRUCTURED_MAP_LATTICE_ROWS; ++row) {
        for (column = 0; column < STRUCTURED_MAP_LATTICE_COLUMNS;
             ++column) {
            if (random_below(STRUCTURED_MAP_LARGE_ROLL) <
                    STRUCTURED_MAP_LARGE_ROLL_LIMIT &&
                column <= STRUCTURED_MAP_LAST_DOUBLE_WIDTH_COLUMN) {
                build_large_map_feature(
                    column * STRUCTURED_MAP_BLOCK_SPACING +
                        STRUCTURED_MAP_BUILDING_CENTER_OFFSET,
                    row * STRUCTURED_MAP_BLOCK_SPACING +
                        STRUCTURED_MAP_BUILDING_CENTER_OFFSET);
                if (random_below(STRUCTURED_MAP_SMALL_ROLL) <
                    STRUCTURED_MAP_SMALL_ROLL_LIMIT) {
                    build_small_map_feature(
                        column * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_SMALL_FEATURE_OFFSET,
                        row * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_SMALL_FEATURE_OFFSET);
                    if (random_below(STRUCTURED_MAP_SMALL_ROLL) <
                        STRUCTURED_MAP_ADJACENT_SMALL_LIMIT)
                        build_small_map_feature(
                            (column + 1) * STRUCTURED_MAP_BLOCK_SPACING +
                                STRUCTURED_MAP_SMALL_FEATURE_OFFSET,
                            row * STRUCTURED_MAP_BLOCK_SPACING +
                                STRUCTURED_MAP_SMALL_FEATURE_OFFSET);
                }
                ++column;
            } else {
                if (random_below(STRUCTURED_MAP_SQUARE_ROLL) <
                    STRUCTURED_MAP_SQUARE_ROLL_LIMIT)
                    build_square_map_feature(
                        column * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_BUILDING_CENTER_OFFSET,
                        row * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_BUILDING_CENTER_OFFSET);
                if (random_below(STRUCTURED_MAP_SMALL_ROLL) <
                    STRUCTURED_MAP_SMALL_ROLL_LIMIT)
                    build_small_map_feature(
                        column * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_SMALL_FEATURE_OFFSET,
                        row * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_SMALL_FEATURE_OFFSET);
            }
        }
    }
    normalize_map_state_six();
    return 0;
}
