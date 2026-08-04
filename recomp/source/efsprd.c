#include "gstate.h"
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

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define spread_definitions ((struct spread_definition near *)QMAJIK_TYPE_BYTES)
#else
struct spread_definition spread_definitions[1];
#endif

#define spread_map \
    (*(spread_row far * near *)(QMAJIK_GAME_DATA_BASE + 315U))
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define clamp_spread_row clamp_map_row
#define clamp_spread_column clamp_map_column
#define trace_spread_edge mark_line_path
#else
extern int clamp_spread_row(int row);
extern int clamp_spread_column(int column);
extern void trace_spread_edge(int source_row, int source_column, int row,
                              int column, int blocked);
#endif
extern int update_cell_record_amount();

int spread_map_effect(source, row, column)
struct spread_source far *source;
int row;
int column;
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
                    update_cell_record_amount(test_row, column - distance,
                                              effect_kind, source->amount,
                                              polarity);
                    spread_map[test_row][column - distance].flags &= 0xfd;
                }
                if (column + distance <= maximum_column &&
                    (spread_map[test_row][column + distance].flags & 2) != 0) {
                    update_cell_record_amount(test_row, column + distance,
                                              effect_kind, source->amount,
                                              polarity);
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
                    update_cell_record_amount(row - distance, test_column,
                                              effect_kind, source->amount,
                                              polarity);
                    spread_map[row - distance][test_column].flags &= 0xfd;
                }
                if (row + distance <= maximum_row &&
                    (spread_map[row + distance][test_column].flags & 2) != 0) {
                    update_cell_record_amount(row + distance, test_column,
                                              effect_kind, source->amount,
                                              polarity);
                    spread_map[row + distance][test_column].flags &= 0xfd;
                }
            }
        }
    }
    return 0;
}
