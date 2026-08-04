/* Ctrl-C prayer and sacrifice action recovered from MAJIK.EXE. */

/* Effect-record view: only the chain link and the kind word matter. */
struct prayer_record {
    struct prayer_record far *next;     /* +0x00 chain link */
    struct prayer_record far *previous; /* +0x04 backward link */
    unsigned int kind;                  /* +0x08 record kind; 0x8000 marks a master-variant reference */
};

/* Item-record view of the sacrifice (recomp/NAMING.md). */
struct prayer_item {
    struct prayer_item far *next;       /* +0x00 chain link */
    struct prayer_item far *previous;   /* +0x04 backward link */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b copied from the descriptor */
    unsigned char grade;                /* +0x0c copied from the descriptor */
    unsigned char row;                  /* +0x0d the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f variant within the kind table */
    unsigned int flags;                 /* +0x10 item flags */
    unsigned char kind;                 /* +0x12 kind within the class table */
    unsigned char object_class;         /* +0x13 which class table */
    struct prayer_record far *effects;  /* +0x14 the item's effect chain */
};

/* The first two of the sixteen equipment-slot pointers. */
struct prayer_hands {
    struct prayer_item far *main_hand;
    struct prayer_item far *off_hand;
};

/* Creature-record view of the praying hero (recomp/NAMING.md). */
struct prayer_actor {
    char before_slots[0x1c];            /* record header, effect/stat pointers — unread here */
    struct prayer_hands far *hands;     /* +0x1c equipment-slot pointers */
    void far *spare_pointer;            /* +0x20 no reader found */
    int stored_moves;                   /* +0x24 turn counter; praying costs three moves */
    unsigned char variant;              /* +0x26 variant template; the hero's character class */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char deity;                /* +0x2f the chase-ladder rank slot; the hero keeps
                                           the worshipped deity (0..8) here */
};

/* 33-byte item variant descriptor (catalog 7); only the value word. */
struct prayer_descriptor {
    unsigned char undecoded_head[4];    /* +0x00 not yet decoded */
    int armour_count;                   /* +0x04 armour dice */
    int armour_faces;                   /* +0x06 */
    int armour_base;                    /* +0x08 */
    int damage_count;                   /* +0x0a damage dice */
    int damage_faces;                   /* +0x0c */
    int damage_base;                    /* +0x0e */
    int value;                          /* +0x10 monetary value of the variant */
    unsigned char rank;                 /* +0x12 entry rank */
    unsigned char grade;                /* +0x13 */
    unsigned char appearance;           /* +0x14 */
    void far *enchantments;             /* +0x15 enchantment list, or null */
    void far *properties;               /* +0x19 property list; zero word ends it */
    unsigned int categories;            /* +0x1d category bits */
    unsigned int flags;                 /* +0x1f descriptor flags */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct prayer_definition {
    unsigned char undecoded_head[5];    /* +0x00 not yet decoded */
    struct prayer_descriptor far *descriptors; /* +0x05 the kind's variant table */
    unsigned int rank_flags;            /* +0x09 */
};

/* One deity: its name and the hero's favor with it. */
struct prayer_deity {
    char far *name;
    int favor;
};

extern unsigned char nd003a;
/* The per-class kind tables at 0x4_4C67 (catalog 7). */
#define class_tables \
    ((struct prayer_definition far * far *)(&nd003a + 16765U))
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

extern unsigned int read_key_code(void);
extern unsigned long notify_matching_items(
    struct prayer_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
extern int unlink_actor_node(struct prayer_actor far *actor,
                             struct prayer_item far *item);
extern int visit_chained_owner_actions(struct prayer_item far *item,
                                       int wanted_kind);
extern int place_map_object(int row, int column,
                            struct prayer_item far *item);
extern void far *remove_actor_record(struct prayer_item far *item,
                                     int announce_source);
extern int random_below(int upper);

#ifndef QMAJIK_C3AC8_DATA_OWNER
static char odin_name[] = "Odin";
static char zeus_name[] = "Zeus";
static char freya_name[] = "Freya";
static char crom_name[] = "Crom";
static char gaia_name[] = "Gaia";
static char frigga_name[] = "Frigga";
static char apollo_name[] = "Apollo";
static char mars_name[] = "Mars";
static char loki_name[] = "Loki";

static struct prayer_deity prayer_deities[] = {
    {odin_name, 50},   {zeus_name, 50},  {freya_name, 50},
    {crom_name, 50},   {gaia_name, 50},  {frigga_name, 50},
    {apollo_name, 50}, {mars_name, 50},  {loki_name, 50}
};

static int selected_deity = 4;
static char mood_angry[] = " angry";
static char mood_irate[] = " irate";
static char mood_concerned[] =
    " concerned about your lack of piety";
static char mood_noncommittal[] = " noncommittal";
static char mood_pleased[] = " mostly pleased";
static char mood_exalted[] = " exalted";
static char far *prayer_moods[] = {
    mood_angry, mood_irate, mood_concerned,
    mood_noncommittal, mood_pleased, mood_exalted
};

static char prayer_prefix[] = "you kneel and pray to ";
static char control_suffix[] = " was in control over the world";
static char favor_join[] = " was";
static char sacrifice_prefix[] = "sacrifice an item to ";
static char sacrifice_prompt_suffix[] = "? (y/n)";
static char sacrifice_cursed[] = "A POX ON YOU!!!";
static char sacrifice_vanished[] =
    "the item vanished with a puff of blue smoke";
static char sacrifice_low_value[] = "(a very low value...)";
#else
#define prayer_deities ((struct prayer_deity near *)shared_deity_events)
#define selected_deity shared_deity_selection
#define prayer_moods shared_deity_moods
#endif

/* The upper-case C prayer command.  Priestly character classes learn
   who rules the world and their god's mood, and earn level-scaled
   favor; everyone may sacrifice an item — a cursed one (effect kind
   0x80 on a wielded item) is refused, a wielded one is unequipped
   (tag 0x3eb), and the rest vanishes for favor worth its descriptor
   value plus 500 per master-variant effect, minus ten favor when the
   lot came to less than forty.  Praying costs three moves. */
int action_c_upper(struct prayer_actor far *actor)
{
    int favor;
    char far *deity_name;
    unsigned long selected;
    struct prayer_record far *record;
    register int item_value;
    register int increment;

#define SELECTED_ITEM ((struct prayer_item far *)selected)

    strcpy(message_buffer, prayer_prefix);
    deity_name = prayer_deities[actor->deity].name;
    strcat(message_buffer, deity_name);
    write_message_line(message_buffer);

    if (actor->variant == 6 || actor->variant == 12 ||
        actor->variant == 14 || actor->variant == 15 ||
        actor->variant == 20 || actor->variant == 22 ||
        actor->variant == 23) {
        increment = actor->level / 10 + 1;
        deity_name = prayer_deities[selected_deity].name;
        strcpy(message_buffer, deity_name);
        strcat(message_buffer, control_suffix);
        write_message_line(message_buffer);

        favor = prayer_deities[actor->deity].favor;
        strcpy(message_buffer, prayer_deities[actor->deity].name);
        strcat(message_buffer, favor_join);
        strcat(message_buffer, prayer_moods[favor / 20]);
        write_message_line(message_buffer);
    } else {
        increment = 1;
    }

    strcpy(message_buffer, sacrifice_prefix);
    strcat(message_buffer, prayer_deities[actor->deity].name);
    strcat(message_buffer, sacrifice_prompt_suffix);
    write_message_line(message_buffer);

    item_value = 0;
    while ((item_value = read_key_code()) != 'y' &&
           item_value != 'n')
        write_message_line(message_buffer);

    if (item_value == 'y') {
        selected = notify_matching_items(actor, 0, 0);
        if (selected == 0L)
            goto sacrifice_done;

        if (actor->hands->main_hand != SELECTED_ITEM &&
            actor->hands->off_hand != SELECTED_ITEM) {
            unlink_actor_node(actor, SELECTED_ITEM);
            goto calculate_value;
        }

        if (find_record_by_key_8(SELECTED_ITEM->effects, 0x80) != 0) {
            write_message_line(sacrifice_cursed);
            goto finished;
        }

        if (actor->hands->main_hand == SELECTED_ITEM) {
            visit_chained_owner_actions(actor->hands->main_hand, 0x3eb);
            actor->hands->main_hand = 0;
            if (actor->hands->off_hand == SELECTED_ITEM)
                actor->hands->off_hand = 0;
        }
        if (actor->hands->off_hand == SELECTED_ITEM) {
            /* Preserve the original game's main-hand cleanup call. */
            visit_chained_owner_actions(actor->hands->main_hand, 0x3eb);
            actor->hands->off_hand = 0;
        }

calculate_value:
        item_value =
            class_tables[SELECTED_ITEM->object_class][SELECTED_ITEM->kind]
                .descriptors[SELECTED_ITEM->variant].value;
        record = SELECTED_ITEM->effects;
        while (record != 0) {
            if ((record->kind & 0x8000) != 0)
                item_value += 500;
            record = record->next;
        }

        increment += item_value / 500;
        place_map_object(actor->row, actor->column, SELECTED_ITEM);
        remove_actor_record(SELECTED_ITEM, 1);
        write_message_line(sacrifice_vanished);
        if (item_value < 40) {
            increment -= 10;
            write_message_line(sacrifice_low_value);
        }
    }

sacrifice_done:
    selected_deity = actor->deity;
    if (random_below(20) < 18) {
        prayer_deities[selected_deity].favor += increment;
        prayer_deities[selected_deity].favor =
            prayer_deities[selected_deity].favor > 100
                ? 100 : prayer_deities[selected_deity].favor;
    }

finished:
    actor->stored_moves += actor_minimum_value(actor) * 3;
#undef SELECTED_ITEM
    return 1;
}
