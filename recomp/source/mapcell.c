/* Map-cell object removal and state updates recovered from MAJIK.EXE. */

struct map_object_cell {
    int object_index;
    int middle_index;
    int link_index;
    int state;
};

struct map_object_row {
    struct map_object_cell cells[50];
};

struct object_slot {
    void far *object;
};

extern struct map_object_row far *map_object_grid;
struct object_slot far *object_slots;
struct object_slot far *middle_slots;
struct object_slot far *link_slots;

int remove_cell_object(int row, int column);
extern void release_cell_object(void far *object);

int mark_cell_six(int row, int column)
{
    if (object_slots[map_object_grid[row].cells[column].object_index].object != 0)
        remove_cell_object(row, column);
    if (map_object_grid[row].cells[column].state != 2)
        map_object_grid[row].cells[column].state = 6;
    return 0;
}

int set_cell_kind(int row, int column, int state)
{
    if (object_slots[map_object_grid[row].cells[column].object_index].object != 0)
        remove_cell_object(row, column);
    map_object_grid[row].cells[column].state = state;
    return 0;
}

int remove_cell_object(int row, int column)
{
    if (map_object_grid[row].cells[column].object_index != 0) {
        release_cell_object(
            object_slots[map_object_grid[row].cells[column].object_index].object);
        object_slots[map_object_grid[row].cells[column].object_index].object = 0;
        map_object_grid[row].cells[column].object_index = 0;
    }
    return 0;
}

extern void recycle_cell_link(void far *link);

int remove_map_cell_link(int row, int column)
{
    if (map_object_grid[row].cells[column].link_index != 0) {
        recycle_cell_link(
            link_slots[map_object_grid[row].cells[column].link_index].object);
        link_slots[map_object_grid[row].cells[column].link_index].object = 0;
        map_object_grid[row].cells[column].link_index = 0;
    }
    return 0;
}
