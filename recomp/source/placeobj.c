/* Map-object placement and random-position search recovered from MAJIK.EXE. */

struct object_node {
    struct object_node far *next;
    char unused_04[9];
    unsigned char row;
    unsigned char column;
    char unused_0f[5];
    void far *effects;
};

struct map_cell {
    int object_index;
    char unused_02[4];
    int kind;
};

typedef struct map_cell map_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
};

extern struct shared_map_state_record shared_map_state;
struct object_node far * far *place_object_table;
extern int random_below(int limit);
extern int position_is_valid(int row, int column);
extern void far *find_record(void far *records, int kind);
extern void add_object_to_cell(int row, int column,
                               struct object_node far *object);

int place_map_object(int row, int column,
                     struct object_node far *object)
{
    int selected_row;
    int selected_column;
    struct object_node far *cursor;
    register int occupied;

    if (object != 0) {
        if (row != 0 && column != 0) {
            selected_row = row;
            selected_column = column;
        } else {
            do {
                do {
                    do {
                        selected_row = random_below(99);
                        selected_column = random_below(49);
                        occupied = 0;
                    } while (position_is_valid(selected_row,
                                               selected_column) == 0);
                } while (shared_map_state
                             .map_cells[selected_row][selected_column]
                             .kind != 2);

                if ((cursor = place_object_table[
                         shared_map_state
                             .map_cells[selected_row][selected_column]
                             .object_index]) != 0) {
                    while (cursor != 0) {
                        if (find_record(cursor->effects, 0x45c) != 0)
                            occupied = 1;
                        cursor = cursor->next;
                    }
                }
            } while (occupied);
        }

        object->row = selected_row;
        object->column = selected_column;
        add_object_to_cell(selected_row, selected_column, object);
    }
    return 0;
}
