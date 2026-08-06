#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Randomized intoxication/status changes recovered from MAJIK.EXE. */

typedef qmajik_actor intoxication_actor;



/* With 11-in-20 odds the actor stiffens (reported when visible); then
   three further 11-in-20 rolls each degrade one trait - pace up (slower),
   strength down (weaker), agility down (less agile) - and the hero's
   derived stats are recomputed. */
int apply_random_intoxication(intoxication_actor far *actor)
{
    if (random_below(20) < 11) {
        if (shared_game_state.hero == actor) {
            write_message_line(intoxication_first_message);
        } else if (can_see_coordinate(
                       shared_game_state.hero,
                       actor->row, actor->column) != 0) {
            strcpy(intoxication_message_buffer,
                                intoxication_prefix);
            strcat(intoxication_message_buffer,
                                 describe_related_owner(actor));
            strcat(intoxication_message_buffer,
                                 intoxication_seen_suffix);
            write_message_line(intoxication_message_buffer);
        }

        if (random_below(20) < 11) {
            if (shared_game_state.hero == actor)
                write_message_line(intoxication_second_message);
            ++actor->stats->pace;
        }
        if (random_below(20) < 11) {
            if (shared_game_state.hero == actor)
                write_message_line(intoxication_third_message);
            --actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX];
        }
        if (random_below(20) < 11) {
            if (shared_game_state.hero == actor)
                write_message_line(intoxication_fourth_message);
            --actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX];
        }

        if (shared_game_state.hero == actor)
            refresh_creature_panel(actor);
    }
    return 0;
}
