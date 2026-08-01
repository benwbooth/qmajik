/* Actor-cell linked-object scan recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
    char unused_2d[3];
    unsigned char flags;
};

struct map_cell {
    int object_index;
    char unused_02[6];
};

typedef struct map_cell map_row[50];

struct object_node {
    struct object_node far *next;
    char unused_04[0x10];
    void far *effects;
};

struct object_slot {
    struct object_node far *object;
};

struct map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
};

extern struct map_state_record map_state;
extern struct object_slot far *object_slots;
extern void far *find_record(void far *records, int kind);
extern void handle_cell_kind_82(struct actor_record far *actor,
                                int first, int second);
extern void handle_cell_kind_93(struct actor_record far *actor,
                                int first, int second);

int scan_actor_cell_objects(struct actor_record far *actor)
{
    struct object_node far *node;

    node = object_slots[
        map_state.map_cells[actor->row][actor->column].object_index].object;
    while (node != 0) {
        if (find_record(node->effects, 0x82) != 0) {
            handle_cell_kind_82(actor, 0, 0);
            return 0;
        }
        if (find_record(node->effects, 0x93) != 0) {
            handle_cell_kind_93(actor, 0, 0);
            return 0;
        }
        node = node->next;
    }
    actor->flags &= 0xbf;
    return 1;
}
