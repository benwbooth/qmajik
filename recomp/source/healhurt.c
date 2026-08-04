#include "gstate.h"
/* Actor healing or pain effect recovered from MAJIK.EXE. */

struct status_record {
    char unused_00[0x0e];
    int maximum_hit_points;
    int hit_points;
};

struct actor_record {
    char unused_00[0x14];
    struct status_record far *status;
    char unused_18[0x0f];
    unsigned char actor_kind;
};

struct effect_record {
    char unused_00[0x12];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int write_message_line();
extern int add_random_rolls(int count, int sides, int bonus);
extern void far *destroy_actor();
extern int draw_hit_points(struct actor_record far *actor);

#ifndef QMAJIK_NATIVE_DATA_STAT
static char pain_message[] = "the monster cringes in pain!";
static char player_better_message[] = "you feel better";
static char monster_better_message[] = "it feels better";
#endif

int apply_healing_or_pain(struct actor_record far *actor,
                          struct effect_record far *effect)
{
    if (actor->actor_kind == 3 || actor->actor_kind == 5 ||
        actor->actor_kind == 6 || actor->actor_kind == 9) {
        write_message_line(pain_message);
        actor->status->hit_points -=
            add_random_rolls(1, effect->amount / 6 + 1, 6);
        if (actor->status->hit_points < 0)
            destroy_actor(actor);
    } else {
        actor->status->hit_points +=
            actor->status->maximum_hit_points * effect->amount / 30;
        actor->status->hit_points =
            actor->status->hit_points > actor->status->maximum_hit_points
                ? actor->status->maximum_hit_points
                : actor->status->hit_points;
        if (shared_actor_state.current_actor == actor) {
            write_message_line(player_better_message);
            draw_hit_points(actor);
        } else {
            write_message_line(monster_better_message);
        }
    }
    return 1;
}
