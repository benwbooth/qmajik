/* Actor removal, messaging, and linked cleanup recovered from MAJIK.EXE. */

struct actor_record {
    struct actor_record far *next;
    char unused_04[9];
    unsigned char row;
    unsigned char column;
    char unused_0f;
    int kind;
    char unused_12[2];
    void far *effects;
};

struct effect_record {
    struct effect_record far *next;
    char unused_04[14];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern void far * far effect_action_table[];
extern void detach_actor_from_cell(struct actor_record far *actor);
extern int actor_can_see(struct actor_record far *actor, int row, int column);
extern void start_actor_message(int channel, char near *buffer,
                                char far *fragment);
extern void append_actor_message(int channel, char near *buffer,
                                 char far *fragment);
extern void show_actor_message(int channel, char near *buffer);
extern char far *actor_name(struct actor_record far *actor);
extern struct effect_record far *find_record(void far *records, int kind);
extern void apply_effect_action(void far *action, int value);
extern void release_actor_record(struct actor_record far *actor);

char actor_removal_prefix[] = "the ";
char actor_removal_suffix[] = " is removed";
char actor_removal_message[157];

void far *remove_actor_record(struct actor_record far *actor,
                              void far *announce_source)
{
    struct actor_record far *cursor;
    struct effect_record far *effect;

    if (actor->kind == 0x80)
        return 0;

    if (actor->row != 0 && actor->column != 0)
        detach_actor_from_cell(actor);

    if (announce_source != 0 &&
        actor_can_see(shared_actor_state.current_actor,
                      actor->row, actor->column) != 0) {
        start_actor_message(6, actor_removal_message,
                            actor_removal_prefix);
        append_actor_message(6, actor_removal_message, actor_name(actor));
        append_actor_message(6, actor_removal_message,
                             actor_removal_suffix);
        show_actor_message(6, actor_removal_message);
    }

    cursor = actor;
    while (cursor != 0) {
        if ((effect = find_record(cursor->effects, 0x95)) != 0)
            apply_effect_action(effect_action_table[effect->amount], 0x28);
        cursor = cursor->next;
    }
    release_actor_record(actor);
    return 0;
}
