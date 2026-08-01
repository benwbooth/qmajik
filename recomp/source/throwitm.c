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

extern struct throwing_shared_state throwing_shared;
extern struct thrown_definition far * far thrown_definition_groups[];
extern char far thrown_class_marker;
extern char far throwing_message_buffer[];

extern int __abs__(int value);
extern void show_throwing_message(char far *message);
extern char far *throwing_actor_name(struct throwing_actor far *actor);
extern int thrown_item_has_property(struct thrown_item far *item,
                                    int property);
extern int throwing_action_cost(struct throwing_actor far *actor);
extern struct thrown_record far *find_thrown_record(
    struct thrown_record far *records, int kind);
extern void detach_thrown_item(struct throwing_actor far *actor,
                               struct thrown_item far *item);
extern struct thrown_item far *clone_thrown_item(
    struct thrown_item far *item);
extern void unlink_thrown_record(struct thrown_record far *record);
extern void release_thrown_record(struct thrown_record far *record);
extern int throwing_position_visible(struct throwing_actor far *actor,
                                     int row, int column);
extern void format_throwing_message(char far *destination,
                                    char far *format, ...);
extern char far *thrown_item_name(struct thrown_item far *item);
extern void append_throwing_message(char far *destination,
                                    char far *source);
extern void place_thrown_item(struct throwing_actor far *actor,
                              struct thrown_item far *item,
                              int row, int column);

static char missing_throw_item_message[] = "mt1";
static char throwing_message_format[] = "the %s throws a";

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
        show_throwing_message(missing_throw_item_message);
        show_throwing_message(throwing_actor_name(actor));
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
         thrown_item_has_property(actor->slots->primary, 0x3eb) != 0) ||
        (actor->slots->secondary == item &&
         actor->slots->primary != item &&
         thrown_item_has_property(actor->slots->secondary, 0x3eb) != 0)) {
        actor->accumulated_action += throwing_action_cost(actor);
        return 1;
    }

    record = find_thrown_record(item->records, 10);
    if (record == 0 || record->amount == 1) {
        if (actor->slots->primary != item &&
            actor->slots->secondary != item)
            detach_thrown_item(actor, item);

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
        result = clone_thrown_item(item);
        result->row = actor->row;
        result->column = actor->column;
        record = find_thrown_record(result->records, 10);
        if (result->records == record)
            result->records = record->next;
        unlink_thrown_record(record);
        release_thrown_record(record);
    }

    if (throwing_position_visible(throwing_shared.player_actor,
                                  actor->row, actor->column) != 0) {
        format_throwing_message(throwing_message_buffer,
                                throwing_message_format,
                                throwing_actor_name(actor));
        name = thrown_item_name(result);
        append_throwing_message(throwing_message_buffer, name);
        show_throwing_message(throwing_message_buffer);
    }

    place_thrown_item(actor, result, actor->target->row,
                      actor->target->column);
    actor->accumulated_action += throwing_action_cost(actor) / 2 + 1;
    return 1;
}
