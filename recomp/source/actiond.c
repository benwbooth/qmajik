#include "gstate.h"
/* D drop-item action recovered from MAJIK.EXE. */

/* Partial view of a pool record: the kind-10 quantity effect keeps its
   count in the magnitude word at +0x12. */
struct drop_record {
    struct drop_record far *next;
    struct drop_record far *previous;
    unsigned int kind;          /* +0x08: record kind, the find-by-kind key */
    unsigned int handler;       /* +0x0a: handler table index */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e: second identifier */
    unsigned int strength;      /* +0x10 */
    int amount;                 /* +0x12: magnitude -- the quantity carried */
};

/* Item record (recomp/NAMING.md item family). */
struct drop_item {
    struct drop_item far *next;
    struct drop_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;         /* +0x10: 0x1 next item fastened on, 0x10 buried in a pile */
    unsigned char kind;         /* +0x12: kind within the class table */
    unsigned char item_class;   /* +0x13: which class table */
    struct drop_record far *effects;    /* +0x14: the item's effect chain */
};

/* The first three of the sixteen equipment slots; the captions at
   nd005+0x12da name them right hand, left hand, shield arm. */
struct drop_hands {
    struct drop_item far *right_hand;
    struct drop_item far *left_hand;
    struct drop_item far *shield_arm;
};

/* Head of the 28-byte stats block: six working copies, then the six base
   stats; the fumble check totals effect 0x41e over the second base stat.
   Which named attribute each of the six is has not been pinned down. */
struct drop_stats {
    unsigned char stat_copy[6];
    unsigned char base_stat_first;
    unsigned char base_stat_second;
};

/* Partial view of a creature record (recomp/NAMING.md). */
struct drop_actor {
    struct drop_actor far *next;
    struct drop_actor far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words */
    void far *quarry;           /* +0x10 */
    struct drop_stats far *stats;       /* +0x14 */
    void far *pack;             /* +0x18: carried-inventory chain */
    struct drop_hands far *hands;       /* +0x1c: equipment-slot pointers */
    unsigned char spare_bytes[4];       /* +0x20: cleared on reuse; no recovered reader */
    int action_count;           /* +0x24: turn credit spent by acting */
    unsigned char variant;      /* +0x26 */
    unsigned char kind_index;   /* +0x27 */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;
    unsigned char column;
};

/* One eight-byte grid entry (recomp/NAMING.md grid entry). */
struct drop_cell {
    unsigned int floor_list;    /* +0x00: indexes the owner/floor list table at 0x4_0ACA */
    unsigned int creature;      /* +0x02: indexes the creature list table at 0x4_0ACE */
    unsigned int record_list;   /* +0x04: indexes the record list table at 0x4_0AD2 */
    unsigned int terrain;       /* +0x06: the position's kind word */
};

typedef struct drop_cell drop_map_row[50];

/* View of the game-state block at DGROUP+0: only the grid pointer at
   +0x108 is read here. */
struct drop_shared_state {
    unsigned char state_before_grid[0x108];
    drop_map_row far *map;      /* +0x108: the 100x50 grid */
};

/* 33-byte variant descriptor (catalog 7): only the flag word at +0x1f
   is read here. */
struct drop_descriptor {
    unsigned char dice_and_pointer_fields[0x1d];  /* armour dice, rank/grade/appearance,
                                                     enchantment and property pointers */
    unsigned int categories;    /* +0x1d: category word; low ten bits name wear locations */
    unsigned int flags;         /* +0x1f: behaviour flags */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct drop_definition {
    unsigned char undecoded[5];         /* the five bytes before the variant-table pointer */
    struct drop_descriptor far *descriptors;    /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

extern unsigned char nd003a;
extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
#define special_shared \
    (*(struct drop_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define definition_groups \
    ((struct drop_definition far * far *)(&nd003a + 16765U))
#define special_object_lists \
    (*(struct drop_item far * far * near *)&actor_detach_error)
#define message_buffer shared_message_buffer

extern int clear_screen_entries(void);
extern void far *notify_matching_items();
extern int write_message_line(char far *message);
extern int strcpy();
extern int strcat();
extern char far *format_item_display_name();
extern int sprintf(char far *destination, char far *format, ...);
extern int read_text_input(char far *buffer);
extern int atol(char far *buffer);
extern int read_key_code();
extern void far *find_record_by_key_8();
extern int random_below(int upper);
extern int total_actor_effect();
extern int place_current_linked_target();
extern int unlink_actor_node();
extern void far *clone_object_record();
extern int detach_and_free_object_run();
extern int visit_chained_owner_actions();
extern int place_map_object(int row, int column,
                             struct drop_item far *item);
extern int play_sound_effect(int effect);
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define drop_remove_first ((char near *)&nd005 + 6097)
#define drop_remove_suffix ((char near *)&nd005 + 6119)
#define drop_no_hands ((char near *)&nd005 + 6176)
#define drop_nothing ((char near *)&nd005 + 6219)
#define drop_amount_prompt ((char near *)&nd005 + 6235)
#define drop_container_prefix ((char near *)&nd005 + 6255)
#define drop_container_join ((char near *)&nd005 + 6261)
#define drop_container_suffix ((char near *)&nd005 + 6269)
#define drop_prefix ((char near *)&nd005 + 6284)
#define drop_put_prefix ((char near *)&nd005 + 4742)
#define drop_twitch ((char near *)&nd005 + 5474)
#else
static char drop_remove_first[] = "You must take off the";
static char drop_remove_suffix[] = " first";
static char drop_no_hands[] =
    "You cannot drop anything, having no hands!";
static char drop_nothing[] = "nothing dropped";
static char drop_amount_prompt[] = "How many? [0 - %d] ";
static char drop_container_prefix[] = "put it in the";
static char drop_container_join[] = " in the";
static char drop_container_suffix[] = " (y/n/<ESC>)? ";
static char drop_prefix[] = "you dropped";
static char drop_put_prefix[] = "You put the";
static char drop_twitch[] = "your hands twitch";
#endif

/* d command: pick an item, ask how many when it is a stack, offer any
   container on the square (an item whose descriptor carries flag 0x8000
   and whose chain holds a kind-0x53 effect), then drop the item -- or the
   split-off part of the stack -- into the container or onto the floor. */
int action_d(struct drop_actor far *actor)
{
    struct drop_item far *selected;
    struct drop_item far *ground_item;
    struct drop_item far *copy;
    struct drop_descriptor far *descriptor;
    struct drop_definition far *kind_entry;
    int use_container;
    struct drop_record far *quantity;
    char input[8];
    register int amount;
    register int key;

    if (actor->hands == 0) {
        write_message_line(drop_no_hands);
        goto failed;
    }
    clear_screen_entries();
    selected = notify_matching_items(actor, 0, 0);
    if (selected == 0)
        goto nothing_dropped;

    /* An item filling both the left hand and the shield arm is strapped
       on and must be taken off first. */
    if (actor->hands->left_hand == selected &&
        actor->hands->shield_arm == selected) {
        strcpy(message_buffer, drop_remove_first);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, drop_remove_suffix);
        write_message_line(message_buffer);
        goto failed;
    }

    amount = 1;
    if ((quantity = find_record_by_key_8(
             selected->effects, 10)) != 0 &&
        quantity->amount > 1) {
        write_message_line(format_item_display_name(selected));
        sprintf(message_buffer, drop_amount_prompt,
                       quantity->amount);
        write_message_line(message_buffer);
        read_text_input(input);
        amount = atol(input);
        if (amount == 0)
            goto nothing_dropped;
    }

    use_container = 0;
    ground_item = special_object_lists[
        special_shared.map[actor->row][actor->column].floor_list];
    goto scan_condition;

scan_body:
    kind_entry = &definition_groups[ground_item->item_class]
                                   [ground_item->kind];
    descriptor = &kind_entry->descriptors[ground_item->variant];
    if ((descriptor->flags & 0x8000) == 0)
        goto advance_noncontainer;
    if (find_record_by_key_8(ground_item->effects, 0x53) == 0)
        goto advance_one;

    strcpy(message_buffer, drop_container_prefix);
    strcat(message_buffer, format_item_display_name(ground_item));
    strcat(message_buffer, drop_container_suffix);
    key = 0;
    while (key != 0x1b && key != 'n' && key != 'y') {
        write_message_line(message_buffer);
        key = read_key_code();
    }
    if (key != 0x1b)
        goto key_not_escape;

nothing_dropped:
    write_message_line(drop_nothing);

failed:
    return 0;

key_not_escape:
    if (key == 'y') {
        use_container = 1;
        goto scan_done;
    }
    goto advance_one;

check_container_chain:
    if ((ground_item->flags & 0x10) == 0)
        goto scan_condition;
    goto advance_attached_condition;

advance_attached_body:
    ground_item = ground_item->next;

advance_attached_condition:
    if ((ground_item->flags & 1) != 0)
        goto advance_attached_body;
    if (ground_item == 0)
        goto after_advance_one;

advance_one:
    ground_item = ground_item->next;

after_advance_one:
    if (ground_item != 0)
        goto check_container_chain;
    goto scan_condition;

advance_noncontainer_body:
    ground_item = ground_item->next;

advance_noncontainer:
    if ((ground_item->flags & 1) != 0)
        goto advance_noncontainer_body;
    if (ground_item != 0)
        ground_item = ground_item->next;

scan_condition:
    if (ground_item != 0)
        goto scan_body;

scan_done:
    if (actor->hands->right_hand == selected ||
        actor->hands->left_hand == selected)
        goto held_item;

    /* Fumble roll for items pulled out of the pack: d100 against six
       times the effect-0x41e total over the second base stat. */
    if (random_below(100) >
        total_actor_effect(actor, 0x41e,
                           actor->stats->base_stat_second) * 6) {
        write_message_line(drop_twitch);
        place_current_linked_target(actor);
    }
    if (quantity != 0 && quantity->amount > amount) {
        copy = clone_object_record(selected);
        copy->row = actor->row;
        copy->column = actor->column;
        visit_chained_owner_actions(copy, 0x3f0);
        quantity->amount -= amount;
        if ((quantity = find_record_by_key_8(
                 copy->effects, 10)) != 0) {
            if (amount > 1)
                quantity->amount = amount;
            else
                detach_and_free_object_run(copy, quantity);
        }
        selected = copy;
        goto place_result;
    }
    unlink_actor_node(actor, selected);
    goto detach_complete;

held_item:
    /* Tag 0x3eb asks the held item's chain whether it may leave the
       hand; a non-zero answer refuses (the turn is still spent). */
    if (visit_chained_owner_actions(selected, 0x3eb) != 0)
        goto succeeded;
    if (quantity != 0 && quantity->amount > amount) {
        copy = clone_object_record(selected);
        copy->row = actor->row;
        copy->column = actor->column;
        quantity->amount -= amount;
        if ((quantity = find_record_by_key_8(
                 copy->effects, 10)) != 0) {
            if (amount > 1)
                quantity->amount = amount;
            else
                detach_and_free_object_run(copy, quantity);
        }
        selected = copy;
        goto detach_complete;
    }
    if (actor->hands->right_hand == selected)
        actor->hands->right_hand = 0;
    if (actor->hands->left_hand == selected)
        actor->hands->left_hand = 0;

detach_complete:
    /* Tag 0x3ee runs the departure handlers (counterpart of the 0x3f0
       an arrival runs). */
    visit_chained_owner_actions(selected, 0x3ee);

place_result:
    if (use_container != 0) {
        copy = selected;
        while (copy->next != 0)
            copy = copy->next;
        copy->next = ground_item->next;
        selected->flags |= 0x10;
        if (ground_item->next != 0)
            ground_item->next->previous = selected;
        ground_item->next = selected;
        selected->previous = ground_item;
        strcpy(message_buffer, drop_put_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, drop_container_join);
        strcat(message_buffer,
                    format_item_display_name(ground_item));
    } else {
        place_map_object(actor->row, actor->column, selected);
        strcpy(message_buffer, drop_prefix);
        strcat(message_buffer, format_item_display_name(selected));
    }
    play_sound_effect(0);
    write_message_line(message_buffer);

succeeded:
    actor->action_count += actor_minimum_value(actor);
    return 1;
}

#undef message_buffer
#undef special_object_lists
#undef definition_groups
#undef special_shared
