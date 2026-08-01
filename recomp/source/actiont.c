/* T throw-item action recovered from MAJIK.EXE. */

struct throw_record {
    struct throw_record far *next;
    char unused_0004[0x0e];
    int amount;
};

struct throw_item {
    struct throw_item far *next;
    struct throw_item far *previous;
    char unused_0008[5];
    unsigned char row;
    unsigned char column;
    char unused_000f[5];
    struct throw_record far *records;
};

struct throw_hands {
    struct throw_item far *primary;
    struct throw_item far *secondary;
};

struct throw_stats {
    char unused_0000[7];
    unsigned char resistance;
};

struct throw_actor {
    char unused_0000[0x14];
    struct throw_stats far *stats;
    char unused_0018[4];
    struct throw_hands far *hands;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct throw_shared_state {
    char unused_0000[0x143];
    struct throw_actor far *current_actor;
};

extern struct throw_shared_state special_shared;
char far *action_blocked_message;

extern struct throw_item far *notify_matching_items(
    struct throw_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
extern int resolve_record_position(struct throw_actor far *actor,
                                   unsigned int far *row,
                                   unsigned int far *column);
extern int visit_chained_owner_actions(struct throw_item far *item,
                                       int wanted_kind);
extern struct throw_record far *find_record_by_key_8(
    struct throw_record far *records, int kind);
extern int random_below(int upper);
extern int total_actor_effect(struct throw_actor far *actor,
                              int kind, int value);
extern int place_current_linked_target(struct throw_actor far *actor);
extern int unlink_actor_node(struct throw_actor far *actor,
                             struct throw_item far *item);
extern struct throw_item far *clone_object_record(
    struct throw_item far *item);
extern int unlink_record(struct throw_record far *record);
extern int release_record(struct throw_record far *record);
extern int write_message_line(char far *message);
extern int visit_throw_actions(struct throw_item far *item,
                               int wanted_kind);
extern int place_thrown_item(struct throw_actor far *actor,
                             struct throw_item far *item,
                             int row, int column);
extern int refresh_actor_display(struct throw_actor far *actor);
extern int actor_minimum_value(struct throw_actor far *actor);

static char throw_aborted[] = "throw aborted";
static char throw_twitch[] = "your hands twitch";
static char throw_succeeded[] = "nice toss";
static char throw_nothing[] = "Nothing thrown.";
static char throw_no_hands[] = "You have no hands!";

int action_t(struct throw_actor far *actor)
{
    struct throw_item far *item;
    struct throw_item far *thrown;
    struct throw_record far *record;
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;

    if (actor == special_shared.current_actor &&
        (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }

    row = actor->row;
    column = actor->column;
    row_pointer = &row;
    column_pointer = &column;
    if (actor->hands == 0)
        goto no_hands;

    item = notify_matching_items(actor, 0, 0);
    if (item == 0)
        goto nothing_thrown;
    if (resolve_record_position(actor, row_pointer,
                                column_pointer) == 0) {
        write_message_line(throw_aborted);
        goto failed;
    }

    if ((actor->hands->primary == item &&
         visit_chained_owner_actions(actor->hands->primary,
                                     0x3eb) != 0) ||
        (actor->hands->secondary == item &&
         actor->hands->primary != item &&
         visit_chained_owner_actions(actor->hands->secondary,
                                     0x3eb) != 0)) {
        actor->action_count += actor_minimum_value(actor);
        goto succeeded;
    }

    record = find_record_by_key_8(item->records, 10);
    if (record == 0 || record->amount == 1) {
        if (actor->hands->primary != item &&
            actor->hands->secondary != item) {
            if (random_below(100) >
                total_actor_effect(actor, 0x41e,
                                   actor->stats->resistance) * 6) {
                write_message_line(throw_twitch);
                place_current_linked_target(actor);
            }
            unlink_actor_node(actor, item);
        }
        if (actor->hands->primary == item) {
            actor->hands->primary = 0;
            if (actor->hands->secondary == item)
                actor->hands->secondary = 0;
        }
        if (actor->hands->secondary == item)
            actor->hands->secondary = 0;

        item->row = actor->row;
        item->column = actor->column;
        thrown = item;
    } else {
        --record->amount;
        thrown = clone_object_record(item);
        thrown->row = actor->row;
        thrown->column = actor->column;
        record = find_record_by_key_8(thrown->records, 10);
        if (thrown->records == record)
            thrown->records = record->next;
        unlink_record(record);
        release_record(record);
    }

    write_message_line(throw_succeeded);
    visit_throw_actions(item, 0x3ee);
    place_thrown_item(actor, thrown, *row_pointer, *column_pointer);
    refresh_actor_display(actor);
    actor->action_count += actor_minimum_value(actor) / 2 + 1;

succeeded:
    return 1;

nothing_thrown:
    write_message_line(throw_nothing);
    goto failed;

no_hands:
    write_message_line(throw_no_hands);

failed:
    return 0;
}
