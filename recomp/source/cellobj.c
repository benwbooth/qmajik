/* Cell-indexed object update recovered from MAJIK.EXE. */

struct map_cell {
    char unused_00[2];
    int object_index;
    char unused_04[4];
};

typedef struct map_cell map_row[50];

struct shared_map_state {
    char unused_0000[0x108];
    map_row far *cells;
};

extern struct shared_map_state shared_map_state;
extern void prepare_cell_object(void far *object);
extern void update_cell_object(void far *object);
extern void finish_cell_object(void far *object);

static void far * far *object_table;

int update_cell_object_at(int row, int column)
{
    void far *object;

    if (shared_map_state.cells[row][column].object_index != 0) {
        object = object_table[
            shared_map_state.cells[row][column].object_index];
        prepare_cell_object(object);
        update_cell_object(object);
        finish_cell_object(object);
    }
    return 0;
}
