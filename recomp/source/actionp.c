#include "gstate.h"
/* P pick-up action recovered from MAJIK.EXE. */

struct pickup_object {
    struct pickup_object far *next;
    struct pickup_object far *previous;
    char unused_0008[3];
    unsigned char size;
    char unused_000c[1];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int chain_flags;
    unsigned char type;
    unsigned char group;
    void far *records;
};

struct pickup_hands {
    struct pickup_object far *primary;
    struct pickup_object far *secondary;
};

struct pickup_actor {
    char unused_0000[0x1c];
    struct pickup_hands far *hands;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct pickup_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct pickup_cell pickup_map_row[50];

struct pickup_shared_state {
    char unused_0000[0x108];
    pickup_map_row far *map;
};

struct pickup_descriptor {
    char unused_0000[0x1d];
    unsigned int hand_flags;
    unsigned int chain_flags;
};

struct pickup_definition {
    char unused_0000[5];
    struct pickup_descriptor far *descriptors;
    char unused_0009[2];
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern char far shared_message_buffer[];
#define pickup_map \
    (*(pickup_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define special_object_lists \
    (*(struct pickup_object far * far * far *)&actor_detach_error)
#define definition_groups \
    ((struct pickup_definition far * far *) \
         (&nd003a + 16765U))
extern int object_selection_state;
#define message_buffer shared_message_buffer
extern unsigned char far nd005;
#define object_selection_state (*(int far *)(&nd005 + 24))

extern int write_message_line(char far *message);
extern int path_reaches_coordinate(void far *actor, int row, int column);
extern int random_below(int upper);
extern int clear_screen_entries(void);
extern void far *find_record_by_key_8(void far *records, int kind);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record(char far *prompt, int silent);
extern int visit_action_nodes(void far *records, int kind, void far *owner);
extern int play_sound_effect(int effect);
extern int detach_object_chain(void far *record);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *format_item_display_name(void far *item);
extern int visit_chained_owner_actions(void far *owner, int kind);
extern int insert_inventory_chain(struct pickup_actor far *actor,
                                  struct pickup_object far *object);
extern int walk_mutating_effects(struct pickup_object far *object,
                                 int wanted_kind);
extern int actor_minimum_value(void far *actor);

#ifdef QMAJIK_NATIVE_DATA_C172
#define pickup_no_hands ((char near *)&nd006 + 2191)
#define pickup_flying ((char near *)&nd006 + 2220)
#define pickup_levitated ((char near *)&nd006 + 2257)
#define pickup_grope ((char near *)&nd006 + 2296)
#define pickup_nothing_here ((char near *)&nd006 + 2326)
#define pickup_prompt ((char near *)&nd006 + 2351)
#define pickup_nothing ((char near *)&nd006 + 2365)
#define pickup_too_big ((char near *)&nd006 + 2380)
#define pickup_out_of_container ((char near *)&nd006 + 2394)
#define pickup_article ((char near *)&nd006 + 617)
#define pickup_two_hands ((char near *)&nd006 + 2423)
#define pickup_pack_prefix ((char near *)&nd006 + 2443)
#define pickup_pack_suffix ((char near *)&nd006 + 2455)
#define pickup_prefix ((char near *)&nd006 + 2469)
#else
static char pickup_no_hands[] = "can't pick up without hands!";
static char pickup_flying[] = "can't touch the ground while flying!";
static char pickup_levitated[] =
    "can't touch the ground while levitated";
static char pickup_grope[] = "you grope around on the floor";
static char pickup_nothing_here[] = "nothing to pick up here!";
static char pickup_prompt[] = "Pick up what?";
static char pickup_nothing[] = "nothing picked";
static char pickup_too_big[] = "It's too big!";
static char pickup_out_of_container[] = "taking item out of container";
static char pickup_article[] = "the";
static char pickup_two_hands[] = " requires two hands";
static char pickup_pack_prefix[] = "you put the";
static char pickup_pack_suffix[] = " in your pack";
static char pickup_prefix[] = "you pick up a";
#endif

int action_p(struct pickup_actor far *actor)
{
    int row;
    int column;
    struct pickup_object far *selected;
    struct pickup_object far *cursor;
    struct pickup_hands far *hands;
    struct pickup_descriptor far *descriptor_base;
    struct pickup_descriptor far *descriptor;
    struct pickup_definition far *definition;
    register int put_in_inventory;
    register int count;

    if (actor->hands == 0) {
        write_message_line(pickup_no_hands);
        goto failed;
    }
    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(pickup_flying);
        goto failed;
    }
    if ((actor->state_flags & 0x20) != 0) {
        write_message_line(pickup_levitated);
        goto failed;
    }
    if (path_reaches_coordinate(actor, actor->row, actor->column) == 0 &&
        random_below(20) < 16) {
        write_message_line(pickup_grope);
        goto succeeded;
    }

    clear_screen_entries();
    row = actor->row;
    column = actor->column;
    selected = special_object_lists[
        pickup_map[row][column].objects];
    if (selected == 0) {
        write_message_line(pickup_nothing_here);
        goto failed;
    }
    if (selected->next != 0 ||
        find_record_by_key_8(selected->records, 0x55) != 0) {
        count = 0;
        cursor = selected;
        goto scan_condition;

scan_body:
        if (find_record_by_key_8(cursor->records, 0x55) != 0) {
            while ((cursor->chain_flags & 1) != 0)
                cursor = cursor->next;
        } else {
            add_text_list_entry(cursor, 0);
            selected = cursor;
            ++count;
            definition = &definition_groups[cursor->group][cursor->type];
            descriptor = &definition->descriptors[cursor->variant];
            if ((descriptor->chain_flags & 0x8000) != 0 &&
                find_record_by_key_8(cursor->records, 0x54) != 0) {
                cursor = cursor->next;
                while (cursor != 0) {
                    if ((cursor->chain_flags & 0x10) == 0)
                        break;
                    while ((cursor->chain_flags & 1) != 0)
                        cursor = cursor->next;
                    if (cursor != 0)
                        cursor = cursor->next;
                }
            }
            while ((cursor->chain_flags & 1) != 0)
                cursor = cursor->next;
        }
        if (cursor != 0)
            cursor = cursor->next;

scan_condition:
        if (cursor != 0)
            goto scan_body;

        if (count != 1) {
            selected = select_menu_list_record(pickup_prompt, 1);
            if (selected == 0) {
                write_message_line(pickup_nothing);
                goto failed;
            }
        }
    }

    if (selected->size >= 50) {
        write_message_line(pickup_too_big);
failed:
        return 0;
    }

    visit_action_nodes(selected->records, 0x3fd, selected);
    play_sound_effect(0);
    detach_object_chain(selected);
    put_in_inventory = 0;
    message_buffer[0] = 0;
    if ((selected->chain_flags & 0x10) != 0) {
        write_message_line(pickup_out_of_container);
        selected->chain_flags &= 0xffef;
    }

    if (object_selection_state != 0)
        goto use_inventory;

    hands = actor->hands;
    descriptor_base =
        definition_groups[selected->group][selected->type].descriptors;
    descriptor_base = &descriptor_base[selected->variant];
    if ((descriptor_base->hand_flags & 0x800) != 0) {
        if (hands->primary == 0 && hands->secondary == 0) {
            hands->secondary = selected;
            goto put_in_primary;
        }
        put_in_inventory = 1;
        strcpy(message_buffer, pickup_article);
        strcat(message_buffer,
                    format_item_display_name(selected));
        strcat(message_buffer, pickup_two_hands);
        write_message_line(message_buffer);
        goto hands_done;
    }
    if (hands->primary == 0)
        goto put_in_primary;
    if (hands->secondary == 0)
        goto put_in_secondary;
use_inventory:
    put_in_inventory = 1;
    goto hands_done;
put_in_secondary:
    hands->secondary = selected;
    goto hands_done;
put_in_primary:
    hands->primary = selected;
hands_done:

    if (put_in_inventory != 0) {
        selected->row = actor->row;
        selected->column = actor->column;
        visit_chained_owner_actions(selected, 0x3f0);
        if (insert_inventory_chain(actor, selected) != 0)
            goto succeeded;
        strcpy(message_buffer, pickup_pack_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, pickup_pack_suffix);
        write_message_line(message_buffer);
    } else {
        selected->row = actor->row;
        selected->column = actor->column;
        strcpy(message_buffer, pickup_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        write_message_line(message_buffer);
        visit_chained_owner_actions(selected, 0x3f0);
        walk_mutating_effects(selected, 0x3ec);
    }

succeeded:
    actor->action_count += actor_minimum_value(actor);
    return 1;
}

#undef message_buffer
#undef definition_groups
#undef special_object_lists
#undef pickup_map

#undef object_selection_state
