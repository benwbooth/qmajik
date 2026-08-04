#include "gstate.h"
/* Small action and selection routines recovered from MAJIK.EXE. */

extern int play_sound_effect();
extern int write_message_line();

/* Item-record view (recomp/NAMING.md, item family); only the square
   bytes at +0x0d/+0x0e are read here. */
struct compact_position {
    struct compact_position far *next;     /* +0x00 chain link */
    struct compact_position far *previous; /* +0x04 backward link */
    unsigned int level;                    /* +0x08 clamped item level */
    unsigned char quality;                 /* +0x0a quality (0 = plain) */
    unsigned char appearance;              /* +0x0b copied from the descriptor */
    unsigned char grade;                   /* +0x0c copied from the descriptor */
    unsigned char row;                     /* +0x0d the square it lies on */
    unsigned char column;                  /* +0x0e */
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1721
extern int place_map_object();
#endif
extern int visit_chained_owner_actions(void far *owner, int wanted_kind);

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1721
/* Play sound 4, place the object on the map at the position's square,
   and run its kind-0x419 chained actions. */
int apply_mode_four_action(void far *owner,
                           struct compact_position far *position)
{
    play_sound_effect(4);
    place_map_object(position->row, position->column, owner);
    visit_chained_owner_actions(owner, 0x419);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
char message_0034[] = "it welds itself on, you are cursed!";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2f51
char message_0233[] = "you are still stuck in the web";
#endif

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_record \
    (*(void far * volatile far *)(QMAJIK_GAME_DATA_BASE + 309U))
/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define active_record \
    (*(void far * volatile far *)(QMAJIK_GAME_DATA_BASE + 323U))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
/* Cursed-equipment message: play sound 0x13 and, when the acting
   creature is the hero, announce the weld. */
int show_if_selected_record(void)
{
    play_sound_effect(0x13);
    if (selected_record == active_record)
        write_message_line(message_0034);
    return 0;
}
#endif

/* Creature-record view (catalog 3); only the banked turn credit at
   +0x24 is touched. */
struct accumulated_value {
    struct accumulated_value far *next;     /* +0x00 chain link */
    struct accumulated_value far *previous; /* +0x04 backward link */
    void far *effects;                      /* +0x08 the creature's effect chain */
    void far *leader;                       /* +0x0c band leader, when following one */
    void far *quarry;                       /* +0x10 what it has fixed on */
    void far *stats;                        /* +0x14 28-byte stats/kind block */
    void far *inventory;                    /* +0x18 pack chain */
    void far *slots;                        /* +0x1c sixteen equipment-slot pointers */
    int spare_words[2];                     /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                       /* +0x24 turn credit banked instead of acting */
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2f51
/* Web handler: announce when the stuck creature is the hero, then
   charge it a full move's worth of banked turn credit. */
int update_active_record_value(struct accumulated_value far *record)
{
    if (active_record == record)
        write_message_line(message_0233);
    record->stored_moves += actor_minimum_value(record);
    return 1;
}
#endif

extern int random_below();
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2844
/* Random turn for a scrambled actor (far pointer arrives as a word
   pair): six times in ten do nothing, otherwise walk one step in a
   random non-5 direction (5 = stand still). */
int choose_random_action(int actor_offset, int actor_segment)
{
    register int action;

    if (random_below(10) < 6)
        return 0;
    do {
    } while ((action = random_below(9)) == 5);
    return try_actor_direction_fallbacks(actor_offset, actor_segment, action);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x21b3
#ifndef QMAJIK_NATIVE_DATA_STAT
char message_04d7[] = "you feel protected";
#endif

/* Creature-record view (catalog 3); only the chase-ladder rank byte at
   +0x2f is read. */
struct selected_actor_record {
    struct selected_actor_record far *next;     /* +0x00 chain link */
    struct selected_actor_record far *previous; /* +0x04 backward link */
    void far *effects;                 /* +0x08 the creature's effect chain */
    void far *leader;                  /* +0x0c band leader, when following one */
    void far *quarry;                  /* +0x10 what it has fixed on */
    void far *stats;                   /* +0x14 28-byte stats/kind block */
    void far *inventory;               /* +0x18 pack chain */
    void far *slots;                   /* +0x1c sixteen equipment-slot pointers */
    int spare_words[2];                /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                  /* +0x24 turn credit banked instead of acting */
    unsigned char variant;             /* +0x26 variant template it was made from */
    unsigned char kind_index;          /* +0x27 creature-kind index */
    unsigned char level;               /* +0x28 level */
    unsigned char armour;              /* +0x29 armour byte */
    unsigned char shield;              /* +0x2a shield byte */
    unsigned char row;                 /* +0x2b the square it stands on */
    unsigned char column;              /* +0x2c */
    unsigned char state_flags;         /* +0x2d state bits */
    unsigned char glyph;               /* +0x2e display code */
    unsigned char temperament;         /* +0x2f chase-ladder rank (0 timid .. 6 wary) */
};

/* Pool-record header view (catalog 1); the magnitude word at +0x12. */
struct threshold_value_record {
    struct threshold_value_record far *next;     /* +0x00 chain link */
    struct threshold_value_record far *previous; /* +0x04 backward link */
    unsigned int kind;                 /* +0x08 record kind word */
    unsigned int handler;              /* +0x0a handler-table index (0x4E121) */
    unsigned int flags;                /* +0x0c flags word */
    unsigned int tag;                  /* +0x0e second identifier */
    unsigned int strength;             /* +0x10 strength word */
    int magnitude;                     /* +0x12 magnitude word */
};

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_actor \
    (*(struct selected_actor_record far * far *) \
      (QMAJIK_GAME_DATA_BASE + 309U))

/* Effect-total callback: when the acting creature ranks wary or above
   (temperament >= 6), add the protection record's magnitude, telling
   the hero when the protection is its own. */
int add_high_level_value(void far *candidate,
                         struct threshold_value_record far *record,
                         int value)
{
    if (selected_actor->temperament >= 6) {
        if (active_record == candidate)
            write_message_line(message_04d7);
        return record->magnitude + value;
    }
    return value;
}

/* Effect-total callback: the counterpart for acting creatures ranked
   3 or below on the chase ladder (temperament <= 3). */
int add_low_level_value(void far *candidate,
                        struct threshold_value_record far *record,
                        int value)
{
    if (selected_actor->temperament <= 3) {
        if (active_record == candidate)
            write_message_line(message_04d7);
        return record->magnitude + value;
    }
    return value;
}
#endif

#undef active_record
#undef selected_record
