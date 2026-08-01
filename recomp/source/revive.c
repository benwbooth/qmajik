/* Actor stun/revival update recovered from MAJIK.EXE. */

struct actor_stats {
    char unused_00[8];
    unsigned char resistance;
};

struct actor_record {
    char unused_00[8];
    void far *effects;
    char unused_0c[8];
    struct actor_stats far *stats;
    char unused_18[0x0c];
    int accumulated_value;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern int write_message_line(char far *text);
extern int random_below(int upper);
extern int actor_resistance_roll(struct actor_record far *actor,
                                 int action,
                                 int resistance);
extern void clear_actor_stun(struct actor_record far *actor);
extern void far *find_record_by_key_8(void far *records, int kind);
extern long coordinates_differ(int first_row, int first_column,
                               int second_row, int second_column);
extern void remove_actor_effect(struct actor_record far *actor,
                                void far *effect);
extern void update_flagged_actor(struct actor_record far *actor, int mode);
extern void redraw_current_actor(struct actor_record far *actor);
extern int actor_action_value(struct actor_record far *actor);

static char still_stunned_message[] = "you are still stunned!";
static char player_revives_message[] = "you revive!";
static char actor_revives_message[] = "it revives!";

int update_actor_revival(struct actor_record far *actor, void far *effect)
{
    if (shared_actor_state.current_actor == actor)
        write_message_line(still_stunned_message);

    if (random_below(100) >
        actor_resistance_roll(actor, 0x461, actor->stats->resistance))
        clear_actor_stun(actor);

    if (find_record_by_key_8(actor->effects, 0x7e) != 0 &&
        random_below(10) < 6) {
        if (shared_actor_state.current_actor == actor)
            write_message_line(player_revives_message);
        else if (coordinates_differ(shared_actor_state.current_actor->row,
                                    shared_actor_state.current_actor->column,
                                    actor->row, actor->column) != 0)
            write_message_line(actor_revives_message);
        remove_actor_effect(actor, effect);
    }

    if ((actor->flags & 4) != 0)
        update_flagged_actor(actor, 1);
    if (shared_actor_state.current_actor == actor)
        redraw_current_actor(actor);
    actor->accumulated_value += actor_action_value(actor);
    return 1;
}
