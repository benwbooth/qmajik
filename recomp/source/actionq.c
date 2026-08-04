#include "gstate.h"
/* Q quaff action recovered from MAJIK.EXE. */

struct quaff_record {
    struct quaff_record far *next;
    char unused_0004[0x0e];
    int amount;
};

struct quaff_item {
    struct quaff_item far *next;
    struct quaff_item far *previous;
    int amount;
    char unused_000a[3];
    unsigned char row;
    unsigned char column;
    char unused_000f[3];
    unsigned char variant;
    unsigned char group;
    struct quaff_record far *records;
};

struct quaff_hands {
    struct quaff_item far *primary;
    struct quaff_item far *secondary;
    struct quaff_item far *paired;
};

struct quaff_stats {
    char unused_0000[7];
    unsigned char resistance;
};

struct quaff_actor {
    char unused_0000[8];
    struct quaff_record far *effects;
    char unused_000c[8];
    struct quaff_stats far *stats;
    struct quaff_item far *items;
    struct quaff_hands far *hands;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct quaff_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct quaff_map_cell quaff_map_row[50];

struct quaff_shared_state {
    char unused_0000[0x108];
    quaff_map_row far *map;
    char unused_010c[0x37];
    struct quaff_actor far *current_actor;
};

struct quaff_variant {
    char bytes[11];
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
#define special_shared \
    (*(struct quaff_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define special_object_lists \
    (*(struct quaff_item far * far * far *)&actor_detach_error)
#define quaff_variant_groups \
    ((struct quaff_variant far * far *)(&nd003a + 16765U))
#define first_fountain_variant \
    (*(struct quaff_variant far *)(&nd003a + 16193U))
extern int menu_list_count;
extern char far *action_blocked_message;
extern unsigned char far nd005;
#define menu_list_count (*(int far *)(&nd005 + 3780))
#define action_blocked_message (*(char far * far *)(&nd005 + 20))
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern void far *find_record_by_key_8();
extern unsigned int read_key_code(void);
extern int activate_special_object(struct quaff_actor far *actor);
extern int clear_screen_entries(void);
extern struct quaff_item far *notify_matching_items(
    struct quaff_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
extern int random_below(int upper);
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
extern int total_actor_effect(struct quaff_actor far *actor,
                              int kind, int value);
#endif
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
extern int place_current_linked_target(struct quaff_actor far *actor);
#endif
extern int unlink_actor_node(struct quaff_actor far *actor,
                             struct quaff_item far *item);
extern int visit_chained_owner_actions(struct quaff_item far *item,
                                       int wanted_kind);
extern int release_pooled_chain(struct quaff_item far *item);
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
extern void copy_text(char far *buffer, char far *text);
extern void append_text(char far *buffer, char far *text);
#endif
#endif
extern char far *format_item_display_name(struct quaff_item far *item);
extern int write_message_line(char far *text);
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define quaff_confused ((char near *)&nd007 + 910)
#define quaff_fountain_prompt ((char near *)&nd007 + 933)
#define quaff_prefix ((char near *)&nd007 + 960)
#define quaff_twitch ((char near *)&nd007 + 974)
#define quaff_nothing ((char near *)&nd007 + 992)
#define quaff_no_hands ((char near *)&nd007 + 1008)
#else
static char quaff_confused[] = "too confused to quaff!";
static char quaff_fountain_prompt[] = "drink from fountain? (y/n)";
static char quaff_prefix[] = "You drink the";
static char quaff_twitch[] = "your hands twitch";
static char quaff_nothing[] = "Nothing quaffed";
static char quaff_no_hands[] = "You have no hands!";
#endif

int action_q(struct quaff_actor far *actor)
{
    struct quaff_item far *item;
    struct quaff_record far *record;

    if (special_shared.current_actor == actor &&
        (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
    } else if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        write_message_line(quaff_confused);
    } else {
        item = special_object_lists[
            special_shared.map[actor->row][actor->column].object_list];
        while (item != 0) {
            if (quaff_variant_groups[item->group] + item->variant ==
                &first_fountain_variant) {
                write_message_line(quaff_fountain_prompt);
                if (read_key_code() == 'y') {
                    activate_special_object(actor);
                    goto quaff_succeeded;
                }
            }
            item = item->next;
        }

        if (actor->hands != 0) {
            clear_screen_entries();
            item = notify_matching_items(actor, 0x2000, 0);
            if (menu_list_count != 0) {
                if (item != 0) {
                    copy_text(message_buffer, quaff_prefix);
                    append_text(message_buffer,
                                format_item_display_name(item));
                    write_message_line(message_buffer);
                    record = find_record_by_key_8(item->records, 10);
                    item->row = actor->row;
                    item->column = actor->column;
                    if (record == 0 || record->amount == 1) {
                        if (actor->hands->primary != item &&
                            actor->hands->secondary != item) {
                            if (random_below(100) >
                                total_actor_effect(
                                    actor, 0x41e,
                                    actor->stats->resistance) * 6) {
                                write_message_line(quaff_twitch);
                                place_current_linked_target(actor);
                            }
                            unlink_actor_node(actor, item);
                        }
                        if (actor->hands->primary == item)
                            actor->hands->primary = 0;
                        if (actor->hands->secondary == item)
                            actor->hands->secondary = 0;
                        visit_chained_owner_actions(item, 0x41c);
                        release_pooled_chain(item);
                    } else {
                        --record->amount;
                        visit_chained_owner_actions(item, 0x41c);
                    }
quaff_succeeded:
                    actor->action_count += actor_minimum_value(actor);
                    return 1;
                }
                write_message_line(quaff_nothing);
            }
        } else {
            write_message_line(quaff_no_hands);
        }
    }
    return 0;
}

#undef action_blocked_message
#undef menu_list_count
#undef message_buffer
#undef first_fountain_variant
#undef quaff_variant_groups
#undef special_object_lists
#undef special_shared
