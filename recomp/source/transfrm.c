#include "gstate.h"
/* Full-moon creature transformation recovered from MAJIK.EXE. */

/* Partial view of the 28-byte creature stats block (recomp/NAMING.md). */
struct transformation_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];         /* +0x00 working copies of the six stats */
    unsigned char strength;             /* +0x06 first base stat */
    unsigned char other_base_stats[5];  /* +0x07 the remaining base stats */
    unsigned char to_hit;               /* +0x0c seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d eighth stat, damage in combat */
    char before_pace[0x0b];             /* +0x0e hit points through pace_now — unread here */
    unsigned char pace;                 /* +0x19 pace trait */
};

/* Creature-record view of a transformation candidate (recomp/NAMING.md). */
struct transformation_actor {
    struct transformation_actor far *next;      /* +0x00 chain link */
    struct transformation_actor far *previous;  /* +0x04 backward link */
    void far *effects;                  /* +0x08 the creature's effect chain */
    void far *owner;                    /* +0x0c the creature it serves */
    struct transformation_actor far *quarry;    /* +0x10 what it has fixed on */
    struct transformation_stats far *stats;     /* +0x14 the stats block above */
    char before_kind_index[0x0f];       /* +0x18 inventory, slots, spare words, stored
                                           moves, variant — unread here */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e set to 0x61 by the change */
};

/* Effect-record view; the magnitude word at +0x12 names the change. */
struct transformation_record {
    char before_magnitude[0x12];        /* links and header words — unread here */
    int magnitude;                      /* +0x12 0x1b marks an already-changed creature */
};

/* Game-state block view: the level, the creature list and the hero. */
struct transformation_shared_state {
    char before_dungeon_level[QMAJIK_DUNGEON_LEVEL_OFFSET];   /* the game-state block head — unread here */
    int dungeon_level;                  /* +0x120 the change gets likelier with depth */
    char before_creatures[0x1d];        /* +0x122 through the screen grid — unread here */
    struct transformation_actor far *creatures; /* +0x13f head of the creature list */
    struct transformation_actor far *hero;      /* +0x143 the hero pointer */
};

#define shared_transformation_state \
    (*(struct transformation_shared_state *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define transformation_message_buffer shared_message_buffer
extern void far *find_record_by_kind(void far *effects, int kind);
extern int random_below(int limit);
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern char far *describe_related_owner();
extern int sprintf();
extern int write_message_line();
extern void prepend_effect_record();
extern void set_record_state();

char transformation_format[] =
    "the %s gets hairier, faster and stronger!";

/* The full-moon pass, run from the calendar on day 15 past level ten.
   Each creature of kinds 0, 2, 13 or 14 not already changed (kind-0x1c
   effect of magnitude 0x1b) may change, dungeon-level times in a
   hundred: glyph 0x61, marker effects 0x1c/0x1b and 0x9c/1 attached,
   pace cut to a third plus one, damage, strength and to-hit doubled,
   quarry fixed on the hero, and mode 1 (hunting) selected. */
int transform_random_actors(void)
{
    struct transformation_actor far *actor;
    struct transformation_record far *record;

    if (shared_transformation_state.dungeon_level >= 10) {
        actor = shared_transformation_state.creatures;
        while (actor != 0) {
            if (((record = (struct transformation_record far *)
                     find_record_by_kind(actor->effects, 0x1c))
                     == 0 || record->magnitude != 0x1b) &&
                (actor->kind_index == 0 || actor->kind_index == 2 ||
                 actor->kind_index == 13 || actor->kind_index == 14) &&
                shared_transformation_state.hero != actor &&
                random_below(100) <=
                    shared_transformation_state.dungeon_level) {
                if (find_visible_actor(
                        shared_transformation_state.hero->row,
                        shared_transformation_state.hero->column,
                        actor->row, actor->column) != 0L) {
                    sprintf(
                        transformation_message_buffer,
                        transformation_format,
                        describe_related_owner(actor));
                    write_message_line(
                        transformation_message_buffer);
                }

                actor->glyph = 0x61;
                prepend_effect_record(actor, 0x1c, 0, 0x1b, 0, 0);
                prepend_effect_record(actor, 0x9c, 0, 1, 0, 0);
                actor->stats->pace = actor->stats->pace / 3 + 1;
                actor->stats->damage = actor->stats->damage << 1;
                actor->stats->strength = actor->stats->strength << 1;
                actor->stats->to_hit = actor->stats->to_hit << 1;
                actor->quarry =
                    shared_transformation_state.hero;
                set_record_state(actor, 1);
            }
            actor = actor->next;
        }
    }
    return 0;
}
