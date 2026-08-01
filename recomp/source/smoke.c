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

extern struct shared_actor_state_record shared_actor_state;
extern char far message_buffer[];
extern int random_below(int upper);
extern void service_actor_event(int event);
extern void display_message(char far *message);
extern long coordinates_differ(int first_row, int first_column,
                               int second_row, int second_column);
extern void start_actor_message(char far *buffer, char far *fragment);
extern void append_actor_message(char far *buffer, char far *fragment);
extern char far *actor_name(struct actor_record far *actor);
extern void handle_actor_death(struct actor_record far *actor);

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
    service_actor_event(17);
    if (shared_actor_state.current_actor == actor) {
        if (random_below(10) < 6)
            display_message(player_smoke_message);
    } else if (random_below(10) < 6 &&
               coordinates_differ(shared_actor_state.current_actor->row,
                                   shared_actor_state.current_actor->column,
                                   actor->row, actor->column) != 0) {
        start_actor_message(message_buffer, actor_prefix);
        append_actor_message(message_buffer, actor_name(actor));
        append_actor_message(message_buffer, actor_smoke_suffix);
        display_message(message_buffer);
    }

    damage = damage < 0 ? 0 : damage / 4;
    actor->stats->current_health -= damage;
    if (actor->stats->current_health >= 0)
        goto survived;
    handle_actor_death(actor);
    return 1;

survived:
    return 0;
}
