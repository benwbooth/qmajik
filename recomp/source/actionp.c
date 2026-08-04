#include "gstate.h"
/* P pick-up action recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). */
struct pickup_object {
    struct pickup_object far *next;
    struct pickup_object far *previous;
    int level;                  /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char size;         /* +0x0b: the catalog's appearance byte, read
                                   as bulk here - 50 or more will not lift */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bit 0 groups followers, 0x10 inside a container */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    void far *effects;          /* +0x14: the item's effect chain */
};

/* The first two of the sixteen equipment slots: right hand, left hand. */
struct pickup_hands {
    struct pickup_object far *right_hand;   /* +0x00 */
    struct pickup_object far *left_hand;    /* +0x04 */
};

/* Creature record (catalog 3). */
struct pickup_actor {
    struct pickup_actor far *next;      /* +0x00 */
    struct pickup_actor far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    void far *stats;                    /* +0x14 */
    void far *pack;                     /* +0x18: pack chain */
    struct pickup_hands far *hands;     /* +0x1c: equipment-slot pointers */
    void far *pending_cast;             /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: 0x10 flying, 0x20 levitated */
};

/* One 8-byte grid entry (catalog 9). */
struct pickup_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct pickup_cell pickup_map_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct pickup_shared_state {
    char game_state_head[0x108];        /* DGROUP prefix, steps, glyphs, images */
    pickup_map_row far *map;            /* +0x108: the 100x50 grid */
};

/* 33-byte variant descriptor (catalog 7): the category word at +0x1d
   (0x800: needs both hands) and the flag word at +0x1f (0x8000: a
   closed container ends its listing) are read here. */
struct pickup_descriptor {
    unsigned char dice_and_pointer_fields[0x1d]; /* armour dice, rank/grade,
                                                    enchantment and property pointers */
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct pickup_definition {
    unsigned char undecoded[5];
    struct pickup_descriptor far *descriptors;  /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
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

/* The 'p' command: pick something up off the actor's own square.
   Wants hands, ground contact, and a 4-in-20 fumble roll when the
   square cannot be seen. Hidden items (kind 0x55) and the contents of
   closed containers stay unlisted; bulk 50 or more will not lift. The
   item's 0x3fd handlers run, it leaves its square, and it lands in a
   free hand (a both-hands item -- category 0x800 -- wants both free)
   or otherwise in the pack. Arrival runs the 0x3f0 handlers, plus
   0x3ec when it settled in a hand. Costs one move. */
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
    if ((actor->modes & 0x10) != 0) {
        write_message_line(pickup_flying);
        goto failed;
    }
    if ((actor->modes & 0x20) != 0) {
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
        find_record_by_key_8(selected->effects, 0x55) != 0) {
        count = 0;
        cursor = selected;
        goto scan_condition;

scan_body:
        if (find_record_by_key_8(cursor->effects, 0x55) != 0) {
            while ((cursor->flags & 1) != 0)
                cursor = cursor->next;
        } else {
            add_text_list_entry(cursor, 0);
            selected = cursor;
            ++count;
            definition = &definition_groups[cursor->item_class][cursor->kind];
            descriptor = &definition->descriptors[cursor->variant];
            if ((descriptor->flags & 0x8000) != 0 &&
                find_record_by_key_8(cursor->effects, 0x54) != 0) {
                cursor = cursor->next;
                while (cursor != 0) {
                    if ((cursor->flags & 0x10) == 0)
                        break;
                    while ((cursor->flags & 1) != 0)
                        cursor = cursor->next;
                    if (cursor != 0)
                        cursor = cursor->next;
                }
            }
            while ((cursor->flags & 1) != 0)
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

    visit_action_nodes(selected->effects, 0x3fd, selected);
    play_sound_effect(0);
    detach_object_chain(selected);
    put_in_inventory = 0;
    message_buffer[0] = 0;
    if ((selected->flags & 0x10) != 0) {
        write_message_line(pickup_out_of_container);
        selected->flags &= 0xffef;
    }

    if (object_selection_state != 0)
        goto use_inventory;

    hands = actor->hands;
    descriptor_base =
        definition_groups[selected->item_class][selected->kind].descriptors;
    descriptor_base = &descriptor_base[selected->variant];
    if ((descriptor_base->categories & 0x800) != 0) {
        if (hands->right_hand == 0 && hands->left_hand == 0) {
            hands->left_hand = selected;
            goto put_in_right_hand;
        }
        put_in_inventory = 1;
        strcpy(message_buffer, pickup_article);
        strcat(message_buffer,
                    format_item_display_name(selected));
        strcat(message_buffer, pickup_two_hands);
        write_message_line(message_buffer);
        goto hands_done;
    }
    if (hands->right_hand == 0)
        goto put_in_right_hand;
    if (hands->left_hand == 0)
        goto put_in_left_hand;
use_inventory:
    put_in_inventory = 1;
    goto hands_done;
put_in_left_hand:
    hands->left_hand = selected;
    goto hands_done;
put_in_right_hand:
    hands->right_hand = selected;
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
    actor->stored_moves += actor_minimum_value(actor);
    return 1;
}

#undef message_buffer
#undef definition_groups
#undef special_object_lists
#undef pickup_map

#undef object_selection_state
