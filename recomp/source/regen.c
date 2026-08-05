#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Focus-actor regeneration and feedback recovered from MAJIK.EXE. */

enum regeneration_rule {
    REGENERATION_LEVEL_DIVISOR = 10,
    REGENERATION_BASE_HIT_POINTS = 1,
    REGENERATION_REPORT_ROLL_FACES = 10,
    REGENERATION_REPORT_ROLL_UNDER = 6
};

#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int write_message_line();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char regeneration_message_buffer[157];
char regeneration_actor_format[] = "the %s ";
char regeneration_actor_suffix[] = "regenerates!";
char regeneration_player_message[] = "you regenerate";
#endif

/* Regenerate the focus actor by level/10 + 1 hit points, capped at its
   maximum; a wounded regenerator is reported six times in ten - "the <x>
   regenerates!" when visible, "you regenerate" for the hero. */
int regenerate_focus_actor(void)
{
    if (shared_game_state.focus_actor !=
            shared_game_state.hero &&
        find_visible_actor(
            shared_game_state.hero->row,
            shared_game_state.hero->column,
            shared_game_state.focus_actor->row,
            shared_game_state.focus_actor->column) != 0L &&
        shared_game_state.focus_actor->stats->hit_points <
            shared_game_state.focus_actor->stats->maximum_hit_points &&
        random_below(REGENERATION_REPORT_ROLL_FACES) <
            REGENERATION_REPORT_ROLL_UNDER) {
        sprintf(
            regeneration_message_buffer, regeneration_actor_format,
            describe_related_owner(shared_game_state.focus_actor));
        strcat(regeneration_message_buffer,
                                    regeneration_actor_suffix);
        write_message_line(regeneration_message_buffer);
    }

    if (shared_game_state.focus_actor ==
            shared_game_state.hero &&
        shared_game_state.focus_actor->stats->hit_points <
            shared_game_state.focus_actor->stats->maximum_hit_points &&
        random_below(REGENERATION_REPORT_ROLL_FACES) <
            REGENERATION_REPORT_ROLL_UNDER)
        write_message_line(regeneration_player_message);

    shared_game_state.focus_actor->stats->hit_points +=
        shared_game_state.focus_actor->level / REGENERATION_LEVEL_DIVISOR +
        REGENERATION_BASE_HIT_POINTS;
    shared_game_state.focus_actor->stats->hit_points =
        shared_game_state.focus_actor->stats->hit_points <
                shared_game_state.focus_actor->stats->maximum_hit_points
            ? shared_game_state.focus_actor->stats->hit_points
            : shared_game_state.focus_actor->stats->maximum_hit_points;
    return 0;
}
