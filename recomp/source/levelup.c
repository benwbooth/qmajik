#include "qapi.h"
#include "actors.h"
/* Actor advancement and randomized stat growth recovered from MAJIK.EXE. */

enum advancement_rule {
    ADVANCEMENT_HEADING_OFFSET = 16871,
    ADVANCEMENT_MANA_MESSAGE_OFFSET = 16895,
    ADVANCEMENT_STRENGTH_MESSAGE_OFFSET = 16914,
    ADVANCEMENT_INTELLIGENCE_MESSAGE_OFFSET = 16933,
    ADVANCEMENT_WISDOM_MESSAGE_OFFSET = 16951,
    ADVANCEMENT_AGILITY_MESSAGE_OFFSET = 16967,
    ADVANCEMENT_HIT_POINT_MESSAGE_OFFSET = 16985,
    ADVANCEMENT_CONSTITUTION_MESSAGE_OFFSET = 17010
};

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define advancement_requirements (*(unsigned long near (*)[QMAJIK_CREATURE_KIND_COUNT])((unsigned char near *)&bestiary_data + QMAJIK_EXPERIENCE_REQUIREMENTS_OFFSET))
#else
unsigned long advancement_requirements[QMAJIK_CREATURE_KIND_COUNT];
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern void draw_level(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void refresh_creature_panel(qmajik_actor far *actor);
#endif

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define advancement_heading ((char near *)&bestiary_data + ADVANCEMENT_HEADING_OFFSET)
#define advancement_mana_message ((char near *)&bestiary_data + ADVANCEMENT_MANA_MESSAGE_OFFSET)
#define advancement_strength_message ((char near *)&bestiary_data + ADVANCEMENT_STRENGTH_MESSAGE_OFFSET)
#define advancement_intelligence_message ((char near *)&bestiary_data + ADVANCEMENT_INTELLIGENCE_MESSAGE_OFFSET)
#define advancement_wisdom_message ((char near *)&bestiary_data + ADVANCEMENT_WISDOM_MESSAGE_OFFSET)
#define advancement_agility_message ((char near *)&bestiary_data + ADVANCEMENT_AGILITY_MESSAGE_OFFSET)
#define advancement_hit_point_message ((char near *)&bestiary_data + ADVANCEMENT_HIT_POINT_MESSAGE_OFFSET)
#define advancement_constitution_message ((char near *)&bestiary_data + ADVANCEMENT_CONSTITUTION_MESSAGE_OFFSET)
#else
char advancement_heading[] = "advancement";
char advancement_mana_message[] = "you get more mana!";
char advancement_strength_message[] = "you feel stronger!";
char advancement_intelligence_message[] = "you feel smarter!";
char advancement_wisdom_message[] = "you feel wiser!";
char advancement_agility_message[] = "you feel nimbler!";
char advancement_hit_point_message[] = "ability";
char advancement_constitution_message[] = "you feel sturdier";
#endif

/* Levels the actor up while its experience clears the threshold: the
   class's base requirement doubles for each level already held (each
   step saturating at +0x40000), capped at level 30.  Every level grants
   morale (from wisdom for classes 12/14/15/6/20, else intelligence) and
   hit points (from constitution), and class-dependent 6-in-20 rolls may
   raise strength, intelligence, wisdom, or agility; constitution rises
   on 6-in-20 for the strength classes, else 3-in-20.  Raising a stat
   bumps both the working copy and the base.  Redraws the level line and
   reruns the stage machinery after each gain. */
int advance_actor_level(qmajik_actor far *actor)
{
    int advancement_complete;
    unsigned long requirement;
    register int character_class;
    register int level_step_or_growth_limit;

    advancement_complete = 0;
    character_class = actor->variant;
    while (advancement_complete == 0) {
        requirement = advancement_requirements[character_class];
        for (level_step_or_growth_limit = 0;
             level_step_or_growth_limit < actor->level - 1;
             ++level_step_or_growth_limit) {
            if (requirement < QMAJIK_EXPERIENCE_REQUIREMENT_INCREMENT)
                requirement += requirement;
            else
                requirement += QMAJIK_EXPERIENCE_REQUIREMENT_INCREMENT;
        }

        if (requirement <= actor->stats->experience) {
            if (actor->level >= QMAJIK_FACTORY_MAXIMUM_LEVEL)
                return 0;
            actor->level++;
            play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
            write_message_line(advancement_heading);
            write_message_line(advancement_mana_message);

            if (character_class == QMAJIK_CLASS_ROW_12 ||
                character_class == QMAJIK_CLASS_ROW_14 ||
                character_class == QMAJIK_CLASS_ROW_15 ||
                character_class == QMAJIK_CLASS_ROW_06 ||
                character_class == QMAJIK_CLASS_ROW_20)
                actor->stats->maximum_mana +=
                    random_below(actor->stats->working_stats[QMAJIK_WISDOM_BASE_STAT_INDEX]) /
                        QMAJIK_LEVEL_STAT_DIVISOR +
                    QMAJIK_ADVANCEMENT_MANA_BASE_GAIN;
            else
                actor->stats->maximum_mana +=
                    random_below(actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) /
                        QMAJIK_LEVEL_STAT_DIVISOR +
                    QMAJIK_ADVANCEMENT_MANA_BASE_GAIN;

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
                write_message_line(advancement_strength_message);
                actor->stats->working_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]++;
            }

            if ((character_class == QMAJIK_CLASS_ROW_02 ||
                 character_class == QMAJIK_CLASS_ROW_07 ||
                 character_class == QMAJIK_CLASS_ROW_08 ||
                 character_class == QMAJIK_CLASS_ROW_09 ||
                 character_class == QMAJIK_CLASS_ROW_03 ||
                 character_class == QMAJIK_CLASS_ROW_21 ||
                 character_class == QMAJIK_CLASS_ROW_20) &&
                random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                    QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                write_message_line(advancement_intelligence_message);
                actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]++;
            }

            if ((character_class == QMAJIK_CLASS_ROW_12 ||
                 character_class == QMAJIK_CLASS_ROW_14 ||
                 character_class == QMAJIK_CLASS_ROW_15 ||
                 character_class == QMAJIK_CLASS_ROW_06 ||
                 character_class == QMAJIK_CLASS_ROW_20) &&
                random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                    QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                write_message_line(advancement_wisdom_message);
                actor->stats->working_stats[QMAJIK_WISDOM_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_WISDOM_BASE_STAT_INDEX]++;
            }

            if ((character_class == QMAJIK_CLASS_ROW_06 ||
                 character_class == QMAJIK_CLASS_ROW_11 ||
                 character_class == QMAJIK_CLASS_ROW_05 ||
                 character_class == QMAJIK_CLASS_ROW_13) &&
                random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                    QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                write_message_line(advancement_agility_message);
                actor->stats->working_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]++;
            }

            actor->stats->maximum_hit_points +=
                random_below(actor->stats->working_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX]) /
                    QMAJIK_LEVEL_STAT_DIVISOR +
                QMAJIK_ADVANCEMENT_HIT_POINT_BASE_GAIN;
            write_message_line(advancement_hit_point_message);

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
                write_message_line(advancement_constitution_message);
                actor->stats->working_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX]++;
            }

            draw_level(actor);
            refresh_creature_panel(actor);
        } else {
            advancement_complete = 1;
        }
    }
    return 0;
}
