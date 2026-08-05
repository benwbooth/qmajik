#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Experience-level draining and player-stat loss recovered from MAJIK.EXE. */

enum level_drain_rule {
    LEVEL_DRAIN_THRESHOLD_LEVEL_ADJUSTMENT = 2
};

/* The drain path used a signed long literal; the advancement path uses the
   unsigned form, and Turbo C generates them differently. */
#define LEVEL_DRAIN_REQUIREMENT_INCREMENT 262144L

/* Contextual name for the canonical draining effect. */
typedef qmajik_effect_record drain_source;

#ifdef QMAJIK_BESTIARY_DATA_EXTERNAL
extern unsigned char far bestiary_data;
#define experience_thresholds \
    ((unsigned long far *)(&bestiary_data + \
                           QMAJIK_EXPERIENCE_REQUIREMENTS_OFFSET))
#else
extern unsigned long far experience_thresholds[];
#endif
extern char far shared_message_buffer[];
#define drain_message_buffer shared_message_buffer

#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int resolve_actor_attack(qmajik_actor far *actor,
                                qmajik_actor far *target);
#endif
#ifndef __clang__
extern void destroy_actor();
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern void draw_level(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int refresh_creature_panel();
#endif
#ifndef __clang__
extern void draw_experience(qmajik_actor far *actor);
#endif

static char drain_attack_format[] = "the %s leans closer!";
static char drain_player_message[] = "your life force fades!";
static char lost_level_message[] = "You lose an experience level!";
static char lost_mana_message[] = "you lose some mana!";
static char weaker_message[] = "you feel weaker!";
static char stupider_message[] = "you feel stupider!";
static char foolish_message[] = "you feel foolish!";
static char clumsier_message[] = "you feel clumsier!";
static char feeble_message[] = "you feel feeble";

/* The acting monster drains experience from its victim (transferring
   the loss to itself), then walks the victim down through every level
   its remaining experience no longer covers -- each lost level costing
   the hero mana (rolled on wisdom for the caster classes, otherwise on
   intelligence), a slice of maximum health rolled on constitution, and
   class-dependent 30% chances of losing a stat pair. Per-class
   thresholds double each level, clamped to +0x40000 a step. */
int drain_experience_level(qmajik_actor far *actor,
                           drain_source far *source)
{
    int drain_complete;
    unsigned long threshold;
    register int character_class;
    register int level_step_or_growth_limit;

    play_sound_effect(QMAJIK_SOUND_HISS_CONTINUOUS);
    sprintf(drain_message_buffer, drain_attack_format,
            describe_related_owner(shared_game_state.focus_actor));
    write_message_line(drain_message_buffer);

    if (resolve_actor_attack(shared_game_state.focus_actor, actor) == 0)
        return 1;

    if (shared_game_state.hero == actor)
        write_message_line(drain_player_message);

    threshold = actor->stats->experience -
                (source->magnitude / QMAJIK_DRAIN_MAGNITUDE_DIVISOR +
                 QMAJIK_DRAIN_MANA_BASE_LOSS) *
                    QMAJIK_DRAIN_EXPERIENCE_SCALE;
    shared_game_state.focus_actor->stats->experience +=
        actor->stats->experience - threshold;
    /* threshold is unsigned long here, exactly as recovered. */
    if (threshold < 0L) {
        destroy_actor(actor);
        return 1;
    }
    actor->stats->experience = threshold;

    drain_complete = 0;
    character_class = actor->variant;
    while (drain_complete == 0) {
        if (actor->level == 1) {
            threshold = 0L;
        } else {
            threshold = experience_thresholds[character_class];
            for (level_step_or_growth_limit = 0;
                 level_step_or_growth_limit <
                     actor->level - LEVEL_DRAIN_THRESHOLD_LEVEL_ADJUSTMENT;
                 ++level_step_or_growth_limit) {
                if (threshold < LEVEL_DRAIN_REQUIREMENT_INCREMENT)
                    threshold += threshold;
                else
                    threshold += LEVEL_DRAIN_REQUIREMENT_INCREMENT;
            }
        }

        if (actor->stats->experience < threshold) {
            --actor->level;
            if (shared_game_state.hero == actor) {
                write_message_line(lost_level_message);
                write_message_line(lost_mana_message);

                /* Caster classes roll the mana loss on wisdom. */
                if (character_class == QMAJIK_CLASS_ROW_12 ||
                    character_class == QMAJIK_CLASS_ROW_14 ||
                    character_class == QMAJIK_CLASS_ROW_15 ||
                    character_class == QMAJIK_CLASS_ROW_06 ||
                    character_class == QMAJIK_CLASS_ROW_20) {
                    actor->stats->maximum_mana -=
                        random_below(
                            actor->stats->working_stats[QMAJIK_WISDOM_BASE_STAT_INDEX]) /
                            QMAJIK_LEVEL_STAT_DIVISOR +
                        QMAJIK_DRAIN_MANA_BASE_LOSS;
                } else {
                    actor->stats->maximum_mana -=
                        random_below(
                            actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) /
                            QMAJIK_LEVEL_STAT_DIVISOR +
                        QMAJIK_DRAIN_MANA_BASE_LOSS;
                }

                if ((character_class == QMAJIK_CLASS_ROW_01 ||
                     character_class == QMAJIK_CLASS_ROW_21 ||
                     character_class == QMAJIK_CLASS_ROW_04 ||
                     character_class == QMAJIK_CLASS_ROW_05 ||
                     character_class == QMAJIK_CLASS_ROW_03 ||
                     character_class == QMAJIK_CLASS_ROW_13 ||
                     character_class == QMAJIK_CLASS_ROW_15 ||
                     character_class == QMAJIK_CLASS_ROW_06) &&
                    random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                    write_message_line(weaker_message);
                    --actor->stats->working_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX];
                }

                if ((character_class == QMAJIK_CLASS_ROW_02 ||
                     character_class == QMAJIK_CLASS_ROW_07 ||
                     character_class == QMAJIK_CLASS_ROW_08 ||
                     character_class == QMAJIK_CLASS_ROW_09 ||
                     character_class == QMAJIK_CLASS_ROW_03 ||
                     character_class == QMAJIK_CLASS_ROW_21) &&
                    random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                    write_message_line(stupider_message);
                    --actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX];
                }

                if ((character_class == QMAJIK_CLASS_ROW_12 ||
                     character_class == QMAJIK_CLASS_ROW_14 ||
                     character_class == QMAJIK_CLASS_ROW_15 ||
                     character_class == QMAJIK_CLASS_ROW_06 ||
                     character_class == QMAJIK_CLASS_ROW_20) &&
                    random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                    write_message_line(foolish_message);
                    --actor->stats->working_stats[QMAJIK_WISDOM_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_WISDOM_BASE_STAT_INDEX];
                }

                if ((character_class == QMAJIK_CLASS_ROW_06 ||
                     character_class == QMAJIK_CLASS_ROW_11 ||
                     character_class == QMAJIK_CLASS_ROW_05 ||
                     character_class == QMAJIK_CLASS_ROW_13) &&
                    random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                    write_message_line(clumsier_message);
                    --actor->stats->working_stats[QMAJIK_AGILITY_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX];
                }

                actor->stats->maximum_hit_points -=
                    random_below(
                        actor->stats->working_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX]) /
                    QMAJIK_LEVEL_STAT_DIVISOR;

                if (character_class == QMAJIK_CLASS_ROW_01 ||
                    character_class == QMAJIK_CLASS_ROW_21 ||
                    character_class == QMAJIK_CLASS_ROW_04 ||
                    character_class == QMAJIK_CLASS_ROW_05 ||
                    character_class == QMAJIK_CLASS_ROW_03 ||
                    character_class == QMAJIK_CLASS_ROW_13 ||
                    character_class == QMAJIK_CLASS_ROW_15 ||
                    character_class == QMAJIK_CLASS_ROW_06)
                    level_step_or_growth_limit =
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT;
                else
                    level_step_or_growth_limit =
                        QMAJIK_LEVEL_UNCOMMON_GROWTH_LIMIT;

                if (random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        level_step_or_growth_limit) {
                    write_message_line(feeble_message);
                    --actor->stats->working_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX];
                }

                draw_level(actor);
                refresh_creature_panel(actor);
            }
        } else {
            drain_complete = 1;
        }
    }

    if (shared_game_state.hero == actor)
        draw_experience(actor);
    return 1;
}
