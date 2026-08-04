#include "gstate.h"
/* Uppercase-E eat action recovered from MAJIK.EXE. */

struct eat_record {
    struct eat_record far *next;
    char unused_0004[0x0e];
    int amount;
};

struct eat_item {
    struct eat_item far *next;
    struct eat_item far *previous;
    char unused_0008[5];
    unsigned char row;
    unsigned char column;
    char unused_000f[1];
    unsigned int flags;
    char unused_0012[2];
    struct eat_record far *records;
};

struct eat_hands {
    struct eat_item far *primary;
    struct eat_item far *secondary;
    struct eat_item far *paired;
};

struct eat_actor {
    char unused_0000[0x18];
    struct eat_item far *items;
    struct eat_hands far *hands;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct eat_current_actor_state {
    char unused_0000[0x143];
    struct eat_actor far *current_actor;
};

extern char far shared_message_buffer[];
#define current_actor_record \
    (*(struct eat_current_actor_state far *)QMAJIK_GAME_DATA_BASE)
extern char far *action_blocked_message;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))
#define message_buffer shared_message_buffer
extern int clear_screen_entries(void);
extern struct eat_item far *notify_matching_items(
    struct eat_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
#endif
extern int unlink_actor_node(void far *actor, void far *item);
extern int visit_action_nodes(void far *records, int kind, void far *owner);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *format_item_display_name(void far *item);
#endif
extern int write_message_line(char far *message);
extern int release_pooled_chain(struct eat_item far *item);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int actor_minimum_value(void far *actor);
#endif

#ifdef QMAJIK_NATIVE_DATA_C172
#define eat_prefix ((char near *)&nd006 + 895)
#define eat_no_hands ((char near *)&nd006 + 907)
#else
static char eat_prefix[] = "you eat the";
static char eat_no_hands[] = "you have no hands!";
#endif

int action_e_upper(struct eat_actor far *actor)
{
    struct eat_item far *item;
    struct eat_record far *record;

    if (current_actor_record.current_actor == actor &&
        (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
    } else if (actor->hands != 0) {
        clear_screen_entries();
        item = notify_matching_items(actor, 0x4000, 0);
        if (item != 0) {
            record = find_record_by_key_8(item->records, 10);
            if (record == 0 || record->amount == 1) {
                if (actor->hands->primary != item &&
                    actor->hands->secondary != item) {
                    unlink_actor_node(actor, item);
                    item->row = actor->row;
                    item->column = actor->column;
                }
                if (actor->hands->primary == item)
                    actor->hands->primary = 0;
                if (actor->hands->secondary == item)
                    actor->hands->secondary = 0;
                visit_action_nodes(item->records, 0x3ff, item);
                visit_action_nodes(item->records, 0x41c, item);
                strcpy(message_buffer, eat_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
                release_pooled_chain(item);
            } else {
                --record->amount;
                visit_action_nodes(item->records, 0x3ff, item);
                visit_action_nodes(item->records, 0x41c, item);
                strcpy(message_buffer, eat_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
            }
            actor->action_count += actor_minimum_value(actor);
            return 1;
        }
    } else {
        write_message_line(eat_no_hands);
    }
    return 0;
}

#undef action_blocked_message
#undef message_buffer
#undef current_actor_record
