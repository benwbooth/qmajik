#include "qapi.h"
#include "gstate.h"
/* Randomized intoxication/status changes recovered from MAJIK.EXE. */

typedef qmajik_actor intoxication_actor;

#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern void refresh_creature_panel(intoxication_actor far *actor);
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char intoxication_message_buffer[160];
char intoxication_prefix[] = "the ";
char intoxication_seen_suffix[] = " is stiffening";
char intoxication_first_message[] = "you are stiffening";
char intoxication_second_message[] = "you are slower";
char intoxication_third_message[] = "you are weaker";
char intoxication_fourth_message[] = "you are less agile";
#endif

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
