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

extern struct shared_actor_state_record shared_actor_state;
extern void display_message(char far *message);
extern int calculate_damage_roll(int count, int sides, int bonus);
extern void handle_actor_death(struct actor_record far *actor);
extern int draw_hit_points(struct actor_record far *actor);

static char pain_message[] = "the monster cringes in pain!";
static char player_better_message[] = "you feel better";
static char monster_better_message[] = "it feels better";

int apply_healing_or_pain(struct actor_record far *actor,
                          struct effect_record far *effect)
{
    if (actor->actor_kind == 3 || actor->actor_kind == 5 ||
        actor->actor_kind == 6 || actor->actor_kind == 9) {
        display_message(pain_message);
        actor->status->hit_points -=
            calculate_damage_roll(1, effect->amount / 6 + 1, 6);
        if (actor->status->hit_points < 0)
            handle_actor_death(actor);
    } else {
        actor->status->hit_points +=
            actor->status->maximum_hit_points * effect->amount / 30;
        actor->status->hit_points =
            actor->status->hit_points > actor->status->maximum_hit_points
                ? actor->status->maximum_hit_points
                : actor->status->hit_points;
        if (shared_actor_state.current_actor == actor) {
            display_message(player_better_message);
            draw_hit_points(actor);
        } else {
            display_message(monster_better_message);
        }
    }
    return 1;
}
