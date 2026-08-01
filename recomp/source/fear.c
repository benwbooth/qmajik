/* Fear-reduction item update recovered from MAJIK.EXE. */

struct fear_owner {
    char unused_00[8];
    void far *effects;
};

struct fear_record {
    char unused_00[0x12];
    int amount;
};

struct fear_actor {
    char unused_00[8];
    struct fear_record far *effects;
    char unused_0c[0x1c];
    unsigned char courage;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
};

struct fear_shared_state {
    char unused_0000[0x143];
    struct fear_actor far *current_actor;
};

extern struct fear_record far *find_record_by_key_8(void far *records,
                                                    int kind);
extern void remove_owned_record(struct fear_owner far *owner,
                                struct fear_record far *record);
extern void display_action_message(char far *message);
extern struct fear_shared_state shared_map_state;
extern int count_effect_amount(struct fear_actor far *owner, int kind);
extern int random_below(int upper);
extern long position_distance(int first_row, int first_column,
                              int second_row, int second_column);
extern char far *copy_text(char far *destination, char far *source);
extern char far *append_text(char far *destination, char far *source);
extern struct fear_record far *create_at_head_8(
    struct fear_actor far *owner, int kind, int value_10, int amount,
    int type_value, int class_value);
extern int create_event_record(int kind, void far *first, void far *second,
                               void far *third, int delay, int value_12,
                               int value_26);
extern void start_actor_fleeing(struct fear_actor far *actor,
                               struct fear_record far *source);

static char no_fear_message[] = "you are not afraid";
static char less_fear_message[] = "you are less afraid";
static char player_subject[] = "you are";
static char other_subject[] = "it is";
static char resisted_running_message[] =
    " really scared, but resist running";
static char more_afraid_message[] = " more afraid";
static char courageous_message[] = "you feel courageous";
static char message_buffer[160];

int reduce_fear(struct fear_owner far *owner, struct fear_record far *item)
{
    struct fear_record far *record;
    int remaining = item->amount;

    record = find_record_by_key_8(owner->effects, 0x38);
    while (record != 0 && remaining > 0) {
        remaining = remaining - record->amount;
        if (remaining >= 0) {
            remove_owned_record(owner, record);
            record = find_record_by_key_8(owner->effects, 0x38);
        }
        else
            record->amount -= item->amount;
    }
    if (record == 0)
        display_action_message(no_fear_message);
    else
        display_action_message(less_fear_message);
    return 0;
}

int resist_fear(struct fear_actor far *actor, int modifier)
{
    register int resistance;

    resistance = count_effect_amount(actor, 0x2a);
    resistance += actor->courage;
    if (random_below(100) + modifier < resistance) {
        if (shared_map_state.current_actor != actor &&
            position_distance(shared_map_state.current_actor->row,
                              shared_map_state.current_actor->column,
                              actor->row, actor->column) == 0)
            return 1;

        if (shared_map_state.current_actor == actor)
            copy_text(message_buffer, player_subject);
        else
            copy_text(message_buffer, other_subject);
        append_text(message_buffer, resisted_running_message);
        display_action_message(message_buffer);
        return 1;
    }
    return 0;
}

int apply_fear(struct fear_actor far *actor,
               struct fear_record far *source)
{
    struct fear_record far *fear;
    register int total;

    if (resist_fear(actor, 0) == 0) {
        fear = create_at_head_8(actor, 0x38, 0, source->amount, 0, 0);
        create_event_record(0, actor, 0, fear,
                            source->amount * 3, 0x8e, 0);

        if (shared_map_state.current_actor == actor ||
            position_distance(shared_map_state.current_actor->row,
                              shared_map_state.current_actor->column,
                              actor->row, actor->column) != 0) {
            if (shared_map_state.current_actor == actor)
                copy_text(message_buffer, player_subject);
            else
                copy_text(message_buffer, other_subject);
            append_text(message_buffer, more_afraid_message);
            display_action_message(message_buffer);
        }

        total = count_effect_amount(actor, 0x38);
        if (total > 0x4b) {
            if ((fear = find_record_by_key_8(actor->effects, 0xa9)) == 0)
                start_actor_fleeing(actor, source);
        }
    } else if (shared_map_state.current_actor == actor) {
        display_action_message(courageous_message);
    }
    return 1;
}
