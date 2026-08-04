/* Structured layout: a lattice of walled buildings, recovered from MAJIK.EXE. */

extern int build_map_border(void);
extern int normalize_map_state_six(void);
extern int random_below(int limit);
extern int build_square_map_feature(int row, int column);
extern int build_large_map_feature(int row, int column);
extern int build_small_map_feature(int row, int column);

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

    build_map_border();
    for (row = 0; row < 4; ++row) {
        for (column = 0; column < 9; ++column) {
            if (random_below(10) < 6 && column <= 7) {
                build_large_map_feature(column * 10 + 5,
                                        row * 10 + 5);
                if (random_below(20) < 8) {
                    build_small_map_feature(column * 10 + 7,
                                            row * 10 + 7);
                    if (random_below(20) < 13)
                        build_small_map_feature((column + 1) * 10 + 7,
                                                row * 10 + 7);
                }
                ++column;
            } else {
                if (random_below(20) < 16)
                    build_square_map_feature(column * 10 + 5,
                                             row * 10 + 5);
                if (random_below(20) < 8)
                    build_small_map_feature(column * 10 + 7,
                                            row * 10 + 7);
            }
        }
    }
    normalize_map_state_six();
    return 0;
}
