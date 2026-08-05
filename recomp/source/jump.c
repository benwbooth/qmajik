#include "gstate.h"
/* Actor jump action recovered from MAJIK.EXE. */

enum jump_layout {
    JUMP_SHARED_PREFIX_BYTES = 16,
    JUMP_DIRECTION_SLOT_COUNT = 10,
    JUMP_SHARED_TO_GRID_BYTES = 208,
    JUMP_SHARED_GRID_TO_HERO_BYTES = 55,
    JUMP_PREFIX_STORAGE_BYTES = 5,
    JUMP_TOWARDS_PLAYER_STORAGE_BYTES = 19,
    JUMP_SUFFIX_STORAGE_BYTES = 7
};

enum jump_rule {
    JUMP_DIRECTION_ROLL = 9,
    JUMP_STRENGTH_DIVISOR = 3,
    JUMP_TIRING_ROLL = 20,
    JUMP_TIRING_LIMIT = 3,
    JUMP_FUMBLE_ROLL = 100,
    JUMP_DEXTERITY_SCALE = 2,
    JUMP_MINOR_FUMBLE_LIMIT = 51,
    JUMP_MAJOR_FUMBLE_PENALTY = 2,
    JUMP_LIGHT_WEIGHT_LIMIT = 20,
    JUMP_MEDIUM_WEIGHT_LIMIT = 50,
    JUMP_HEAVY_WEIGHT_LIMIT = 100,
    JUMP_VERY_HEAVY_WEIGHT_LIMIT = 175,
    JUMP_MAXIMUM_WEIGHT = 250,
    JUMP_DISTANCE_SCALE = 20,
    JUMP_HEAVY_DISTANCE_PENALTY = 20,
    JUMP_VERY_HEAVY_DISTANCE_PENALTY = 40,
    JUMP_EXTREME_DISTANCE_PENALTY = 60,
    JUMP_MAP_DISTANCE_DIVISOR = 40,
    JUMP_DESTINATION_ROW_SHIFT = 8,
    JUMP_MOVEMENT_EFFECT = 11
};

#define JUMP_MOVEMENT_RECORD_ACTIVE 0x0001

/* Stats-block view (catalog section 4): the two base stats jumping reads. */
struct jump_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];
    unsigned char strength;         /* +0x06: stats_base[0]; sets the jump power (tag 0x406) */
    unsigned char resistance;       /* +0x07: stats_base[1]; the fumble roll (tag 0x41e) */
};

/* Partial view of a creature record (catalog section 3). */
struct jump_actor {
    struct jump_actor far *next;    /* +0x00: pool-record chain */
    struct jump_actor far *previous;/* +0x04 */
    void far *effects;              /* +0x08: the creature's effect chain */
    void far *owner;                /* +0x0c: the creature it serves, when recruited */
    struct jump_actor far *quarry;  /* +0x10: what it has fixed on; jumps aim at it */
    struct jump_stats far *stats;   /* +0x14: the 28-byte stats block */
    void far *inventory;            /* +0x18: carried-item list */
    void far *slots;                /* +0x1c: sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];
    int stored_moves;               /* +0x24: banked turn credit */
    unsigned char variant;          /* +0x26: variant template index */
    unsigned char kind_index;       /* +0x27: creature-kind index */
    unsigned char level;            /* +0x28 */
    unsigned char armour;           /* +0x29 */
    unsigned char shield;           /* +0x2a: read as a weight class here - heavier
                                       jumps shorter, 250 and over not at all */
    unsigned char row;              /* +0x2b: the square it stands on */
    unsigned char column;           /* +0x2c */
    unsigned char state_flags;      /* +0x2d */
    unsigned char glyph;            /* +0x2e */
    unsigned char temperament;      /* +0x2f: chase-ladder rank */
    unsigned char modes;            /* +0x30: flying and another mode both
                                       suppress jumping */
};

/* Pool-record view: only the flags word at +0x0c is touched. */
struct jump_record {
    struct jump_record far *next;   /* +0x00 */
    struct jump_record far *previous;/* +0x04 */
    int kind;                       /* +0x08: record kind */
    int handler;                    /* +0x0a */
    unsigned int flags;             /* +0x0c: active bit set for movement */
};

/* Grid entry, 8 bytes per map square (catalog section 9). */
struct jump_cell {
    unsigned int object_group;      /* +0x00: indexes the floor lists (0x4_0ACA) */
    unsigned int actor_group;       /* +0x02: indexes the creature lists (0x4_0ACE) */
    unsigned int field_group;       /* +0x04: indexes the record lists (0x4_0AD2) */
    unsigned int terrain_definition;/* +0x06: the position's kind word */
};

typedef struct jump_cell jump_row[QMAJIK_MAP_COLUMNS];

/* Game-state view (catalog section 11). */
struct jump_shared_state {
    char game_state_head[JUMP_SHARED_PREFIX_BYTES];
    int column_delta[JUMP_DIRECTION_SLOT_COUNT];
    int row_delta[JUMP_DIRECTION_SLOT_COUNT];
    char state_before_grid[JUMP_SHARED_TO_GRID_BYTES];
    jump_row far *map;              /* +0x108: grid pointer (0x4_0678) */
    char view_and_event_state[JUMP_SHARED_GRID_TO_HERO_BYTES];
    struct jump_actor far *hero;    /* +0x143: the hero pointer (0x4_06B3) */
};

#define jump_shared (*(struct jump_shared_state far *)QMAJIK_GAME_DATA_BASE)
typedef struct jump_actor far *jump_actor_pointer;
typedef jump_actor_pointer far *jump_actor_table;
extern unsigned char floor_list_table;
/* +4 is the creature list table at 0x4_0ACE (catalog section 9). */
#define jump_actor_groups \
    (*(jump_actor_table *)(&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#ifndef QMAJIK_NAV_TRANSLATION_UNIT
extern void update_actor_rest(struct jump_actor far *actor);
#endif
extern int random_below(int upper);
extern int direction_from_delta(int row_delta, int column_delta);
extern int total_actor_effect(struct jump_actor far *actor, int kind,
                              int statistic);
extern void offset_position(int row, int column,
                            int far *destination_row,
                            int far *destination_column,
                            int distance, int direction);
extern void far *make_record();
extern int insert_node_after();
extern void move_actor_along_line(struct jump_actor far *actor,
                                  struct jump_record far *record);
#ifndef QMAJIK_NAV_TRANSLATION_UNIT
extern int pace_after_effects(struct jump_actor far *actor);
#endif
extern char far shared_message_buffer[];
#define jump_message_buffer shared_message_buffer

#ifdef QMAJIK_NAVIGATION_SHARED_DATA
char jump_prefix[JUMP_PREFIX_STORAGE_BYTES];
char jump_towards_player[JUMP_TOWARDS_PLAYER_STORAGE_BYTES];
char jump_suffix[JUMP_SUFFIX_STORAGE_BYTES];
#else
static char jump_prefix[] = "the ";
static char jump_towards_player[] = " jumps towards you";
static char jump_suffix[] = " jumps";
#endif

/* Make an actor jump toward its quarry, or in a random noncentral direction
   while confused.  Flying actors and actors in the second jump-suppressing
   mode refuse the action; tired actors rest instead.  An occupied landing
   direction is allowed only when the occupant is the hero.

   Strength determines the initial jump power.  A failed dexterity check
   reduces it, carried weight converts it into movement displacement, and a
   tiring roll can attach the tired effect.  The primary movement record is
   followed by a destination record containing packed row and column values;
   move_actor_along_line consumes the pair. */
int update_actor_jump(struct jump_actor far *actor)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    struct jump_record far *record;
    struct jump_record far *secondary;
    int direction;
    register int displacement, jump_power;

    /* Preserve Turbo C's original SI/DI allocation without emitted code. */
    (void)sizeof(displacement = 0);

    if ((actor->modes & QMAJIK_CREATURE_LEVITATED) != 0)
        return 0;
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0)
        return 0;

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_TIRED) != 0) {
        update_actor_rest(actor);
        return 1;
    }

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        do {
            direction = random_below(JUMP_DIRECTION_ROLL);
        } while (direction == QMAJIK_DIRECTION_CENTER);
    } else {
        direction = direction_from_delta(
            (int)actor->quarry->row - (int)actor->row,
            (int)actor->quarry->column - (int)actor->column);
    }

    if (jump_actor_groups[
            jump_shared.map[(unsigned)actor->row +
                            jump_shared.row_delta[direction]]
                [(unsigned)actor->column +
                 jump_shared.column_delta[direction]].actor_group] != 0 &&
        jump_actor_groups[
            jump_shared.map[(unsigned)actor->row +
                            jump_shared.row_delta[direction]]
                [(unsigned)actor->column +
                 jump_shared.column_delta[direction]].actor_group] !=
            jump_shared.hero)
        return 0;

    if (find_visible_actor(
            jump_shared.hero->row,
            jump_shared.hero->column,
            actor->row, actor->column) != 0) {
        strcpy(jump_message_buffer, jump_prefix);
        strcat(jump_message_buffer, describe_related_owner(actor));
        if (actor->quarry == jump_shared.hero)
            strcat(jump_message_buffer, jump_towards_player);
        else
            strcat(jump_message_buffer, jump_suffix);
        play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
        write_message_line(jump_message_buffer);
    }

    jump_power = total_actor_effect(actor, QMAJIK_TAG_STRENGTH,
                                    actor->stats->strength) /
                 JUMP_STRENGTH_DIVISOR;
    if (random_below(JUMP_TIRING_ROLL) < JUMP_TIRING_LIMIT)
        prepend_effect_record(actor, QMAJIK_EFFECT_TIRED, 0, -1,
                              QMAJIK_TAG_STRENGTH, 0);

    if (random_below(JUMP_FUMBLE_ROLL) >
        total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                           actor->stats->resistance) *
            JUMP_DEXTERITY_SCALE) {
        if (random_below(JUMP_FUMBLE_ROLL) < JUMP_MINOR_FUMBLE_LIMIT)
            --jump_power;
        else
            jump_power -= JUMP_MAJOR_FUMBLE_PENALTY;
    }

    if (actor->shield < JUMP_LIGHT_WEIGHT_LIMIT)
        displacement = jump_power * JUMP_DISTANCE_SCALE +
                       JUMP_DISTANCE_SCALE;
    else if (actor->shield < JUMP_MEDIUM_WEIGHT_LIMIT)
        displacement = jump_power * JUMP_DISTANCE_SCALE;
    else if (actor->shield < JUMP_HEAVY_WEIGHT_LIMIT)
        displacement = jump_power * JUMP_DISTANCE_SCALE -
                       JUMP_HEAVY_DISTANCE_PENALTY;
    else if (actor->shield < JUMP_VERY_HEAVY_WEIGHT_LIMIT)
        displacement = jump_power * JUMP_DISTANCE_SCALE -
                       JUMP_VERY_HEAVY_DISTANCE_PENALTY;
    else if (actor->shield < JUMP_MAXIMUM_WEIGHT)
        displacement = jump_power * JUMP_DISTANCE_SCALE -
                       JUMP_EXTREME_DISTANCE_PENALTY;
    else
        displacement = 0;

    record = prepend_effect_record(actor, JUMP_MOVEMENT_EFFECT, 0,
                                   displacement, 0, 0);
    record->flags |= JUMP_MOVEMENT_RECORD_ACTIVE;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    offset_position(actor->row, actor->column,
                    row_pointer, column_pointer,
                    displacement / JUMP_MAP_DISTANCE_DIVISOR, direction);
    secondary = (struct jump_record far *)make_record(
        QMAJIK_EFFECT_FLIGHT_TARGET, 0,
        (destination_row << JUMP_DESTINATION_ROW_SHIFT) |
            destination_column,
        0, 0);
    insert_node_after(record, secondary);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, record);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
