#include "gstate.h"
/* Hunger-state progression recovered from MAJIK.EXE. */

/* Head of the 28-byte stats block (catalog 4): starvation eats the
   current hit points at +0x10. */
struct fungus_stats {
    unsigned char stat_copy[6];
    unsigned char stats_base[6];
    unsigned char seventh_stat;     /* +0x0c to-hit in the combat formulas */
    unsigned char eighth_stat;      /* +0x0d damage in the combat formulas */
    unsigned int maximum_hit_points;/* +0x0e */
    int hit_points;                 /* +0x10 the panel's hits line */
};

/* Creature record (catalog 3). */
struct fungus_actor {
    struct fungus_actor far *next;
    struct fungus_actor far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
    void far *owner;                /* +0x0c the creature it is tamed to */
    void far *quarry;               /* +0x10 */
    struct fungus_stats far *stats; /* +0x14 */
    void far *pack;                 /* +0x18 carried-inventory chain */
    void far *slots;                /* +0x1c equipment-slot pointers */
    void far *spare_pointer;        /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 action cost accumulator */
    unsigned char variant;          /* +0x26 */
    unsigned char kind_index;       /* +0x27 */
    unsigned char level;            /* +0x28 */
    unsigned char armour;           /* +0x29 */
    unsigned char shield;           /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
    unsigned char state_flags;      /* +0x2d */
    unsigned char glyph;            /* +0x2e blinked over a suffering tame monster */
};

/* Effect record: the kind-0x59 hunger record, fullness in its
   magnitude word. */
struct fungus_source {
    struct fungus_source far *next;
    struct fungus_source far *previous;
    unsigned int kind;              /* +0x08 */
    unsigned int handler;           /* +0x0a */
    unsigned int flags;             /* +0x0c */
    unsigned int tag;               /* +0x0e */
    unsigned int strength;          /* +0x10 */
    int fullness;                   /* +0x12 magnitude */
};

/* The hero far pointer at DGROUP+0x143 (0x4_06B3). */
#define fungus_hero \
    (*(struct fungus_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
extern int random_below(int upper);
extern int write_message_line(char far *message);
extern int destroy_actor();
extern void blink_map_position(unsigned char glyph, int row, int column);
extern void far *find_record_by_kind();
extern void release_bound_actor(struct fungus_actor far *actor,
                                void far *record);
extern void far *prepend_effect_record();

/* Hunger messages for the player and for a tame monster; the fungus_
   prefix is historical (see hunger_progression_turn). */
#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define fungus_dead_player ((char near *)&nd007 + 445)
#define fungus_dead_owner ((char near *)&nd007 + 465)
#define fungus_low_player ((char near *)&nd007 + 500)
#define fungus_low_owner ((char near *)&nd007 + 526)
#define fungus_growing_player ((char near *)&nd007 + 565)
#define fungus_growing_owner ((char near *)&nd007 + 582)
#define fungus_spreading_player ((char near *)&nd007 + 612)
#define fungus_spreading_owner ((char near *)&nd007 + 637)
#define fungus_high_player ((char near *)&nd007 + 675)
#define fungus_high_owner ((char near *)&nd007 + 695)
#define fungus_final_player ((char near *)&nd007 + 728)
#define fungus_final_owner ((char near *)&nd007 + 743)
#else
char fungus_dead_player[] = "you starve to death";
char fungus_dead_owner[] = "your tame monster starves to death";
char fungus_low_player[] = "you are starving to death";
char fungus_low_owner[] = "your tame monster is starving to death";
char fungus_growing_player[] = "you are famished";
char fungus_growing_owner[] = "your tame monster is famished";
char fungus_spreading_player[] = "you are weak from hunger";
char fungus_spreading_owner[] = "your tame monster is weak from hunger";
char fungus_high_player[] = "you are very hungry";
char fungus_high_owner[] = "your tame monster is very hungry";
char fungus_final_player[] = "you are hungry";
char fungus_final_owner[] = "your tame monster is hungry";
#endif

/* Handler: hunger progression for one creature turn (the public keeps
   its historical yellow-fungus name; every path is about starvation).
   Positive fullness ticks down on nine rolls in twenty, else nothing
   happens. Under 10 the creature starves: hit points drain, and death
   destroys it (returning 1); a starving tame monster may also shed its
   kind-0x58 bond (one roll in ten). Under 40 it is famished, then weak
   -- gaining the kind-0x81 abuse marker if absent and a magnitude -1
   tag-0x406 strength effect; under 60 very hungry; under 100 merely
   hungry. A suffering tame monster's square blinks its glyph ('+' when
   starving). */
int hunger_progression_turn(struct fungus_actor far *actor,
                           struct fungus_source far *hunger)
{
    void far *record;

    if (hunger != 0 && hunger->fullness > 0) {
        if (random_below(20) >= 9)
            return 0;
        --hunger->fullness;
    }

    if (hunger->fullness < 10) {
        actor->stats->hit_points = actor->stats->hit_points - 1;
        if (actor->stats->hit_points < 0) {
            if (fungus_hero == actor) {
                write_message_line(fungus_dead_player);
            } else if (actor->owner != 0 &&
                       actor->owner == fungus_hero) {
                write_message_line(fungus_dead_owner);
            }
            destroy_actor(actor);
            return 1;
        }

        if (fungus_hero == actor) {
            write_message_line(fungus_low_player);
            return 0;
        }
        if (actor->owner == 0 || actor->owner != fungus_hero)
            return 0;
        write_message_line(fungus_low_owner);
        blink_map_position(0x2b, actor->row, actor->column);
        if (random_below(20) >= 2)
            return 0;
        record = find_record_by_kind(actor->effects, 0x58);
        release_bound_actor(actor, record);
    } else if (hunger->fullness < 40) {
        if (random_below(20) < 11)
            return 0;
        if (fungus_hero == actor) {
            write_message_line(fungus_growing_player);
        } else if (actor->owner != 0 &&
                   actor->owner == fungus_hero) {
            write_message_line(fungus_growing_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }

        if (random_below(20) < 16)
            return 0;
        if (fungus_hero == actor) {
            write_message_line(fungus_spreading_player);
        }
        if (actor->owner != 0 &&
            actor->owner == fungus_hero) {
            write_message_line(fungus_spreading_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }

        if ((record = find_record_by_kind(actor->effects, 0x81)) == 0)
            record = prepend_effect_record(actor, 0x81, 0, 1,
                                      0x3fe, 0x86);
        record = prepend_effect_record(actor, 0x81, 0, -1,
                                  0x406, 0);
    } else if (hunger->fullness < 60) {
        if (random_below(20) >= 17) {
            if (fungus_hero == actor) {
                write_message_line(fungus_high_player);
            } else if (actor->owner != 0 &&
                       actor->owner == fungus_hero) {
                write_message_line(fungus_high_owner);
                blink_map_position(actor->glyph, actor->row,
                                   actor->column);
            }
        }
    } else if (hunger->fullness < 100 && random_below(20) >= 17) {
        if (fungus_hero == actor) {
            write_message_line(fungus_final_player);
        } else if (actor->owner != 0 &&
                   actor->owner == fungus_hero) {
            write_message_line(fungus_final_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }
    }
    return 0;
}
