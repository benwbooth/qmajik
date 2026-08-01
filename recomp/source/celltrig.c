/* Triggered map-cell transition recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00;
};

struct map_cell {
    char unused_00[6];
    int kind;
};

typedef struct map_cell map_row[50];

struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

typedef struct display_cell display_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
    char unused_010c[0x29];
    struct actor_record far *focus;
    char unused_0139[2];
    display_row far *display_cells;
    char unused_013f[4];
    struct actor_record far *current_actor;
};

extern struct shared_map_state_record shared_map_state;
extern int random_below(int limit);
extern void far *create_cell_trigger_record(int first, int second,
                                            int third, int fourth,
                                            int fifth, int sixth);
extern void add_trigger_record_to_cell(int row, int column,
                                       void far *record);
extern int can_see_position(struct actor_record far *viewer,
                            int row, int column);
extern void display_message(char far *message);

char cell_transition_message[] = "the passage opens";

int trigger_cell_transition(int unused_first, int unused_second,
                            int row, int column)
{
    void far *record;

    (void)unused_first;
    (void)unused_second;
    if (shared_map_state.map_cells[row][column].kind == 3) {
        shared_map_state.map_cells[row][column].kind = 2;
        if (random_below(10) < 4) {
            record = create_cell_trigger_record(9, 9, -1, 1, -1, -1);
            add_trigger_record_to_cell(row, column, record);
        }
        shared_map_state.display_cells[row][column].flags |= 1;
        if (shared_map_state.focus == shared_map_state.current_actor &&
            can_see_position(shared_map_state.focus, row, column) != 0)
            display_message(cell_transition_message);
    }
    return 0;
}
