/* Seven-record randomized placement recovered from MAJIK.EXE. */

struct spawned_record {
    char unused_0000[0x10];
    unsigned int flags;
};

struct spawn_shared_state {
    char unused_0000[0x120];
    int level;
};

extern struct spawn_shared_state far shared_spawn_state;
extern int position_is_open(int row, int column);
extern void fatal_error(char far *message);
extern int initialize_spawn_position(int row, int column, int mode);
extern void prepare_spawn_position(int row, int column);
extern int random_below(int upper);
extern struct spawned_record far *create_spawn_record(
    int kind, int variant, int first_limit, int level,
    int second_limit, int third_limit);
extern void place_spawn_record(int row, int column,
                               struct spawned_record far *record);

char invalid_spawn_position[] = "invalid spawn position";

int spawn_seven_records(int row, int column)
{
    int index;
    int candidate_row;
    int candidate_column;
    struct spawned_record far *record;
    register int kind;
    register int variant;

    if (position_is_open(row, column) == 0)
        fatal_error(invalid_spawn_position);
    index = initialize_spawn_position(row, column, 0);
    prepare_spawn_position(row, column);

    kind = random_below(7);
    variant = -1;
    if (kind < 2)
        kind = 6;
    else if (kind < 3)
        kind = 5;
    else if (kind < 4)
        kind = 1;
    else if (kind < 5 || kind < 6) {
        kind = 1;
        variant = 14;
    } else if (kind < 7) {
        kind = 1;
        variant = 0;
    } else if (kind < 8) {
        kind = 1;
        variant = 8;
    }

    for (index = 0; index < 7; ++index) {
        record = create_spawn_record(kind, variant, -1,
                                     shared_spawn_state.level, -1, -1);
        if (record != 0) {
            record->flags |= 4;
            candidate_row = (4 - random_below(8)) + row;
            candidate_column = (column + 3) - random_below(6);
            while (position_is_open(candidate_row,
                                    candidate_column) == 0) {
                candidate_row = (4 - random_below(8)) + row;
                candidate_column = (3 - random_below(6)) + column;
            }
            place_spawn_record(candidate_row, candidate_column, record);
        }
    }
    return 0;
}
