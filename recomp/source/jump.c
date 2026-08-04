#include "gstate.h"
/* Actor jump action recovered from MAJIK.EXE. */

/* Stats-block view (catalog section 4): the two base stats jumping reads. */
struct jump_stats {
    unsigned char stat_copy[6];     /* +0x00: working copies of the six base stats */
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
    void far *slots_spare;          /* +0x20: cleared on reuse; no reader recovered */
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
    unsigned char modes;            /* +0x30: 0x10 = flying; 0x20 undocumented;
                                       either one refuses the jump */
};

/* Pool-record view: only the flags word at +0x0c is touched. */
struct jump_record {
    struct jump_record far *next;   /* +0x00 */
    struct jump_record far *previous;/* +0x04 */
    int kind;                       /* +0x08: 0x0b = the movement record */
    int handler;                    /* +0x0a */
    unsigned int flags;             /* +0x0c: bit 1 set on the movement record */
};

/* Grid entry, 8 bytes per map square (catalog section 9). */
struct jump_cell {
    unsigned int object_group;      /* +0x00: indexes the floor lists (0x4_0ACA) */
    unsigned int actor_group;       /* +0x02: indexes the creature lists (0x4_0ACE) */
    unsigned int field_group;       /* +0x04: indexes the record lists (0x4_0AD2) */
    unsigned int terrain_definition;/* +0x06: the position's kind word */
};

typedef struct jump_cell jump_row[50];

/* Game-state view (catalog section 11). */
struct jump_shared_state {
    char game_state_head[0x10];     /* fields before the step tables */
    int column_delta[10];           /* +0x10: per-direction column steps (0x4_0580) */
    int row_delta[10];              /* +0x24: per-direction row steps (0x4_0594) */
    char state_before_grid[0xd0];   /* +0x38: view geometry, messages, clocks ... */
    jump_row far *map;              /* +0x108: grid pointer (0x4_0678) */
    char view_and_event_state[0x37];/* +0x10c: view corner, clock, event queue ... */
    struct jump_actor far *hero;    /* +0x143: the hero pointer (0x4_06B3) */
};

#define jump_shared (*(struct jump_shared_state far *)QMAJIK_GAME_DATA_BASE)
typedef struct jump_actor far *jump_actor_pointer;
typedef jump_actor_pointer far *jump_actor_table;
extern unsigned char actor_detach_error;
/* +4 is the creature list table at 0x4_0ACE (catalog section 9). */
#define jump_actor_groups \
    (*(jump_actor_table *)(&actor_detach_error + 4U))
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
extern void far *create_word_record();
extern int insert_node_after();
extern void move_actor_along_line(struct jump_actor far *actor,
                                  struct jump_record far *record);
#ifndef QMAJIK_NAV_TRANSLATION_UNIT
extern int actor_minimum_value(struct jump_actor far *actor);
#endif
extern char far shared_message_buffer[];
#define jump_message_buffer shared_message_buffer

#ifdef QMAJIK_C2844_SHARED_DATA
char jump_prefix[5];
char jump_towards_player[19];
char jump_suffix[7];
#else
static char jump_prefix[] = "the ";
static char jump_towards_player[] = " jumps towards you";
static char jump_suffix[] = " jumps";
#endif

/* Monster jump: refused while flying (mode 0x10) or mode 0x20.  A tired
   (kind-0x97) actor rests instead.  The jump aims at the quarry, or in
   a random direction under a kind-0x89 confusion effect (5 = stand
   still, rerolled), and is refused when another creature (not the
   hero) holds the next square that way.  Distance comes from strength
   (tag 0x406) over three, docked one or two on a failed roll against
   stats_base[1] (tag 0x41e), scaled down by the weight class, and may
   tire the jumper (3 in 20 attaches kind 0x97).  The move itself is a
   kind-0x0b record of that magnitude plus a kind-0x3f record holding
   the packed row<<8|column destination, walked by
   move_actor_along_line. */
int update_actor_jump(struct jump_actor far *actor)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    struct jump_record far *record;
    struct jump_record far *secondary;
    int direction;
    register int displacement, resistance;

    /* Preserve Turbo C's original SI/DI allocation without emitted code. */
    (void)sizeof(displacement = 0);

    if ((actor->modes & 0x20) != 0)
        return 0;
    if ((actor->modes & 0x10) != 0)
        return 0;

    if (find_record_by_key_8(actor->effects, 0x97) != 0) {
        update_actor_rest(actor);
        return 1;
    }

    if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        do {
            direction = random_below(9);
        } while (direction == 5);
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
        play_sound_effect(6);
        write_message_line(jump_message_buffer);
    }

    resistance = total_actor_effect(actor, 0x406,
                                    actor->stats->strength) / 3;
    if (random_below(20) < 3)
        create_at_head_8(actor, 0x97, 0, -1, 0x406, 0);

    if (random_below(100) >
        total_actor_effect(actor, 0x41e,
                           actor->stats->resistance) * 2) {
        if (random_below(100) < 51)
            --resistance;
        else
            resistance -= 2;
    }

    if (actor->shield < 20)
        displacement = resistance * 20 + 20;
    else if (actor->shield < 50)
        displacement = resistance * 20;
    else if (actor->shield < 100)
        displacement = resistance * 20 - 20;
    else if (actor->shield < 175)
        displacement = resistance * 20 - 40;
    else if (actor->shield < 250)
        displacement = resistance * 20 - 60;
    else
        displacement = 0;

    record = create_at_head_8(actor, 0x0b, 0, displacement, 0, 0);
    record->flags |= 1;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    offset_position(actor->row, actor->column,
                    row_pointer, column_pointer,
                    displacement / 40, direction);
    secondary = (struct jump_record far *)create_word_record(
        0x3f, 0, (destination_row << 8) | destination_column, 0, 0);
    insert_node_after(record, secondary);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, record);
    actor->stored_moves += actor_minimum_value(actor);
    return 1;
}
