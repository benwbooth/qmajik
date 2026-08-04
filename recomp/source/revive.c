#include "gstate.h"
/* Actor stun/revival update recovered from MAJIK.EXE. */

struct actor_stats {
    char unused_00[8];
    unsigned char resistance;
};

struct actor_record {
    char unused_00[8];
    void far *effects;
    char unused_0c[8];
    struct actor_stats far *stats;
    char unused_18[0x0c];
    int accumulated_value;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int write_message_line();
extern int random_below();
extern int total_actor_effect();
extern int place_current_linked_target();
extern void far * find_record_by_key_8();
extern long find_visible_actor();
extern int remove_actor_effect_chain();
extern int select_record_mode();
extern int refresh_actor_view_edges();
extern int actor_minimum_value();

static char still_stunned_message[] = "you are still stunned!";
static char player_revives_message[] = "you revive!";
static char actor_revives_message[] = "it revives!";

int update_actor_revival(struct actor_record far *actor, void far *effect)
{
    if (shared_actor_state.current_actor == actor)
        write_message_line(still_stunned_message);

    if (random_below(100) >
        total_actor_effect(actor, 0x461, actor->stats->resistance))
        place_current_linked_target(actor);

    if (find_record_by_key_8(actor->effects, 0x7e) != 0 &&
        random_below(10) < 6) {
        if (shared_actor_state.current_actor == actor)
            write_message_line(player_revives_message);
        else if (find_visible_actor(shared_actor_state.current_actor->row,
                                    shared_actor_state.current_actor->column,
                                    actor->row, actor->column) != 0)
            write_message_line(actor_revives_message);
        remove_actor_effect_chain(actor, effect);
    }

    if ((actor->flags & 4) != 0)
        select_record_mode(actor, 1);
    if (shared_actor_state.current_actor == actor)
        refresh_actor_view_edges(actor);
    actor->accumulated_value += actor_minimum_value(actor);
    return 1;
}
