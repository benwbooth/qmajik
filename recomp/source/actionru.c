/* Uppercase-R read action recovered from MAJIK.EXE. */

struct read_record {
    struct read_record far *next;
    char unused_0004[0x0e];
    int amount;
};

struct read_item {
    struct read_item far *next;
    struct read_item far *previous;
    char unused_0008[5];
    unsigned char row;
    unsigned char column;
    char unused_000f[5];
    struct read_record far *records;
};

struct read_hands {
    struct read_item far *primary;
    struct read_item far *secondary;
    struct read_item far *paired;
};

struct read_stats {
    char unused_0000[7];
    unsigned char resistance;
};

struct read_actor {
    char unused_0000[0x14];
    struct read_stats far *stats;
    struct read_item far *items;
    struct read_hands far *hands;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern int clear_screen_entries(void);
extern int calculate_cell_value(int row, int column);
extern int evaluate_record_target(struct read_actor far *actor);
extern void far *notify_matching_items();
extern void far *find_record_by_key_8();
extern int random_below(int upper);
extern int total_actor_effect();
extern int place_current_linked_target();
extern int unlink_actor_node();
extern int visit_chained_owner_actions();
extern int release_pooled_chain();
extern int strcpy();
extern int strcat();
extern char far *format_item_display_name();
extern int write_message_line(char far *text);
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define read_menu_list_count (*(int near *)((unsigned char near *)&nd005 + 3780))
#define read_blocked_message \
    (*(char far * near *)((unsigned char near *)&nd005 + 20))
#define read_twitch ((char near *)&nd005 + 5474)
#define read_no_hands ((char near *)&nd005 + 5518)
#define read_blind ((char near *)&nd005 + 5647)
#define read_too_dark ((char near *)&nd005 + 5662)
#define read_flying ((char near *)&nd005 + 5688)
#define read_prefix ((char near *)&nd005 + 5714)
#define read_disintegrates ((char near *)&nd005 + 5727)
#define read_nothing ((char near *)&nd005 + 5762)
#else
static int read_menu_list_count;
static char read_blocked_text[] =
    "Hey! NO horsing around near my shop!";
static char far *read_blocked_message = read_blocked_text;
static char read_twitch[] = "your hands twitch";
static char read_no_hands[] = "You have no hands!";
static char read_blind[] = "You are blind!";
static char read_too_dark[] = "too dark to read scrolls!";
static char read_flying[] = "cannot read while flying!";
static char read_prefix[] = "You read the";
static char read_disintegrates[] = "it disintegrates after being read!";
static char read_nothing[] = "Nothing read";
#endif

int action_r_upper(struct read_actor far *actor)
{
    struct read_item far *item;
    struct read_record far *record;

    if ((actor->state_flags & 4) != 0) {
        write_message_line(read_blocked_message);
    } else if ((actor->state_flags & 0x80) != 0) {
        write_message_line(read_blind);
    } else if (calculate_cell_value(actor->row, actor->column) <
               100 - evaluate_record_target(actor)) {
        write_message_line(read_too_dark);
    } else if (actor->hands == 0) {
        write_message_line(read_no_hands);
    } else if ((actor->state_flags & 0x10) != 0) {
        write_message_line(read_flying);
    } else {
        clear_screen_entries();
        item = notify_matching_items(actor, 0x1000, 0);
        if (read_menu_list_count != 0) {
            if (item != 0) {
                strcpy(message_buffer, read_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
                record = find_record_by_key_8(item->records, 10);
                if (record == 0 || record->amount == 1) {
                    if (actor->hands->primary != item &&
                        actor->hands->secondary != item) {
                        if (random_below(100) >
                            total_actor_effect(
                                actor, 0x41e,
                                actor->stats->resistance) * 7) {
                            write_message_line(read_twitch);
                            place_current_linked_target(actor);
                        }
                        unlink_actor_node(actor, item);
                    }
                    if (actor->hands->primary == item)
                        actor->hands->primary = 0;
                    if (actor->hands->secondary == item)
                        actor->hands->secondary = 0;
                    visit_chained_owner_actions(item, 0x3f2);
                    release_pooled_chain(item);
                } else {
                    --record->amount;
                    item->row = actor->row;
                    item->column = actor->column;
                    visit_chained_owner_actions(item, 0x3f2);
                }
                write_message_line(read_disintegrates);
                actor->action_count += actor_minimum_value(actor);
                return 1;
            }
            write_message_line(read_nothing);
        }
    }
    return 0;
}

#undef message_buffer
