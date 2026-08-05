#include "gstate.h"
/* Actor-appraisal command. Recovered from MAJIK.EXE. */
/* Uppercase-W actor appraisal action recovered from MAJIK.EXE. */

/* Head of the 28-byte stats block (catalog 4): the six working copies,
   then the first of the six base stats -- the one the carrying
   capacity derives from. */
struct action_wu_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];
    unsigned char strength;         /* +0x06 first of the six base stats */
};

/* Creature record (catalog 3). */
struct action_wu_actor {
    struct action_wu_actor far *next;
    struct action_wu_actor far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
    void far *owner;                /* +0x0c the creature it is tamed to */
    void far *quarry;               /* +0x10 */
    struct action_wu_stats far *stats;      /* +0x14 */
    void far *pack;                 /* +0x18 carried-inventory chain */
    void far *slots;                /* +0x1c equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];        /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;               /* +0x24 action cost accumulator */
    unsigned char variant;          /* +0x26 */
    unsigned char kind_index;       /* +0x27 */
    unsigned char level;            /* +0x28 */
    unsigned char armour;           /* +0x29 */
    unsigned char shield;           /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
};

/* Grid entry (catalog 9): word indexes into the list tables. */
typedef qmajik_index_cell action_wu_map_row[QMAJIK_MAP_COLUMNS];

/* Game-state view (catalog 11). */
struct action_wu_shared {
    char game_state_head[QMAJIK_GRID_POINTER_OFFSET];
    action_wu_map_row far *map;     /* +0x108 grid pointer */
};

extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define sight_shared \
    (*(struct action_wu_shared far *)QMAJIK_GAME_DATA_BASE)
#define sight_actor_lists \
    (*(struct action_wu_actor far * far * far *) \
          (&floor_list_table + 4U))
#define hero \
    (*(struct action_wu_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define message_buffer shared_message_buffer

#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
extern int pick_map_target(struct action_wu_actor far *actor,
                           unsigned int far *row,
                           unsigned int far *column);
#endif
extern int find_visible_actor(int start_row, int start_column,
                              int target_row, int target_column);
extern int actor_weight(struct action_wu_actor far *actor);
extern int total_actor_effect(struct action_wu_actor far *actor,
                              int tag, int base);
extern int sprintf(char far *destination, char far *format, ...);
extern int write_message_line(char far *message);

#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define action_wu_no_monster ((char near *)&item_command_data + 785)
#define action_wu_weight ((char near *)&item_command_data + 812)
#define action_wu_capacity ((char near *)&item_command_data + 829)
#else
static char action_wu_no_monster[] = "can't see a monster there!";
static char action_wu_weight[] = "he weighs %d lbs";
static char action_wu_capacity[] = "he can carry %d lbs";
#endif

/* The W command: pick a square with the map cursor and appraise the
   creature standing there. Nothing there, or no line of sight from the
   hero, complains; otherwise its weight is reported, then a carrying
   capacity of ten pounds per point of strength (tag-0x406 effects over
   the first base stat) plus fifty. Never costs a turn. */
int appraise_actor(struct action_wu_actor far *actor)
{
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;
    struct action_wu_actor far *target;
    register int displayed_measurement;

    row_pointer = &row;
    column_pointer = &column;
    row = actor->row;
    column = actor->column;
    if (pick_map_target(actor, row_pointer, column_pointer) != 0) {
        target = sight_actor_lists[
            sight_shared.map[*row_pointer][*column_pointer].creature];
        if (target == 0 ||
            find_visible_actor(hero->row, hero->column,
                               target->row, target->column) == 0) {
            write_message_line(action_wu_no_monster);
        } else {
            displayed_measurement = actor_weight(target);
            sprintf(message_buffer, action_wu_weight, displayed_measurement);
            write_message_line(message_buffer);
            displayed_measurement = total_actor_effect(target, QMAJIK_TAG_STRENGTH,
                                       target->stats->strength) * 10 + 50;
            sprintf(message_buffer, action_wu_capacity, displayed_measurement);
            write_message_line(message_buffer);
        }
    }
    return 0;
}

#undef message_buffer
#undef hero
#undef sight_actor_lists
#undef sight_shared
