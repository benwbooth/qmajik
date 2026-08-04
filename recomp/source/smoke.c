#include "gstate.h"
/* Smoke-damage actor update recovered from MAJIK.EXE. */

struct actor_stats {
    char unused_00[0x10];
    int current_health;
};

struct actor_record {
    char unused_00[0x14];
    struct actor_stats far *stats;
    char unused_18[0x13];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct effect_record {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern int random_below();
extern int play_sound_effect();
extern int write_message_line();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern char far * describe_related_owner();
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * destroy_actor();
#else
extern void far * destroy_actor();
#endif

static char player_smoke_message[] = "the smoke makes you cough";
static char actor_prefix[] = "the ";
static char actor_smoke_suffix[] = " is enveloped in smoke";

int update_actor_smoke_damage(struct actor_record far *actor,
                              struct effect_record far *effect)
{
    register int damage;

    if ((actor->flags & 0x80) != 0)
        return 1;
    if (effect->kind == 0x80)
        return 1;
    if (random_below(4) - 1 == 0)
        goto survived;

    damage = effect->amount;
    play_sound_effect(17);
    if (shared_actor_state.current_actor == actor) {
        if (random_below(10) < 6)
            write_message_line(player_smoke_message);
    } else if (random_below(10) < 6 &&
               find_visible_actor(shared_actor_state.current_actor->row,
                                   shared_actor_state.current_actor->column,
                                   actor->row, actor->column) != 0) {
        strcpy(message_buffer, actor_prefix);
        strcat(message_buffer, describe_related_owner(actor));
        strcat(message_buffer, actor_smoke_suffix);
        write_message_line(message_buffer);
    }

    damage = damage < 0 ? 0 : damage / 4;
    actor->stats->current_health -= damage;
    if (actor->stats->current_health >= 0)
        goto survived;
    destroy_actor(actor);
    return 1;

survived:
    return 0;
}
