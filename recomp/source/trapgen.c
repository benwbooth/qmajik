/* Level-scaled map trap generation recovered from MAJIK.EXE. */

struct trap_cell {
    char unused_00[4];
    unsigned int record_group;
    int kind;
};

typedef struct trap_cell trap_row[50];

struct trap_world_state {
    char unused_0000[0x108];
    trap_row far *cells;
    char unused_010c[0x14];
    int level;
};

struct trap_record {
    char unused_00[0x12];
    int strength;
};

extern struct trap_world_state trap_world;
extern struct trap_record far * far *trap_record_groups;
extern int random_below(int limit);
extern int trap_position_is_valid(int row, int column);
extern struct trap_record far *find_trap_record(
    struct trap_record far *record, int kind);
extern struct trap_record far *allocate_trap_record(
    int kind, int first, int second, int third, int fourth);
extern void place_trap_record(int row, int column,
                              struct trap_record far *record);

int generate_level_traps(void)
{
    int base_row;
    int base_column;
    int outer_index;
    int inner_index;
    struct trap_record far *record;
    register int row;
    register int column;

    for (outer_index = 0;
         outer_index < trap_world.level / 20 + 1;
         outer_index++) {
        base_row = 0;
        base_column = 0;
        while (trap_world.cells[base_row][base_column].kind != 6) {
            base_row = random_below(96) + 2;
            base_column = random_below(46) + 2;
        }
        for (inner_index = 0;
             inner_index < (trap_world.level / 20 + 1) * 3;
             inner_index++) {
            row = 0;
            column = row;
            while (trap_world.cells[row][column].kind != 6 ||
                   trap_position_is_valid(row, column) == 0) {
                row = trap_world.level / 20 + base_row + 1 -
                      random_below((trap_world.level / 20 + 1) * 2);
                column = trap_world.level / 20 + base_column + 1 -
                         random_below((trap_world.level / 20 + 1) * 2);
            }
            if ((record = find_trap_record(
                     trap_record_groups[
                         trap_world.cells[row][column].record_group],
                     0x25)) == 0) {
                record = allocate_trap_record(0x25, 0, 0, 0, 0);
                place_trap_record(row, column, record);
            }
            record->strength -= (trap_world.level / 10) * 120;
        }
    }
    return 0;
}
