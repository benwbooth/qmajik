/* Uppercase-R read action recovered from MAJIK.EXE. */

/* Partial view of a pool record: the kind-10 quantity effect keeps its
   count in the magnitude word at +0x12. */
struct read_record {
    struct read_record far *next;
    struct read_record far *previous;
    unsigned int kind;          /* +0x08: record kind, the find-by-kind key */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int amount;                 /* +0x12: magnitude -- the quantity carried */
};

/* Item record (recomp/NAMING.md item family). */
struct read_item {
    struct read_item far *next;
    struct read_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12: kind within the class table */
    unsigned char item_class;   /* +0x13: which class table */
    struct read_record far *effects;    /* +0x14: the item's effect chain */
};

/* The first three of the sixteen equipment slots; the captions at
   nd005+0x12da name them right hand, left hand, shield arm. */
struct read_hands {
    struct read_item far *right_hand;
    struct read_item far *left_hand;
    struct read_item far *shield_arm;
};

/* Head of the 28-byte stats block; the fumble check totals effect 0x41e
   over the second base stat (not pinned to a named attribute). */
struct read_stats {
    unsigned char stat_copy[6];
    unsigned char base_stat_first;
    unsigned char base_stat_second;
};

/* Partial view of a creature record (recomp/NAMING.md). */
struct read_actor {
    struct read_actor far *next;
    struct read_actor far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words */
    void far *quarry;           /* +0x10 */
    struct read_stats far *stats;       /* +0x14 */
    struct read_item far *pack;         /* +0x18: carried-inventory chain */
    struct read_hands far *hands;       /* +0x1c: equipment-slot pointers */
    unsigned char spare_bytes[4];       /* +0x20: cleared on reuse; no recovered reader */
    int action_count;           /* +0x24: turn credit spent by acting */
    unsigned char variant;      /* +0x26 */
    unsigned char kind_index;   /* +0x27 */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;
    unsigned char column;
    unsigned char state_flags;  /* +0x2d */
    unsigned char glyph;        /* +0x2e */
    unsigned char temperament;  /* +0x2f */
    unsigned char modes;        /* +0x30: 0x4 blocked by the shopkeeper, 0x10 flying,
                                   0x80 cannot see */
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

/* R command: read a scroll (items passing category mask 0x1000). Blocked
   near the shopkeeper, when blind, in the dark, without hands, or while
   flying. A single scroll leaves play; a stack just loses one. */
int action_r_upper(struct read_actor far *actor)
{
    struct read_item far *item;
    struct read_record far *quantity;

    if ((actor->modes & 4) != 0) {
        write_message_line(read_blocked_message);
    } else if ((actor->modes & 0x80) != 0) {
        write_message_line(read_blind);
    } else if (calculate_cell_value(actor->row, actor->column) <
               100 - evaluate_record_target(actor)) {
        write_message_line(read_too_dark);
    } else if (actor->hands == 0) {
        write_message_line(read_no_hands);
    } else if ((actor->modes & 0x10) != 0) {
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
                quantity = find_record_by_key_8(item->effects, 10);
                if (quantity == 0 || quantity->amount == 1) {
                    if (actor->hands->right_hand != item &&
                        actor->hands->left_hand != item) {
                        /* Fumble roll: d100 against seven times the
                           effect-0x41e total over the second base stat. */
                        if (random_below(100) >
                            total_actor_effect(
                                actor, 0x41e,
                                actor->stats->base_stat_second) * 7) {
                            write_message_line(read_twitch);
                            place_current_linked_target(actor);
                        }
                        unlink_actor_node(actor, item);
                    }
                    if (actor->hands->right_hand == item)
                        actor->hands->right_hand = 0;
                    if (actor->hands->left_hand == item)
                        actor->hands->left_hand = 0;
                    visit_chained_owner_actions(item, 0x3f2);
                    release_pooled_chain(item);
                } else {
                    --quantity->amount;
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
