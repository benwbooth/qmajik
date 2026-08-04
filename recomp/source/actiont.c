#include "gstate.h"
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

#define special_shared \
    (*(struct throw_shared_state far *)QMAJIK_GAME_DATA_BASE)
#ifdef QMAJIK_NATIVE_DATA_MENU
#define action_blocked_message \
    (*(char far * near *)((unsigned char near *)&nd005 + 20))
#else
char far *action_blocked_message;
#endif

extern void far *notify_matching_items();
extern int resolve_record_position();
extern int visit_chained_owner_actions();
extern void far *find_record_by_key_8();
extern int random_below(int upper);
extern int total_actor_effect();
extern int place_current_linked_target();
extern int unlink_actor_node();
extern void far *clone_object_record();
extern int unlink_node();
extern int recycle_node_chain();
extern int write_message_line(char far *message);
extern int visit_chained_owner_actions();
extern int create_effect406(struct throw_actor far *actor,
                             struct throw_item far *item,
                             int row, int column);
extern int refresh_actor_view_edges(struct throw_actor far *actor);
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define throw_aborted ((char near *)&nd005 + 5460)
#define throw_twitch ((char near *)&nd005 + 5474)
#define throw_succeeded ((char near *)&nd005 + 5492)
#define throw_nothing ((char near *)&nd005 + 5502)
#define throw_no_hands ((char near *)&nd005 + 5518)
#else
static char throw_aborted[] = "throw aborted";
static char throw_twitch[] = "your hands twitch";
static char throw_succeeded[] = "nice toss";
static char throw_nothing[] = "Nothing thrown.";
static char throw_no_hands[] = "You have no hands!";
#endif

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
        unlink_node(record);
        recycle_node_chain(record);
    }

    write_message_line(throw_succeeded);
    visit_chained_owner_actions(item, 0x3ee);
    create_effect406(actor, thrown, *row_pointer, *column_pointer);
    refresh_actor_view_edges(actor);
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

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef throw_no_hands
#undef throw_nothing
#undef throw_succeeded
#undef throw_twitch
#undef throw_aborted
#undef action_blocked_message
#endif

#undef special_shared
