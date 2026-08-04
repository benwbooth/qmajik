#include "gstate.h"
/* Definition-dispatched actor action application recovered from MAJIK.EXE. */

struct apply_stats {
    char unused_00[9];
    unsigned char value;
};

struct apply_actor {
    char unused_00[0x14];
    struct apply_stats far *stats;
    char unused_18[0x0c];
    int accumulated_action;
    char unused_26[2];
    unsigned char level_value;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct apply_action {
    char unused_00[8];
    unsigned int definition;
};

struct apply_definition {
    char unused_00[4];
    unsigned char glyph;
    char unused_05[10];
    int object_handler;
    int actor_handler;
    int position_handler;
    char unused_15[12];
};

struct apply_cell {
    unsigned int object_group;
    unsigned int actor_group;
    char unused_04[4];
};

typedef struct apply_cell apply_row[50];

struct apply_shared_state {
    char unused_0000[0x108];
    apply_row far *map;
    char unused_010c[0x37];
    struct apply_actor far *focus_actor;
};

typedef int (far *apply_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define apply_definitions ((struct apply_definition near *)QMAJIK_TYPE_BYTES)
#define apply_handlers ((apply_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct apply_definition apply_definitions[177];
apply_handler apply_handlers[1];
#endif

extern struct apply_shared_state apply_shared;
extern unsigned long far *apply_object_groups;
extern unsigned long far *apply_actor_groups;
extern unsigned char actor_detach_error;
#define apply_shared \
    (*(struct apply_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define apply_object_groups \
    (*(unsigned long far * near *)&actor_detach_error)
#define apply_actor_groups \
    (*(unsigned long far * near *)(&actor_detach_error + 4U))
extern int resolve_record_position();
extern int write_message_line(char far *message);
extern int total_actor_effect();
extern int walk_visible_coordinate_line();
extern int actor_minimum_value();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#define unavailable_apply_message ((char near *)9713)
#else
static char unavailable_apply_message[] = "action unavailable";
#endif

int apply_actor_action(struct apply_actor far *actor,
                       struct apply_action far *action)
{
    unsigned long object_record;
    unsigned long actor_record;
    int destination_row;
    int destination_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int actor_value;
    int power;
    int row;
    int column;
    int glyph;
    int result;
    register unsigned int definition;
    register int actor_row;

    row = 0;
    column = 0;
    row_address = &row;
    column_address = &column;
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (apply_shared.focus_actor == actor)
            write_message_line(unavailable_apply_message);
        return 0;
    }

    actor_value = total_actor_effect(actor, 0x41b,
                                     actor->stats->value);
    power = actor_value * 10 + actor->level_value * 5;
    power = power < 10 ? 10 : power;
    glyph = apply_definitions[action->definition & 0x7fff].glyph;
    definition = action->definition & 0x7fff;
    actor_row = actor->row;
    destination_row = *row_address;
    actor_column = actor->column;
    destination_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (apply_shared.focus_actor != actor) {
        if (walk_visible_coordinate_line(row_address, column_address,
                                         destination_row, destination_column,
                                         power, glyph, 0) == 0)
            return 0;
    }
    else {
        walk_visible_coordinate_line(row_address, column_address,
                                     destination_row, destination_column,
                                     power, glyph, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    result = 0;
    if (apply_definitions[definition].actor_handler != 0) {
        if ((actor_record = apply_actor_groups[
                 apply_shared.map[actor_row][actor_column].actor_group]) != 0)
            result = apply_handlers[
                apply_definitions[definition].actor_handler](
                    actor_record, action);
    }
    if (apply_definitions[definition].object_handler != 0) {
        if ((object_record = apply_object_groups[
                 apply_shared.map[actor_row][actor_column].object_group]) != 0)
            result = apply_handlers[
                apply_definitions[definition].object_handler](
                    object_record, action);
    }
    if (apply_definitions[definition].position_handler != 0)
        result = apply_handlers[
            apply_definitions[definition].position_handler](
                action, actor_row, actor_column);

    if ((actor->flags & 0x80) == 0 &&
        apply_shared.focus_actor != actor) {
        actor->accumulated_action += actor_minimum_value(actor);
        return 1;
    }
    return result;
}
