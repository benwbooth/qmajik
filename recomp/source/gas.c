#include "gstate.h"
/* Noxious-gas exposure and vitality damage recovered from MAJIK.EXE. */

struct gas_status {
    char unused_0000[0x10];
    int vitality;
};

struct gas_actor {
    char unused_0000[0x14];
    struct gas_status far *status;
    char unused_0018[0x13];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct gas_effect {
    char unused_0000[0x0c];
    int kind;
    char unused_000e[4];
    int amount;
};

struct gas_shared_state {
    char unused_0000[0x143];
    struct gas_actor far *current_actor;
};

#define shared_gas_state \
    (*(struct gas_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern int random_below();
extern int play_sound_effect();
extern int write_message_line();
extern long find_visible_actor();
extern int strcpy();
extern char far * describe_related_owner();
extern int strcat();
extern void far * destroy_actor();

#ifndef gas_message_prefix
char gas_message_prefix[] = "the ";
#endif
char player_choke_message[] = "the stink makes you choke";
char player_fumes_message[] = "you are surrounded by noxious fumes";
char actor_choke_suffix[] = " is gasping and choking";

int apply_noxious_gas(struct gas_actor far *actor,
                      struct gas_effect far *effect)
{
    register int damage;

    if ((actor->flags & 0x80) != 0)
        goto return_one;
    if (effect->kind == 0x80)
        goto return_one;
    if (!(random_below(4) - 1))
        goto return_zero;

    damage = effect->amount;
    if (shared_gas_state.current_actor == actor) {
        play_sound_effect(10);
        if (random_below(10) < 6)
            write_message_line(player_choke_message);
        else
            write_message_line(player_fumes_message);
    } else if (random_below(10) < 6 &&
               find_visible_actor(
                   shared_gas_state.current_actor->row,
                   shared_gas_state.current_actor->column,
                   actor->row, actor->column) != 0L) {
        strcpy(message_buffer, gas_message_prefix);
        strcat(message_buffer, describe_related_owner(actor));
        strcat(message_buffer, actor_choke_suffix);
        write_message_line(message_buffer);
    } else
        goto apply_damage;
    play_sound_effect(17);

apply_damage:
    damage = damage < 0 ? 0 : damage / 3;
    actor->status->vitality -= damage;
    if (actor->status->vitality >= 0)
        goto return_zero;
    destroy_actor(actor);

return_one:
    return 1;
return_zero:
    return 0;
}
