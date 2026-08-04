#include "gstate.h"
/* Directional actor movement and collision handling recovered from MAJIK.EXE. */

/* Creature-record view (recomp/NAMING.md, catalog 3). */
struct moving_actor {
    struct moving_actor far *next;      /* +0x00 chain link */
    struct moving_actor far *previous;  /* +0x04 backward link */
    void far *effects;                  /* +0x08 the creature's effect chain */
    void far *leader;                   /* +0x0c band leader, when following one */
    struct moving_actor far *quarry;    /* +0x10 what it has fixed on */
    void far *stats;                    /* +0x14 28-byte stats/kind block */
    void far *inventory;                /* +0x18 pack chain */
    void far *slots;                    /* +0x1c sixteen equipment-slot pointers */
    int spare_words[2];                 /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 turn credit banked instead of acting */
    unsigned char variant;              /* +0x26 variant template it was made from */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    unsigned char level;                /* +0x28 level */
    unsigned char armour;               /* +0x29 armour byte */
    unsigned char shield;               /* +0x2a shield byte */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
};

/* Eight-byte grid entry (catalog 9). */
struct movement_cell {
    unsigned int floor_list;   /* +0x00 slot in the floor-list table (0x40ACA) */
    unsigned int creature;     /* +0x02 slot in the creature-list table (0x40ACE) */
    unsigned int record_list;  /* +0x04 slot in the record-list table (0x40AD2) */
    int terrain;               /* +0x06 the square's kind word; 3 = doorway */
};

typedef struct movement_cell movement_row[50];

/* Game-state block view (catalog 11); the fields this fragment reads. */
struct movement_shared_state {
    char before_direction_tables[0x10]; /* view metrics head of the block */
    int column_delta[10];               /* +0x10 per-direction column steps (0x40580) */
    int row_delta[10];                  /* +0x24 per-direction row steps (0x40594) */
    char before_grid[0xd0];             /* +0x38 map-showing flag, run/region images */
    movement_row far *map;              /* +0x108 the 100x50 grid pointer (0x40678) */
    char before_hero[0x37];             /* +0x10c clock, level, view corners, acting creature */
    struct moving_actor far *hero;      /* +0x143 the hero pointer (0x406B3) */
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
#define movement_column_delta ((int far *)(&nd000a - 20))
#define movement_row_delta ((int far *)(&nd000a))
#define movement_map \
    (*(movement_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define movement_hero \
    (*(struct moving_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
/* The floor-list table pointer stored at 0x40ACA: one far pointer (the
   square's floor chain head) per slot. */
#define movement_floor_lists \
    (*(unsigned long far * far *)&actor_detach_error)
extern int cell_accepts_object(int row, int column);
extern int cell_transmits_sight(int row, int column);
extern int random_below(int limit);
extern void far *find_record_by_key_8();
extern long find_visible_actor(int focus_row, int focus_column,
                                     int actor_row, int actor_column);
extern int play_sound_effect();
extern int detach_actor_from_cell();
extern int add_actor_to_cell();
extern int actor_minimum_value();
extern int inspect_current_cell();
extern int __abs__(int value);

/* Creature-record view with the band-leader pointer at +0x0c. */
struct ai_actor {
    struct ai_actor far *next;          /* +0x00 chain link */
    struct ai_actor far *previous;      /* +0x04 backward link */
    void far *effects;                  /* +0x08 the creature's effect chain */
    struct ai_actor far *leader;        /* +0x0c band leader it follows */
    struct ai_actor far *quarry;        /* +0x10 what it has fixed on */
    void far *stats;                    /* +0x14 28-byte stats/kind block */
    void far *inventory;                /* +0x18 pack chain */
    void far *slots;                    /* +0x1c sixteen equipment-slot pointers */
    int spare_words[2];                 /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 turn credit banked instead of acting */
    unsigned char variant;              /* +0x26 variant template it was made from */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    unsigned char level;                /* +0x28 level */
    unsigned char armour;               /* +0x29 armour byte */
    unsigned char shield;               /* +0x2a shield byte */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d state bits; 0x80 = no longer there */
};

/* Pool-record header view (catalog 1); the follow/wander effect. */
struct ai_tick_record {
    struct ai_tick_record far *next;     /* +0x00 chain link */
    struct ai_tick_record far *previous; /* +0x04 backward link */
    unsigned int kind;                   /* +0x08 record kind word */
    int handler;                         /* +0x0a handler-table index (0x4E121) */
    int flags;                           /* +0x0c flags word */
    int tag;                             /* +0x0e second identifier */
    int strength;                        /* +0x10 strength word */
    int magnitude;                       /* +0x12 magnitude; packs a goal square as
                                            row | column << 8 */
};

#ifdef QMAJIK_FREE_ACTOR_TRANSLATION_UNIT
#define npc_seek_or_despawn(actor, record)                              \
    release_bound_actor((struct actor_record far *)(actor),             \
                        (struct effect_record far *)(record))
#else
extern void npc_seek_or_despawn(struct ai_actor far *actor,
                                struct ai_tick_record far *record);
#endif
extern int direction_from_delta(int row_delta, int column_delta);

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
/* Turn tick of a follower's seek effect: act randomly while a kind-0x89
   (scrambled-movement) effect is attached; despawn/reseek when more
   than fifteen squares (squared distance 225) from the leader; switch
   the effect to handler 0x94 with magnitude 2 once a quarry is fixed;
   otherwise walk toward the goal square packed in the magnitude word. */
int npc_seek_wander_tick(struct ai_actor far *actor,
                         struct ai_tick_record far *record)
{
    register int target_row;
    register int target_column;

    if (find_record_by_key_8(actor->effects, 0x89) != 0)
        return choose_random_action(actor, record);

    if ((int)(((unsigned)actor->row - actor->leader->row) *
                  ((unsigned)actor->row - actor->leader->row) +
              ((unsigned)actor->column - actor->leader->column) *
                  ((unsigned)actor->column - actor->leader->column)) > 225) {
        npc_seek_or_despawn(actor, record);
        actor->stored_moves++;
        return 1;
    }

    if (actor->quarry != 0 &&
        (actor->quarry->state_flags & 0x80) != 0)
        actor->quarry = 0;

    if (actor->quarry != 0) {
        record->handler = 0x94;
        record->magnitude = 2;
        actor->stored_moves++;
        return 1;
    }

    if (record->magnitude != 0 && (actor->state_flags & 1) != 0) {
        target_row = record->magnitude & 0xff;
        target_column = record->magnitude >> 8;
        try_actor_direction_fallbacks(
            actor, direction_from_delta(target_row - actor->row,
                                        target_column - actor->column));
        if (actor->row == target_row && actor->column == target_column)
            record->magnitude = 0;
    } else {
        update_actor_rest(actor);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x127b
/* Walk an actor up to four steps in a direction: stop early beside its
   quarry (55% roll), give up at sight-blocking squares unless a
   kind-0x87 effect lets it pass a doorway (terrain 3), play sound 10
   when the moving actor is visible from the hero's square, and charge
   the move to the actor's banked turn credit.  When the hero moves,
   inspect the floor chain of the landing square. */
int move_actor_direction(struct moving_actor far *actor, int direction)
{
    unsigned long other;
    int step;
    int starting_row;
    int starting_column;
    register int row;
    register int column;

    column = actor->column;
    row = actor->row;
    starting_column = column;
    starting_row = row;

    for (step = 0; step < 4; ++step) {
        if (cell_accepts_object(row, column) != 0) {
            starting_row = row;
            starting_column = column;
            if (movement_hero != actor &&
                actor->quarry != 0 &&
                __abs__((int)actor->quarry->row - row) <= 1 &&
                __abs__((int)actor->quarry->column - column) <= 1 &&
                random_below(20) < 11)
                break;
        }

        column = movement_column_delta[direction] + column;
        row = movement_row_delta[direction] + row;
        if (cell_transmits_sight(row, column) != 0)
            continue;

        if (movement_map[row][column].terrain != 3 ||
            find_record_by_key_8(actor->effects, 0x87) == 0) {
            if (step == 0 && movement_hero != actor)
                return 0;

            if (random_below(20) < 11 &&
                find_visible_actor(
                    movement_hero->row,
                    movement_hero->column,
                    actor->row, actor->column) != 0)
                play_sound_effect(10);

            detach_actor_from_cell(actor);
            add_actor_to_cell(starting_row, starting_column, actor);
            actor->stored_moves += actor_minimum_value(actor);
            if (movement_hero != actor)
                return 1;

            if ((other = movement_floor_lists[
                     movement_map[row][column].floor_list]) == 0)
                return 1;
            inspect_current_cell(other, 1L);
            return 1;
        }
    }

    if (cell_accepts_object(row, column) == 0) {
        row = starting_row;
        column = starting_column;
    }
    detach_actor_from_cell(actor);
    add_actor_to_cell(row, column, actor);

    if (random_below(20) < 11 &&
        find_visible_actor(
            movement_hero->row,
            movement_hero->column,
            actor->row, actor->column) != 0)
        play_sound_effect(10);

    if (movement_hero == actor) {
        if ((other = movement_floor_lists[
                 movement_map[row][column].floor_list]) != 0)
            inspect_current_cell(other, 1L);
    }
    actor->stored_moves += actor_minimum_value(actor);
    return 1;
}
#endif

#undef movement_floor_lists
#undef movement_hero
#undef movement_map
#undef movement_row_delta
#undef movement_column_delta
