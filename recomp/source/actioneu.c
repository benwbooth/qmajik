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

extern struct eat_current_actor_state current_actor_record;
extern char far *action_blocked_message;
extern char far message_buffer[];
extern int clear_screen_entries(void);
extern struct eat_item far *notify_matching_items(
    struct eat_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
extern struct eat_record far *find_record_by_key_8(
    struct eat_record far *records, int kind);
extern int unlink_actor_node(struct eat_actor far *actor,
                             struct eat_item far *item);
extern int visit_action_nodes(void far *actions, int wanted_kind,
                              void far *context);
extern void copy_text(char far *buffer, char far *text);
extern void append_text(char far *buffer, char far *text);
extern char far *format_item_display_name(struct eat_item far *item);
extern int write_message_line(char far *text);
extern int release_pooled_chain(struct eat_item far *item);
extern int actor_minimum_value(struct eat_actor far *actor);

static char eat_prefix[] = "you eat the";
static char eat_no_hands[] = "you have no hands!";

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
                copy_text(message_buffer, eat_prefix);
                append_text(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
                release_pooled_chain(item);
            } else {
                --record->amount;
                visit_action_nodes(item->records, 0x3ff, item);
                visit_action_nodes(item->records, 0x41c, item);
                copy_text(message_buffer, eat_prefix);
                append_text(message_buffer,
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
