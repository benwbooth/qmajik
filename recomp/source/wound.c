#include "qapi.h"
#include "gstate.h"
/* Escalating pool-immersion wound handling recovered from MAJIK.EXE. */

/* Contextual name for the canonical pool-depth effect. */
typedef qmajik_effect_record wound_source;

enum pool_immersion_rule {
    POOL_DEPTH_TIER_DIVISOR = 3,
    POOL_WET_FEET_TIER = 0,
    POOL_WET_KNEES_TIER = 1,
    POOL_WADING_TIER = 2,
    POOL_WADING_PACE_DIVISOR = 2,
    POOL_WADING_PACE_BASE = 1,
    POOL_SLIP_ROLL_FACES = 100,
    POOL_SLIP_DEXTERITY_SCALE = 2,
    POOL_IMMERSION_DAMAGE_BASE = 1
};

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
/* +0x143 is the hero pointer (0x4_06B3, catalog section 11). */
#define current_actor \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define wound_message_buffer ((char far *)shared_message_buffer)
#else
extern qmajik_actor far * far current_actor;
extern char far wound_message_buffer[];
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern void destroy_actor(qmajik_actor far *actor);
#endif

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#define wound_subject_prefix ((char near *)293)
#else
char wound_subject_prefix[] = "the ";
#endif
char wound_start_message[] = "you are in a pool!";
char wound_zero_message[] = "your feet get wet";
char wound_one_message[] = "your knees get wet";
char wound_two_message[] = "you wade through the pool";
char wound_two_player_message[] = "your feet slip out from under you!";
char wound_two_observer_message[] = " slips from sight in the pool";
char wound_large_player_message[] = "you are completely immersed, you try to breathe!";
char wound_large_observer_message[] = " is completely immersed";
char wound_death_player_message[] = "you drown!";
char wound_death_observer_message[] = " drowns!";
char wound_blocked_player_message[] = "fortunately you can breathe liquids!";

/* Standing in a pool: the depth in thirds picks the tier - wet feet,
   wet knees, wading (with a slip roll against stats_base[1], tag
   0x41e, that costs extra time), or full immersion.  Immersion drains
   hit points unless a kind-0x5d effect lets the actor breathe liquids,
   and going below zero drowns it.  Observer messages are shown when
   the hero has a straight path to the victim. */
int apply_pool_immersion(qmajik_actor far *actor,
                           wound_source far *source)
{
    if (current_actor == actor) {
        write_message_line(wound_start_message);
        play_sound_effect(QMAJIK_SOUND_HISS_TIMED);
    }

    switch (source->magnitude / POOL_DEPTH_TIER_DIVISOR) {
    case POOL_WET_FEET_TIER:
        if (current_actor == actor)
            write_message_line(wound_zero_message);
        break;

    case POOL_WET_KNEES_TIER:
        if (current_actor == actor)
            write_message_line(wound_one_message);
        break;

    case POOL_WADING_TIER:
        if (current_actor == actor)
            write_message_line(wound_two_message);

        actor->stored_moves +=
            pace_after_effects(actor) / POOL_WADING_PACE_DIVISOR +
            POOL_WADING_PACE_BASE;
        if (random_below(POOL_SLIP_ROLL_FACES) >
            total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                               actor->stats->base_stats[
                                   QMAJIK_AGILITY_BASE_STAT_INDEX]) *
                POOL_SLIP_DEXTERITY_SCALE) {
            if (current_actor == actor) {
                write_message_line(wound_two_player_message);
            } else if (can_see_coordinate(current_actor, actor->row,
                                               actor->column) != 0) {
                strcpy(wound_message_buffer,
                       (char far *)wound_subject_prefix);
                strcat(wound_message_buffer,
                       describe_related_owner(actor));
                strcat(wound_message_buffer,
                       wound_two_observer_message);
                write_message_line(wound_message_buffer);
            }
        }
        break;

    default:
        if (current_actor == actor) {
            write_message_line(wound_large_player_message);
        } else if (can_see_coordinate(current_actor, actor->row,
                                           actor->column) != 0) {
            strcpy(wound_message_buffer,
                   (char far *)wound_subject_prefix);
            strcat(wound_message_buffer, describe_related_owner(actor));
            strcat(wound_message_buffer, wound_large_observer_message);
            write_message_line(wound_message_buffer);
        }

        actor->stored_moves += pace_after_effects(actor);
        if (find_record_by_kind(
                actor->effects, QMAJIK_EFFECT_WATER_BREATHING) == 0) {
            actor->stats->hit_points -=
                source->magnitude / POOL_DEPTH_TIER_DIVISOR +
                POOL_IMMERSION_DAMAGE_BASE;
            if (actor->stats->hit_points < 0) {
                if (current_actor == actor) {
                    write_message_line(wound_death_player_message);
                } else if (can_see_coordinate(current_actor, actor->row,
                                                   actor->column) != 0) {
                    strcpy(wound_message_buffer,
                           (char far *)wound_subject_prefix);
                    strcat(wound_message_buffer,
                           describe_related_owner(actor));
                    strcat(wound_message_buffer,
                           wound_death_observer_message);
                    write_message_line(wound_message_buffer);
                }
                destroy_actor(actor);
                return 1;
            }
        } else if (current_actor == actor) {
            write_message_line(wound_blocked_player_message);
        }
        break;
    }
    return 0;
}

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#undef wound_message_buffer
#undef current_actor
#endif
