#include "gstate.h"
/* Actor item-throwing and inventory detachment recovered from MAJIK.EXE. */

struct thrown_record {
    struct thrown_record far *next;
    char unused_04[0x0e];
    int amount;
};

struct thrown_item {
    struct thrown_item far *next;
    struct thrown_item far *previous;
    char unused_08[5];
    unsigned char row;
    unsigned char column;
    char unused_0f[3];
    unsigned char type;
    unsigned char group;
    struct thrown_record far *records;
};

struct thrown_slots {
    struct thrown_item far *primary;
    struct thrown_item far *secondary;
};

struct throwing_actor {
    char unused_00[0x10];
    struct throwing_actor far *target;
    char unused_14[4];
    struct thrown_item far *loose_items;
    struct thrown_slots far *slots;
    char unused_20[4];
    int accumulated_action;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct thrown_definition {
    char unused_00[5];
    void far *class_marker;
    char unused_09[2];
};

struct throwing_shared_state {
    char unused_0000[0x143];
    struct throwing_actor far *player_actor;
};

extern unsigned char nd003a;
extern char far shared_message_buffer[];
#define throwing_player_actor \
    (*(struct throwing_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define thrown_definition_groups \
    ((struct thrown_definition far * far *) \
         (&nd003a + 16765U))
#define thrown_class_marker (*(char far *)(&nd003a + 7206U))
#define throwing_message_buffer shared_message_buffer

extern int __abs__(int value);
extern int write_message_line(char far *message);
extern char far *describe_related_owner(void far *actor);
extern int visit_chained_owner_actions(void far *owner, int kind);
extern int actor_minimum_value(void far *actor);
extern void far *find_record_by_key_8(void far *records, int kind);
extern int unlink_actor_node(void far *actor, void far *item);
extern void far *clone_object_record(void far *object);
extern void unlink_node(struct thrown_record far *record);
extern int recycle_node_chain(void far *record);
extern int path_reaches_coordinate(void far *actor, int row, int column);
extern int sprintf(char far *destination, char far *format, ...);
extern char far *format_item_display_name(void far *item);
extern int strcat(char far *destination, char far *source);
extern int create_effect406(void far *actor, void far *source, int row, int column);

#ifdef QMAJIK_NATIVE_DATA_C172
#define missing_throw_item_message ((char near *)&nd006 + 2483)
#define throwing_message_format ((char near *)&nd006 + 2487)
#else
static char missing_throw_item_message[] = "mt1";
static char throwing_message_format[] = "the %s throws a";
#endif

int throw_actor_item(struct throwing_actor far *actor)
{
    struct thrown_record far *record;
    struct thrown_item far *item;
    struct thrown_item far *result;
    char far *name;

    if (__abs__((int)actor->row - actor->target->row) > 10 ||
        __abs__((int)actor->column - actor->target->column) > 10)
        return 0;

    if (actor->slots == 0) {
        write_message_line(missing_throw_item_message);
        write_message_line(describe_related_owner(actor));
        return 0;
    }

    item = actor->slots->primary;
    if (item == 0)
        return 0;
    if (thrown_definition_groups[item->group][item->type].class_marker !=
        &thrown_class_marker) {
        item = actor->slots->secondary;
        if (item == 0)
            return 0;
        if (thrown_definition_groups[item->group][item->type].class_marker !=
            &thrown_class_marker) {
            item = actor->loose_items;
            while (item != 0) {
                if (thrown_definition_groups[item->group][item->type]
                        .class_marker == &thrown_class_marker)
                    break;
                item = item->next;
            }
        }
    }
    if (item == 0)
        return 0;

    if ((actor->slots->primary == item &&
         visit_chained_owner_actions(actor->slots->primary, 0x3eb) != 0) ||
        (actor->slots->secondary == item &&
         actor->slots->primary != item &&
         visit_chained_owner_actions(actor->slots->secondary, 0x3eb) != 0)) {
        actor->accumulated_action += actor_minimum_value(actor);
        return 1;
    }

    record = find_record_by_key_8(item->records, 10);
    if (record == 0 || record->amount == 1) {
        if (actor->slots->primary != item &&
            actor->slots->secondary != item)
            unlink_actor_node(actor, item);

        if (actor->slots->primary == item) {
            actor->slots->primary = 0;
            if (actor->slots->secondary == item)
                actor->slots->secondary = 0;
        }
        if (actor->slots->secondary == item)
            actor->slots->secondary = 0;

        item->row = actor->row;
        item->column = actor->column;
        result = item;
    } else {
        --record->amount;
        result = clone_object_record(item);
        result->row = actor->row;
        result->column = actor->column;
        record = find_record_by_key_8(result->records, 10);
        if (result->records == record)
            result->records = record->next;
        unlink_node(record);
        recycle_node_chain(record);
    }

    if (path_reaches_coordinate(throwing_player_actor,
                                  actor->row, actor->column) != 0) {
        sprintf(throwing_message_buffer,
                                throwing_message_format,
                                describe_related_owner(actor));
        name = format_item_display_name(result);
        strcat(throwing_message_buffer, name);
        write_message_line(throwing_message_buffer);
    }

    create_effect406(actor, result, actor->target->row,
                      actor->target->column);
    actor->accumulated_action += actor_minimum_value(actor) / 2 + 1;
    return 1;
}

#undef throwing_message_buffer
#undef thrown_class_marker
#undef thrown_definition_groups
#undef throwing_player_actor
