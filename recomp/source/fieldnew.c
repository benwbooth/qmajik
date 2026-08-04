#include "gstate.h"
/* Map-field creation and fire replacement recovered from MAJIK.EXE. */

struct generated_field {
    struct generated_field far *next;
    char unused_04[8];
    unsigned int flags;
    char unused_0e[6];
    struct generated_field far *effects;
};

struct field_source {
    char unused_00[0x12];
    int strength;
};

struct field_cell {
    unsigned int record_group;
    unsigned int terrain_group;
    char unused_04[2];
    int kind;
};

typedef struct field_cell field_row[50];

struct field_world_state {
    char unused_0000[0x108];
    field_row far *cells;
    char unused_010c[0x37];
    void far *focus_actor;
};

struct field_terrain {
    char unused_00;
};

#define field_world \
    (*(struct field_world_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
#define field_record_groups \
    (*(struct generated_field far * far * far *)&actor_detach_error)
#define field_terrain_groups \
    (*(struct field_terrain far * far * far *)(&actor_detach_error + 4U))
extern void far *find_record_by_key_8();
extern int random_below();
extern int detach_and_free_object_run();
extern int path_reaches_coordinate();
extern int write_message_line();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern struct generated_field far *allocate_generated_field(
    int kind, int first, int second, int third, int fourth);
extern void link_generated_fields(struct generated_field far *first,
                                  struct generated_field far *second);
#endif
extern void add_node_chain_to_cell();
extern void apply_escalating_wound();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char fire_extinguished_message[] = "the fire is extinguished";
#endif

int create_map_field(struct field_source far *source,
                     register int row, register int column)
{
    struct generated_field far *first;
    struct generated_field far *second;
    struct generated_field far *third;
    struct field_terrain far *terrain;
    struct generated_field far *cursor;

    if (field_world.cells[row][column].kind == 2) {
        if ((cursor = field_record_groups[
                 field_world.cells[row][column].record_group]) != 0) {
            while (cursor != 0) {
                if ((first = find_record_by_key_8(
                         cursor->effects, 0x8012)) != 0 &&
                    random_below(100) < source->strength * 3) {
                    detach_and_free_object_run(cursor, first);
                    if (path_reaches_coordinate(
                            field_world.focus_actor, row, column) != 0)
                        write_message_line(fire_extinguished_message);
                }
                cursor = cursor->next;
            }
        }

        first = allocate_generated_field(
            0x429, 0, source->strength, 0x3f1, 0x11);
        first->flags |= 1;
        second = allocate_generated_field(
            0x47, 0, (row << 8) | column, 0, 0);
        link_generated_fields(first, second);
        second->flags |= 1;
        third = allocate_generated_field(0x48, 0, 0xa7, 0x413, 0);
        link_generated_fields(second, third);
        add_node_chain_to_cell(row, column, first);

        if ((terrain = field_terrain_groups[
                 field_world.cells[row][column].terrain_group]) != 0)
            apply_escalating_wound(terrain, first);
    }
    return 0;
}
