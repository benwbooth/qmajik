#include "gstate.h"
/* Focus-actor regeneration and feedback recovered from MAJIK.EXE. */

struct regeneration_stats {
    char unused_00[0x0e];
    int maximum;
    int current;
};

struct regeneration_actor {
    char unused_00[0x14];
    struct regeneration_stats far *stats;
    char unused_18[0x10];
    unsigned char regeneration;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
};

struct regeneration_shared_state {
    char unused_0000[0x135];
    struct regeneration_actor far *focus_actor;
    char unused_0139[0x0a];
    struct regeneration_actor far *current_actor;
};

#define shared_regeneration_state \
    (*(struct regeneration_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern long find_visible_actor();
extern int random_below();
extern char far *describe_related_owner();
extern int sprintf();
extern int strcat();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char regeneration_message_buffer[157];
char regeneration_actor_format[] = "the %s ";
char regeneration_actor_suffix[] = "regenerates!";
char regeneration_player_message[] = "you regenerate";
#endif

int regenerate_focus_actor(void)
{
    if (shared_regeneration_state.focus_actor !=
            shared_regeneration_state.current_actor &&
        find_visible_actor(
            shared_regeneration_state.current_actor->row,
            shared_regeneration_state.current_actor->column,
            shared_regeneration_state.focus_actor->row,
            shared_regeneration_state.focus_actor->column) != 0L &&
        shared_regeneration_state.focus_actor->stats->current <
            shared_regeneration_state.focus_actor->stats->maximum &&
        random_below(10) < 6) {
        sprintf(
            regeneration_message_buffer, regeneration_actor_format,
            describe_related_owner(shared_regeneration_state.focus_actor));
        strcat(regeneration_message_buffer,
                                    regeneration_actor_suffix);
        write_message_line(regeneration_message_buffer);
    }

    if (shared_regeneration_state.focus_actor ==
            shared_regeneration_state.current_actor &&
        shared_regeneration_state.focus_actor->stats->current <
            shared_regeneration_state.focus_actor->stats->maximum &&
        random_below(10) < 6)
        write_message_line(regeneration_player_message);

    shared_regeneration_state.focus_actor->stats->current +=
        shared_regeneration_state.focus_actor->regeneration / 10 + 1;
    shared_regeneration_state.focus_actor->stats->current =
        shared_regeneration_state.focus_actor->stats->current <
                shared_regeneration_state.focus_actor->stats->maximum
            ? shared_regeneration_state.focus_actor->stats->current
            : shared_regeneration_state.focus_actor->stats->maximum;
    return 0;
}
