/* Empty-cell item creation and occupant notification recovered from MAJIK.EXE. */

struct cellmake_cell {
    unsigned int item_group;
    unsigned int actor_group;
    char unused_04[4];
};

typedef struct cellmake_cell cellmake_row[50];

struct cellmake_map_state {
    char unused_0000[0x108];
    cellmake_row far *cells;
    char unused_010c[0x27];
    void far *focus_actor;
    char unused_0139[0x0a];
    void far *current_actor;
};

struct cellmake_source {
    char unused_00[0x12];
    int amount;
};

struct cellmake_item {
    struct cellmake_item far *next;
    char unused_04[0x10];
    void far *records;
};

extern struct cellmake_map_state shared_cellmake_state;
extern struct cellmake_item far * far *cellmake_item_groups;
extern void far * far *cellmake_actor_groups;
extern void far *find_cellmake_record(void far *records, int kind);
extern struct cellmake_item far *create_cellmake_item(
    int kind, int zero, int one, int amount, int negative_one,
    int appearance);
extern void place_cellmake_item(int row, int column,
                                struct cellmake_item far *item);
extern void notify_cellmake_actor(void far *records, int action,
                                  void far *actor);

int create_item_in_empty_cell(struct cellmake_source far *source,
                              int row, int column)
{
    struct cellmake_item far *item;
    void far *actor;

    item = cellmake_item_groups[
        shared_cellmake_state.cells[row][column].item_group];
    while (item != 0) {
        if (find_cellmake_record(item->records, 0x93) != 0)
            return 0;
        item = item->next;
    }

    if (shared_cellmake_state.focus_actor ==
        shared_cellmake_state.current_actor) {
        item = create_cellmake_item(8, 0, 1, source->amount, -1, 0x18);
    } else {
        item = create_cellmake_item(8, 0, 1, source->amount, -1, 0x15);
    }
    place_cellmake_item(row, column, item);

    actor = cellmake_actor_groups[
        shared_cellmake_state.cells[row][column].actor_group];
    if (actor != 0 && shared_cellmake_state.current_actor == actor)
        notify_cellmake_actor(item->records, 0x45e, actor);
    if (actor != 0)
        notify_cellmake_actor(item->records, 0x3f1, actor);
    return 1;
}
