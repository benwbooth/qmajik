#include "gstate.h"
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

#define shared_actor_state \
    (*(struct shared_actor_record far *)QMAJIK_GAME_DATA_BASE)
extern int play_sound_effect();
extern int visit_chained_owner_actions();
extern void far * find_record_by_key_8();
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * destroy_actor();
#else
extern void far * destroy_actor();
#endif
extern int draw_hit_points();

int apply_position_damage(struct actor_record far *actor,
                          void far *cleared_position)
{
    struct effect_record far *effect;

    play_sound_effect(2);
    visit_chained_owner_actions(cleared_position, 0x405);
    if ((effect = find_record_by_key_8(actor->position, 0x0b)) != 0) {
        actor->status->hit_points -=
            (int)((unsigned int)actor->damage_scale * effect->amount) / 1000;
    }
    if (actor->status->hit_points < 0)
        destroy_actor(actor);
    if (shared_actor_state.current_actor == actor)
        draw_hit_points(actor);
    return 0;
}
