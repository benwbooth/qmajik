/* Definition-scaled map-effect spreading recovered from MAJIK.EXE. */

struct spread_source {
    char unused_00[8];
    int definition;
    char unused_0a[8];
    int amount;
};

struct spread_definition {
    char unused_00[3];
    unsigned char divisor;
    char unused_04[5];
    unsigned int flags;
    char unused_0b[10];
    int effect_kind;
    char unused_17[10];
};

struct spread_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct spread_cell spread_row[50];

struct spread_definition spread_definitions[1];

extern spread_row far * far spread_map;
extern int clamp_spread_row(int row);
extern int clamp_spread_column(int column);
extern void trace_spread_edge(int source_row, int source_column, int row,
                              int column, int blocked);
extern void apply_spread_effect(int row, int column, int effect_kind,
                                int amount, int polarity);

int spread_map_effect(struct spread_source far *source,
                      int row, int column)
{
    int radius;
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int effect_kind;
    int blocked;
    int definition;
    int polarity;
    int test_column;
    register int distance;
    register int test_row;

    radius = source->amount /
             spread_definitions[source->definition & 0x7fff].divisor + 1;
    effect_kind =
        spread_definitions[source->definition & 0x7fff].effect_kind;
    definition = source->definition & 0x7fff;
    if (radius > 4 && (source->definition & 0x7fff) > 5)
        radius = 5;

    if ((spread_definitions[definition].flags & 0x80) != 0)
        polarity = 1;
    else
        polarity = -1;

    minimum_row = row - radius;
    minimum_row = clamp_spread_row(minimum_row);
    maximum_row = row + radius;
    maximum_row = clamp_spread_row(maximum_row);
    minimum_column = column - radius;
    minimum_column = clamp_spread_column(minimum_column);
    maximum_column = column + radius;
    maximum_column = clamp_spread_column(maximum_column);
    if ((spread_definitions[source->definition & 0x7fff].flags & 0x10) == 0)
        blocked = 0;
    else
        blocked = 1;

    for (test_row = minimum_row; test_row <= maximum_row; ++test_row) {
        trace_spread_edge(row, column, test_row, minimum_column, blocked);
        trace_spread_edge(row, column, test_row, maximum_column, blocked);
    }
    for (test_column = minimum_column;
         test_column <= maximum_column; ++test_column) {
        trace_spread_edge(row, column, minimum_row, test_column, blocked);
        trace_spread_edge(row, column, maximum_row, test_column, blocked);
    }

    for (distance = 0; distance <= radius; ++distance) {
        for (test_row = row - distance;
             test_row <= row + distance; ++test_row) {
            if (test_row >= minimum_row && test_row <= maximum_row) {
                if (column - distance >= minimum_column &&
                    (spread_map[test_row][column - distance].flags & 2) != 0) {
                    apply_spread_effect(test_row, column - distance,
                                        effect_kind, source->amount, polarity);
                    spread_map[test_row][column - distance].flags &= 0xfd;
                }
                if (column + distance <= maximum_column &&
                    (spread_map[test_row][column + distance].flags & 2) != 0) {
                    apply_spread_effect(test_row, column + distance,
                                        effect_kind, source->amount, polarity);
                    spread_map[test_row][column + distance].flags &= 0xfd;
                }
            }
        }

        for (test_column = column - distance;
             test_column <= column + distance; ++test_column) {
            if (test_column >= minimum_column &&
                test_column <= maximum_column) {
                if (row - distance >= minimum_row &&
                    (spread_map[row - distance][test_column].flags & 2) != 0) {
                    apply_spread_effect(row - distance, test_column,
                                        effect_kind, source->amount, polarity);
                    spread_map[row - distance][test_column].flags &= 0xfd;
                }
                if (row + distance <= maximum_row &&
                    (spread_map[row + distance][test_column].flags & 2) != 0) {
                    apply_spread_effect(row + distance, test_column,
                                        effect_kind, source->amount, polarity);
                    spread_map[row + distance][test_column].flags &= 0xfd;
                }
            }
        }
    }
    return 0;
}
