#include "gstate.h"
/* Map entity-chain creation recovered from MAJIK.EXE. */

struct map_cell {
    char unused_00[2];
    int middle_index;
    char unused_04[4];
};

typedef struct map_cell map_row[50];

struct entity_node {
    struct entity_node far *next;
    struct entity_node far *previous;
    char unused_08[0x1c];
    int value;
};

struct object_slot {
    struct entity_node far *object;
};

struct entity_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
    char unused_010c[0x12];
    int current_turn;
    int current_level;
    char unused_0122[0x19];
    void far *display_cells;
    struct entity_node far *entity_head;
};

extern unsigned char actor_detach_error;
#define entity_state \
    (*(struct entity_state_record far *)QMAJIK_GAME_DATA_BASE)
#define middle_slots \
    (*(struct object_slot far * far *)(&actor_detach_error + 4U))
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern struct entity_node far *allocate_entity(int type, int first,
                                               int second, int limit);
#endif
extern int select_record_mode();
extern int place_cell_payload();

int create_chained_cell_entity(int row, int column)
{
    struct entity_node far *entity;
    struct entity_node far *cursor;

    if (middle_slots[
            entity_state.map_cells[row][column].middle_index].object == 0) {
        entity = allocate_entity(0x16, -1, -1, -1);
        if (entity != 0) {
            select_record_mode(entity, 1);
            entity->value = entity_state.current_turn + 10;
            cursor = entity;
            while (cursor->next != 0)
                cursor = cursor->next;
            cursor->next = entity_state.entity_head;
            if (entity_state.entity_head != 0)
                cursor->next->previous = cursor;
            entity_state.entity_head = entity;
            place_cell_payload(row, column, entity);
        }
    }
    return 0;
}

int create_level_cell_entity(int row, int column)
{
    struct entity_node far *entity;
    register int limit;

    limit = 0;
    if (entity_state.current_level > 1) {
        limit = entity_state.current_level + 10;
        limit = limit > 30 ? 30 : limit;
    } else {
        limit = 10;
    }
    entity = allocate_entity(0, 0x11, 0, limit);
    if (entity != 0) {
        select_record_mode(entity, 1);
        entity->value = entity_state.current_turn + 10;
        place_cell_payload(row, column, entity);
        entity->next = entity_state.entity_head;
        if (entity_state.entity_head != 0)
            entity->next->previous = entity;
        entity_state.entity_head = entity;
    }
    return 0;
}
