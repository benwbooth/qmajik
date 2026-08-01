/* Whole-map object-table cleanup pass recovered from MAJIK.EXE. */

struct map_cell {
    int first_index;
    int second_index;
    int third_index;
    char unused_06[2];
};

typedef struct map_cell map_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
};

extern struct shared_map_state_record shared_map_state;
extern void far * far *first_object_table;
extern void far * far *second_object_table;
extern void far * far *third_object_table;
extern void clear_cell_state(int row, int column, int kind, int value);
extern void release_first_cell_objects(int row, int column);
extern void release_second_cell_objects(int row, int column);
extern void release_third_cell_objects(int row, int column);
extern void finish_map_cleanup(void);

int release_all_map_objects(void)
{
    register int row;
    register int column;

    for (row = 0; row < 100; ++row) {
        for (column = 0; column < 50; ++column) {
            clear_cell_state(row, column, 3, 0);
            if (first_object_table[
                    shared_map_state.map_cells[row][column].first_index] != 0)
                release_first_cell_objects(row, column);
            if (second_object_table[
                    shared_map_state.map_cells[row][column].third_index] != 0)
                release_second_cell_objects(row, column);
            if (third_object_table[
                    shared_map_state.map_cells[row][column].second_index] != 0)
                release_third_cell_objects(row, column);
        }
    }
    finish_map_cleanup();
    return 0;
}
