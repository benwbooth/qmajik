/* Position-effect damage update recovered from MAJIK.EXE. */

struct status_record {
    char unused_00[0x10];
    int hit_points;
};

struct actor_record {
    char unused_00[8];
    void far *position;
    char unused_0c[8];
    struct status_record far *status;
    char unused_18[0x12];
    unsigned char damage_scale;
};

struct effect_record {
    char unused_00[0x12];
    unsigned int amount;
};

struct shared_actor_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_record shared_actor_state;
extern void select_runtime_mode(int mode);
extern void clear_position_effect(void far *position, int kind);
extern struct effect_record far *find_position_effect(void far *position,
                                                       int kind);
extern void handle_actor_death(struct actor_record far *actor);
extern int draw_hit_points(struct actor_record far *actor);

int apply_position_damage(struct actor_record far *actor,
                          void far *cleared_position)
{
    struct effect_record far *effect;

    select_runtime_mode(2);
    clear_position_effect(cleared_position, 0x405);
    if ((effect = find_position_effect(actor->position, 0x0b)) != 0) {
        actor->status->hit_points -=
            (int)((unsigned int)actor->damage_scale * effect->amount) / 1000;
    }
    if (actor->status->hit_points < 0)
        handle_actor_death(actor);
    if (shared_actor_state.current_actor == actor)
        draw_hit_points(actor);
    return 0;
}
