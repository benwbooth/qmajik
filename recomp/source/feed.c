#include "gstate.h"
/* Food consumption and hunger-state update recovered from MAJIK.EXE. */

/* Item record (catalog 6). */
struct feeding_item {
    struct feeding_item far *next;
    struct feeding_item far *previous;
    int level;                      /* +0x08 the clamped level the factory fills */
    unsigned char quality;          /* +0x0a */
    unsigned char appearance;       /* +0x0b */
    unsigned char grade;            /* +0x0c */
    unsigned char row;              /* +0x0d the square it lies on */
    unsigned char column;           /* +0x0e */
    unsigned char variant;          /* +0x0f indexes the kind's descriptors */
    unsigned int flags;             /* +0x10 */
    unsigned char kind;             /* +0x12 kind within the class table */
    unsigned char class;            /* +0x13 which class table */
};

/* 33-byte variant descriptor (catalog 7): for food, the word at +0x04
   is the nutrition added to the eater's hunger record. */
struct feeding_descriptor {
    char descriptor_head[4];        /* +0x00 purpose not recovered */
    int nutrition;                  /* +0x04 */
    char descriptor_tail[27];       /* +0x06 dice, rank, pointers, flags (catalog 7) */
};

/* 11-byte kind entry within a class table (catalog 7): the far pointer
   at +0x05 opens the kind's variant descriptors. */
struct feeding_kind_entry {
    char kind_head[5];
    struct feeding_descriptor far *descriptors;    /* +0x05 */
    char rank_flags[2];             /* +0x09 rank flags word */
};

/* Creature record head (catalog 3). */
struct feeding_actor {
    struct feeding_actor far *next;
    struct feeding_actor far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
};

/* Effect record: the kind-0x59 hunger record keeps the eater's
   fullness in its magnitude word. */
struct feeding_record {
    struct feeding_record far *next;
    struct feeding_record far *previous;
    unsigned int kind;              /* +0x08 searched by find_record_by_kind */
    unsigned int handler;           /* +0x0a */
    unsigned int flags;             /* +0x0c */
    unsigned int tag;               /* +0x0e */
    unsigned int strength;          /* +0x10 */
    int fullness;                   /* +0x12 magnitude */
};

/* Grid entry (catalog 9): word indexes into the list tables. */
typedef qmajik_index_cell feeding_map_row[QMAJIK_MAP_COLUMNS];

/* Game-state view (catalog 11). */
struct feeding_shared_state {
    char game_state_head[QMAJIK_GRID_POINTER_OFFSET];
    feeding_map_row far *map;               /* +0x108 grid pointer */
    char view_and_event_state[0x37];        /* +0x10c view corner, clock, events ... */
    struct feeding_actor far *hero;         /* +0x143 the hero pointer */
};

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
#define feeding_shared \
    (*(struct feeding_shared_state far *)QMAJIK_GAME_DATA_BASE)
/* The creature lists at 0x4_0ACE. */
#define feeding_creature_lists \
    (*(struct feeding_actor far * far * far *)(&floor_list_table + 4U))
/* Per-class kind-table pointers (the class-table region at 0x4_4C67). */
#define feeding_class_tables \
    ((struct feeding_kind_entry far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern void far *find_record_by_kind();
extern int write_message_line(char far *message);
extern int play_sound_effect(qmajik_sound_effect mode);
extern int random_below(int limit);
extern int destroy_actor();
extern void far *prepend_effect_record();

#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define player_less_hungry ((char near *)&item_command_data + 179)
#define actor_less_hungry ((char near *)&item_command_data + 199)
#define player_chokes ((char near *)&item_command_data + 217)
#define actor_chokes ((char near *)&item_command_data + 242)
#define heimlich_message ((char near *)&item_command_data + 266)
#define player_coughs ((char near *)&item_command_data + 285)
#define actor_coughs ((char near *)&item_command_data + 307)
#define player_bloated ((char near *)&item_command_data + 329)
#define actor_bloated ((char near *)&item_command_data + 366)
#define player_stuffed ((char near *)&item_command_data + 380)
#define actor_stuffed ((char near *)&item_command_data + 396)
#else
static char player_less_hungry[] = "you are less hungry";
static char actor_less_hungry[] = "it is less hungry";
static char player_chokes[] = "you choke over your food";
static char actor_chokes[] = "it chokes over its food";
static char heimlich_message[] = "Who's Heimlich...?";
static char player_coughs[] = "you cough up the food";
static char actor_coughs[] = "it coughs up the food";
static char player_bloated[] = "you are bloated from self-indulgence";
static char actor_bloated[] = "it is bloated";
static char player_stuffed[] = "you are stuffed";
static char actor_stuffed[] = "it is stuffed";
#endif

/* Handler: digest a bite. The food descriptor's nutrition raises the
   fullness of the eater's kind-0x59 hunger record. Past 600 the eater
   chokes -- fatal on four rolls in ten (returning 1), coughed up
   otherwise; past 500 it is bloated, gaining the kind-0x81 abuse
   marker (tag 0x3fe, handler 0x86) if absent and a magnitude-1
   tag-0x418 pace effect; past 400 it is merely stuffed. */
int feed_actor(struct feeding_item far *item)
{
    struct feeding_actor far *actor;
    struct feeding_record far *hunger;
    struct feeding_descriptor far *food;

    actor = feeding_creature_lists[
        feeding_shared.map[item->row][item->column].creature];
    hunger = find_record_by_kind(actor->effects, 0x59);
    food = feeding_class_tables[item->class][item->kind].descriptors;
    food = food + item->variant;
    hunger->fullness += food->nutrition;

    if (feeding_shared.hero == actor)
        write_message_line(player_less_hungry);
    else
        write_message_line(actor_less_hungry);

    if (hunger->fullness > 600) {
        play_sound_effect(QMAJIK_SOUND_PULSES_THREE);
        if (feeding_shared.hero == actor)
            write_message_line(player_chokes);
        else
            write_message_line(actor_chokes);

        if (random_below(10) < 4) {
            write_message_line(heimlich_message);
            destroy_actor(actor);
            return 1;
        }
        if (feeding_shared.hero == actor)
            write_message_line(player_coughs);
        else
            write_message_line(actor_coughs);
    } else if (hunger->fullness > 500) {
        if (feeding_shared.hero == actor)
            write_message_line(player_bloated);
        else
            write_message_line(actor_bloated);

        if (find_record_by_kind(actor->effects, 0x81) == 0)
            prepend_effect_record(actor, 0x81, 0, 1, QMAJIK_TAG_PRE_ACTION_PHASE, 0x86);
        prepend_effect_record(actor, 0x81, 0, 1, QMAJIK_TAG_PACE, 0);
    } else if (hunger->fullness > 400) {
        if (feeding_shared.hero == actor)
            write_message_line(player_stuffed);
        else
            write_message_line(actor_stuffed);
    }
    return 0;
}
