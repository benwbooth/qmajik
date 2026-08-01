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

extern struct shared_actor_state_record far shared_actor_state;
extern int random_below(int upper);
extern struct effect_record far *find_record_by_key_8(void far *records,
                                                       int kind);
extern void remove_actor_effect(struct actor_record far *actor,
                                struct effect_record far *effect);
extern int actor_minimum_value(struct actor_record far *actor);
extern void refresh_actor_health(struct actor_record far *actor);
extern void refresh_actor_energy(struct actor_record far *actor);
extern void show_actor_status(struct actor_record far *actor);
extern void display_message(char far *message);

char less_tired_message[] = "you are less tired";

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
            refresh_actor_health(actor);

            actor->status->current_energy +=
                actor->status->energy_recovery / 6 + 1;
            actor->status->current_energy =
                actor->status->current_energy > actor->status->maximum_energy
                    ? actor->status->maximum_energy
                    : actor->status->current_energy;
            refresh_actor_energy(actor);
        }

        if ((effect = find_record_by_key_8(actor->effects, 0x97)) != 0) {
            remove_actor_effect(actor, effect);
            if (shared_actor_state.current_actor == actor) {
                display_message(less_tired_message);
                refresh_actor_health(actor);
            }
        }

        actor->accumulated_value += actor_minimum_value(actor) * 2;
        if (shared_actor_state.current_actor == actor)
            show_actor_status(actor);
    }
    return 1;
}
