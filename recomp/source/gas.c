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

extern struct gas_shared_state far shared_gas_state;
extern char far message_buffer[];
extern int random_below(int upper);
extern void set_actor_message_color(int color);
extern void display_message(char far *message);
extern long position_distance(int first_row, int first_column,
                              int second_row, int second_column);
extern void start_actor_message(char far *destination, char far *text);
extern char far *actor_name(struct gas_actor far *actor);
extern void append_actor_message(char far *destination, char far *text);
extern void kill_actor(struct gas_actor far *actor);

char gas_message_prefix[] = "the ";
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
        set_actor_message_color(10);
        if (random_below(10) < 6)
            display_message(player_choke_message);
        else
            display_message(player_fumes_message);
    } else if (random_below(10) < 6 &&
               position_distance(
                   shared_gas_state.current_actor->row,
                   shared_gas_state.current_actor->column,
                   actor->row, actor->column) != 0L) {
        start_actor_message(message_buffer, gas_message_prefix);
        append_actor_message(message_buffer, actor_name(actor));
        append_actor_message(message_buffer, actor_choke_suffix);
        display_message(message_buffer);
    } else
        goto apply_damage;
    set_actor_message_color(17);

apply_damage:
    damage = damage < 0 ? 0 : damage / 3;
    actor->status->vitality -= damage;
    if (actor->status->vitality >= 0)
        goto return_zero;
    kill_actor(actor);

return_one:
    return 1;
return_zero:
    return 0;
}
