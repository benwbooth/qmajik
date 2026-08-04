#include "gstate.h"
/* Actor population and placement recovered from MAJIK.EXE. */

/* Creature-record view (recomp/NAMING.md, catalog 3). */
struct spawn_actor {
    struct spawn_actor far *next;      /* +0x00 chain link */
    struct spawn_actor far *previous;  /* +0x04 backward link */
    void far *effects;                 /* +0x08 the creature's effect chain */
    void far *leader;                  /* +0x0c band leader, when following one */
    void far *quarry;                  /* +0x10 what it has fixed on */
    void far *stats;                   /* +0x14 28-byte stats/kind block */
    void far *inventory;               /* +0x18 pack chain */
    void far *slots;                   /* +0x1c sixteen equipment-slot pointers */
    int spare_words[2];                /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                  /* +0x24 turn credit; holds the next turn it acts */
};

/* Eight-byte grid entry (catalog 9); the creature slot at +0x02. */
struct spawn_cell {
    unsigned int floor_list;   /* +0x00 slot in the floor-list table (0x40ACA) */
    unsigned int creature;     /* +0x02 slot in the creature-list table (0x40ACE) */
    unsigned int record_list;  /* +0x04 slot in the record-list table (0x40AD2) */
    int terrain;               /* +0x06 the square's kind word */
};

typedef struct spawn_cell spawn_row[50];

/* Game-state block view (catalog 11); the fields this fragment reads. */
struct spawn_shared_state {
    char before_grid[0x108];                 /* view metrics, direction tables, images */
    spawn_row far *grid;                     /* +0x108 the 100x50 grid pointer (0x40678) */
    char before_clock[0x12];                 /* +0x10c view corners, wipe image */
    int game_clock;                          /* +0x11e the turn counter (0x4068E) */
    char before_acting[0x15];                /* +0x120 dungeon level, shown corners, queues */
    struct spawn_actor far *acting_creature; /* +0x135 creature whose turn is running (0x406A5) */
    int message_line;                        /* +0x139 which message line is next (0x406A9) */
    void far *screen_pointer;                /* +0x13b the drawn character grid (0x406AB) */
    struct spawn_actor far *creatures_alive; /* +0x13f head of the creature chain (0x406AF) */
    struct spawn_actor far *hero;            /* +0x143 the hero pointer (0x406B3) */
};

extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
#define spawn_shared \
    (*(struct spawn_shared_state far *)QMAJIK_GAME_DATA_BASE)
/* The creature-list table pointer at 0x40ACE (actor_detach_error + 4):
   one far pointer -- the creature standing there -- per slot.  The name
   is kept for the umbrella units that #undef it. */
#define spawn_terrain_definitions \
    (*(void far * far * far *)(&actor_detach_error + 4U))
extern int pick_map_target();
extern int write_message_line();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern struct spawn_actor far *create_spawn_actor(
    void far *kind, int variant, int strength);
#endif
extern int random_below(int limit);
extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();
extern int play_sound_effect();
extern int select_record_mode();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void prepare_spawn_coordinates(int far *row, int far *column);
#endif
extern int place_cell_payload();

/* Creature-record view (catalog 3); the summoned arrival. */
struct timed_effect_record {
    struct timed_effect_record far *next;     /* +0x00 chain link */
    struct timed_effect_record far *previous; /* +0x04 backward link */
    void far *effects;                 /* +0x08 the creature's effect chain */
    void far *leader;                  /* +0x0c band leader, when following one */
    void far *quarry;                  /* +0x10 what it has fixed on */
    void far *stats;                   /* +0x14 28-byte stats/kind block */
    void far *inventory;               /* +0x18 pack chain */
    void far *slots;                   /* +0x1c sixteen equipment-slot pointers */
    int spare_words[2];                /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                  /* +0x24 turn credit; holds the next turn it acts */
    unsigned char variant;             /* +0x26 variant template it was made from */
    unsigned char kind_index;          /* +0x27 creature-kind index */
    unsigned char level;               /* +0x28 level */
    unsigned char armour;              /* +0x29 armour byte */
    unsigned char shield;              /* +0x2a shield byte */
    unsigned char row;                 /* +0x2b the square it stands on */
    unsigned char column;              /* +0x2c */
};

/* Game-state block view (catalog 11), typed for the arrival record. */
struct timed_effect_shared_state {
    char before_clock[0x11e];                        /* block head through the images */
    int game_clock;                                  /* +0x11e the turn counter (0x4068E) */
    char before_acting[0x15];                        /* +0x120 dungeon level, shown corners */
    struct timed_effect_record far *acting_creature; /* +0x135 creature whose turn is running */
    int message_line;                                /* +0x139 which message line is next */
    void far *screen_pointer;                        /* +0x13b the drawn character grid */
    struct timed_effect_record far *creatures_alive; /* +0x13f head of the creature chain */
    struct timed_effect_record far *hero;            /* +0x143 the hero pointer */
};

#define timed_effect_shared \
    (*(struct timed_effect_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define timed_effect_text_buffer shared_message_buffer
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern struct class_object far *create_class_object();
#endif
extern int find_open_position();
extern int place_cell_payload();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
static char timed_effect_failed[] = "nothing arrives, WHEW!";
static char timed_effect_appears[] = "you feel the air displace";

/* Delayed arrival: make a class-7 creature at level 20+d10; announce
   it when the hero has a path to the acting creature's square; find an
   open square near there, set the newcomer hunting, schedule its first
   act one move ahead of the clock (charging the summoner a move too,
   unless the summoner is the hero), place it, and link it into the
   creatures-alive chain. */
int spawn_timed_context_effect(void)
{
    struct timed_effect_record far *record;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;

    record = create_class_object(7, -1, -1, random_below(10) + 0x14);
    if (record == 0) {
        strcpy(timed_effect_text_buffer, timed_effect_failed);
        write_message_line(timed_effect_text_buffer);
        goto finished;
    }

    if (path_reaches_coordinate(
            timed_effect_shared.hero,
            timed_effect_shared.acting_creature->row,
            timed_effect_shared.acting_creature->column) != 0)
        write_message_line(timed_effect_appears);

    row_pointer = &row;
    column_pointer = &column;
    *row_pointer = timed_effect_shared.acting_creature->row;
    *column_pointer = timed_effect_shared.acting_creature->column;
    find_open_position(row_pointer, column_pointer);

    select_record_mode(record, 1);
    record->stored_moves =
        actor_minimum_value(record) + timed_effect_shared.game_clock;
    if (timed_effect_shared.acting_creature != timed_effect_shared.hero)
        timed_effect_shared.acting_creature->stored_moves +=
            actor_minimum_value(timed_effect_shared.acting_creature);

    place_cell_payload(*row_pointer, *column_pointer, record);
    record->next = timed_effect_shared.creatures_alive;
    if (timed_effect_shared.creatures_alive != 0)
        record->next->previous = record;
    timed_effect_shared.creatures_alive = record;

finished:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x0f48
#ifdef QMAJIK_NATIVE_DATA_C0F48
#define missing_spawn_terrain_message ((char near *)&nd004 + 17381)
#else
static char missing_spawn_terrain_message[] = "missing spawn terrain";
#endif

/* Stock creatures of a kind: a negative request derives the count from
   strength/6 up to the fifty-creature cap and, when the hero is acting,
   picks a target square and fixes the hero's quarry on the creature
   standing there.  Each newcomer may lose a kind-0x8095 effect chain
   (even chance), starts hunting with the acting creature's quarry, is
   scheduled two turns ahead, placed on an open square near the target,
   and linked into the creatures-alive chain. */
int populate_actors(kind, strength, requested, row_argument, column_argument)
void far *kind;
int strength;
int requested;
int row_argument;
int column_argument;
{
    int far *row_address;
    int far *column_address;
    int row;
    int column;
    struct spawn_actor far *created;
    struct spawn_actor far *scan;
    void far *related;
    register int count;
    register int index;

    count = requested;
    row_address = &row;
    column_address = &column;
    row = row_argument;
    column = column_argument;

    if (count < 0) {
        count = 0;
        scan = spawn_shared.creatures_alive;
        while (scan != 0) {
            count++;
            scan = scan->next;
        }
        count = 50 - count;
        count = strength / 6 < count ? strength / 6 : count;
        if (count <= 0)
            return 0;

        if (spawn_shared.acting_creature == spawn_shared.hero) {
            pick_map_target(spawn_shared.hero,
                                     row_address, column_address);
            if (spawn_terrain_definitions
                    [spawn_shared.grid[*row_address]
                         [*column_address].creature] != 0) {
                spawn_shared.hero->quarry =
                    spawn_terrain_definitions
                        [spawn_shared.grid[*row_address]
                             [*column_address].creature];
            }
            else {
                write_message_line(missing_spawn_terrain_message);
                return 0;
            }
        }
    }
    else {
        row = row_argument;
        column = column_argument;
    }

    index = 0;
    while (index < count) {
        created = create_spawn_actor(kind, -1, strength);
        if (created != 0) {
            if (random_below(100) < 51) {
                if ((related = find_record_by_key_8(
                         created->effects, 0x8095)) != 0)
                    remove_actor_effect_chain(created, related);
            }
            play_sound_effect(13);
            select_record_mode(created, 1);
            created->stored_moves = spawn_shared.game_clock + 2;
            created->quarry = spawn_shared.acting_creature->quarry;
            prepare_spawn_coordinates(row_address, column_address);
            created->next = spawn_shared.creatures_alive;
            if (spawn_shared.creatures_alive != 0)
                created->next->previous = created;
            spawn_shared.creatures_alive = created;
            place_cell_payload(*row_address, *column_address, created);
        }
        index++;
    }
    return 1;
}
#endif
