#include "qapi.h"
#include "gstate.h"
/* Hunger-state progression recovered from MAJIK.EXE. */

enum hunger_rule {
    HUNGER_TICK_ROLL_FACES = 20,
    HUNGER_TICK_ROLL_UNDER = 9,
    HUNGER_STARVING_THRESHOLD = 10,
    HUNGER_FAMISHED_THRESHOLD = 40,
    HUNGER_VERY_HUNGRY_THRESHOLD = 60,
    HUNGER_HUNGRY_THRESHOLD = 100,
    HUNGER_FAMISHED_MESSAGE_ROLL_UNDER = 11,
    HUNGER_WEAK_MESSAGE_ROLL_UNDER = 16,
    HUNGER_MILD_MESSAGE_ROLL_AT_LEAST = 17,
    HUNGER_BOND_ESCAPE_ROLL_UNDER = 2,
    HUNGER_STARVATION_DAMAGE = 1,
    HUNGER_ABUSE_EFFECT_HANDLER = 134
};

/* The hero far pointer at DGROUP+0x143 (0x4_06B3). */
#define fungus_hero shared_game_state.hero
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int destroy_actor();
#endif
#ifndef __clang__
extern void blink_map_position(unsigned char glyph, int row, int column);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void release_bound_actor(qmajik_actor far *actor,
                                void far *record);
#endif
#ifndef __clang__
extern void far *prepend_effect_record();
#endif

/* Hunger messages for the player and for a tame monster; the fungus_
   prefix is historical (see hunger_progression_turn). */
#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define fungus_dead_player ((char near *)&item_command_data + 445)
#define fungus_dead_owner ((char near *)&item_command_data + 465)
#define fungus_low_player ((char near *)&item_command_data + 500)
#define fungus_low_owner ((char near *)&item_command_data + 526)
#define fungus_growing_player ((char near *)&item_command_data + 565)
#define fungus_growing_owner ((char near *)&item_command_data + 582)
#define fungus_spreading_player ((char near *)&item_command_data + 612)
#define fungus_spreading_owner ((char near *)&item_command_data + 637)
#define fungus_high_player ((char near *)&item_command_data + 675)
#define fungus_high_owner ((char near *)&item_command_data + 695)
#define fungus_final_player ((char near *)&item_command_data + 728)
#define fungus_final_owner ((char near *)&item_command_data + 743)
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
int hunger_progression_turn(qmajik_actor far *actor,
                            qmajik_pool_record far *hunger)
{
    qmajik_pool_record far *record;

    if (hunger != 0 && hunger->magnitude > 0) {
        if (random_below(HUNGER_TICK_ROLL_FACES) >= HUNGER_TICK_ROLL_UNDER)
            return 0;
        --hunger->magnitude;
    }

    if (hunger->magnitude < HUNGER_STARVING_THRESHOLD) {
        actor->stats->hit_points =
            actor->stats->hit_points - HUNGER_STARVATION_DAMAGE;
        if (actor->stats->hit_points < 0) {
            if (fungus_hero == actor) {
                write_message_line(fungus_dead_player);
            } else if (actor->leader != 0 &&
                       actor->leader == fungus_hero) {
                write_message_line(fungus_dead_owner);
            }
            destroy_actor(actor);
            return 1;
        }

        if (fungus_hero == actor) {
            write_message_line(fungus_low_player);
            return 0;
        }
        if (actor->leader == 0 || actor->leader != fungus_hero)
            return 0;
        write_message_line(fungus_low_owner);
        blink_map_position('+', actor->row, actor->column);
        if (random_below(HUNGER_TICK_ROLL_FACES) >=
            HUNGER_BOND_ESCAPE_ROLL_UNDER)
            return 0;
        record = find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_FOLLOWER_POSITION);
        release_bound_actor(actor, record);
    } else if (hunger->magnitude < HUNGER_FAMISHED_THRESHOLD) {
        if (random_below(HUNGER_TICK_ROLL_FACES) <
            HUNGER_FAMISHED_MESSAGE_ROLL_UNDER)
            return 0;
        if (fungus_hero == actor) {
            write_message_line(fungus_growing_player);
        } else if (actor->leader != 0 &&
                   actor->leader == fungus_hero) {
            write_message_line(fungus_growing_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }

        if (random_below(HUNGER_TICK_ROLL_FACES) <
            HUNGER_WEAK_MESSAGE_ROLL_UNDER)
            return 0;
        if (fungus_hero == actor) {
            write_message_line(fungus_spreading_player);
        }
        if (actor->leader != 0 &&
            actor->leader == fungus_hero) {
            write_message_line(fungus_spreading_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }

        if ((record = find_record_by_kind(
                 actor->effects, QMAJIK_EFFECT_FOLLOWER_BOND)) == 0)
            record = prepend_effect_record(
                actor, QMAJIK_EFFECT_FOLLOWER_BOND, 0, 1,
                QMAJIK_TAG_PRE_ACTION_PHASE, HUNGER_ABUSE_EFFECT_HANDLER);
        record = prepend_effect_record(
            actor, QMAJIK_EFFECT_FOLLOWER_BOND, 0, -1,
            QMAJIK_TAG_STRENGTH, 0);
    } else if (hunger->magnitude < HUNGER_VERY_HUNGRY_THRESHOLD) {
        if (random_below(HUNGER_TICK_ROLL_FACES) >=
            HUNGER_MILD_MESSAGE_ROLL_AT_LEAST) {
            if (fungus_hero == actor) {
                write_message_line(fungus_high_player);
            } else if (actor->leader != 0 &&
                       actor->leader == fungus_hero) {
                write_message_line(fungus_high_owner);
                blink_map_position(actor->glyph, actor->row,
                                   actor->column);
            }
        }
    } else if (hunger->magnitude < HUNGER_HUNGRY_THRESHOLD &&
               random_below(HUNGER_TICK_ROLL_FACES) >=
                   HUNGER_MILD_MESSAGE_ROLL_AT_LEAST) {
        if (fungus_hero == actor) {
            write_message_line(fungus_final_player);
        } else if (actor->leader != 0 &&
                   actor->leader == fungus_hero) {
            write_message_line(fungus_final_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }
    }
    return 0;
}
