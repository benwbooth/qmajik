/* Visible actor-effect message and dispatch recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
    char unused_0f;
    int kind;
};

struct effect_record {
    char unused_00[8];
    int event_code;
    char unused_0a[2];
    int kind;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern int can_see_position(struct actor_record far *viewer,
                            int row, int column);
extern char far *far_string_copy(char far *destination, char far *source);
extern char far *far_string_append(char far *destination, char far *source);
extern char far *describe_actor(struct actor_record far *actor);
extern void display_message(char far *message);
extern void apply_effect_chain(struct actor_record far *actor,
                               struct effect_record far *effect);

char visible_effect_message[64];
char visible_effect_prefix_one[] = "a force strikes ";
char visible_effect_prefix_two[] = "a spell strikes ";
char visible_effect_suffix[] = ".";

int report_visible_effect(struct actor_record far *actor,
                          struct effect_record far *effect)
{
    if (actor != 0 && actor->kind != 0x80 && effect->kind != 0x80 &&
        actor->row != 0 && actor->column != 0) {
        if (can_see_position(shared_actor_state.current_actor,
                             actor->row, actor->column) != 0) {
            if (effect->event_code == -32752)
                far_string_copy(visible_effect_message,
                                visible_effect_prefix_one);
            if (effect->event_code == -32751)
                far_string_copy(visible_effect_message,
                                visible_effect_prefix_two);
            far_string_append(visible_effect_message,
                              describe_actor(actor));
            far_string_append(visible_effect_message,
                              visible_effect_suffix);
            display_message(visible_effect_message);
        }
        apply_effect_chain(actor, effect);
    }
    return 1;
}
