#include "gstate.h"
/* Actor rest/recovery update recovered from MAJIK.EXE. */

struct actor_status {
    char unused_00[8];
    unsigned char health_recovery;
    unsigned char energy_recovery;
    char unused_0a[4];
    int maximum_health;
    int current_health;
    unsigned char maximum_energy;
    unsigned char current_energy;
};

struct effect_record {
    char unused_00[0x14];
};

struct actor_record {
    char unused_00[8];
    void far *effects;
    char unused_0c[8];
    struct actor_status far *status;
    char unused_18[0x0c];
    int accumulated_value;
    char unused_26[7];
    unsigned char flags;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int upper);
extern void draw_hit_points(struct actor_record far *actor);
extern void draw_mana(struct actor_record far *actor);
extern void refresh_actor_view_edges(struct actor_record far *actor);

#ifdef QMAJIK_C2844_SHARED_DATA
char less_tired_message[19];
#else
char less_tired_message[] = "you are less tired";
#endif

int update_actor_rest(struct actor_record far *actor)
{
    struct effect_record far *effect;

    if ((actor->flags & 0x80) == 0) {
        if (shared_actor_state.current_actor == actor &&
            random_below(20) < 11) {
            actor->status->current_health +=
                actor->status->health_recovery / 6 + 1;
            actor->status->current_health =
                actor->status->current_health > actor->status->maximum_health
                    ? actor->status->maximum_health
                    : actor->status->current_health;
            draw_hit_points(actor);

            actor->status->current_energy +=
                actor->status->energy_recovery / 6 + 1;
            actor->status->current_energy =
                actor->status->current_energy > actor->status->maximum_energy
                    ? actor->status->maximum_energy
                    : actor->status->current_energy;
            draw_mana(actor);
        }

        if ((effect = find_record_by_key_8(actor->effects, 0x97)) != 0) {
            remove_actor_effect_chain(actor, effect);
            if (shared_actor_state.current_actor == actor) {
                write_message_line(less_tired_message);
                draw_hit_points(actor);
            }
        }

        actor->accumulated_value += actor_minimum_value(actor) * 2;
        if (shared_actor_state.current_actor == actor)
            refresh_actor_view_edges(actor);
    }
    return 1;
}
