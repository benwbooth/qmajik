/* Targeted actor interaction and follow-up recovered from MAJIK.EXE. */

struct interaction_record {
    struct interaction_record far *next;
};

struct interaction_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[4];
    struct interaction_actor far *target;
    char unused_14[0x10];
    int action_progress;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct interaction_shared_state {
    char unused_0000[0x143];
    struct interaction_actor far *current_actor;
};

extern struct interaction_shared_state interaction_shared;
extern struct interaction_record far *find_interaction_record(
    void far *records, int kind);
extern int random_interaction_direction(int limit);
extern int try_interaction_direction(struct interaction_actor far *actor,
                                     int direction);
extern long interaction_position_visible(int first_row, int first_column,
                                         int second_row, int second_column);
extern void start_interaction_message(int channel, char near *buffer,
                                      char far *fragment);
extern void append_interaction_message(int channel, char near *buffer,
                                       char far *fragment);
extern void show_interaction_message(int channel, char near *buffer);
extern char far *interaction_actor_name(struct interaction_actor far *actor);
extern void remove_interaction_record(struct interaction_actor far *actor,
                                      struct interaction_record far *record);
extern int attempt_target_interaction(struct interaction_actor far *actor,
                                      struct interaction_actor far *target);
extern void wait_for_interaction(int ticks);
extern void apply_target_followup(struct interaction_actor far *actor,
                                  struct interaction_actor far *target);
extern int interaction_action_divisor(struct interaction_actor far *actor);
extern int interaction_action_progress(struct interaction_actor far *actor);

char interaction_message_buffer[157];
char interaction_prefix[] = "the ";
char interaction_first_suffix[] = " moves toward ";
char interaction_current_suffix[] = "you";
char interaction_other_prefix[] = "the ";
char interaction_second_suffix[] = " reacts to ";

int process_target_interaction(struct interaction_actor far *actor,
                               struct interaction_record far *record)
{
    struct interaction_actor far *target;
    register int direction;

    if (find_interaction_record(actor->records, 0x89) != 0) {
        do {
        } while ((direction = random_interaction_direction(9)) == 5);
        direction = try_interaction_direction(actor, direction);
        return direction;
    }

    target = actor->target;
    if (target == 0)
        return 0;

    if (interaction_position_visible(
            interaction_shared.current_actor->row,
            interaction_shared.current_actor->column,
            actor->row, actor->column) != 0) {
        start_interaction_message(6, interaction_message_buffer,
                                  interaction_prefix);
        append_interaction_message(6, interaction_message_buffer,
                                   interaction_actor_name(actor));
        append_interaction_message(6, interaction_message_buffer,
                                   interaction_first_suffix);
        if (actor->target == interaction_shared.current_actor) {
            append_interaction_message(6, interaction_message_buffer,
                                       interaction_current_suffix);
        } else {
            append_interaction_message(6, interaction_message_buffer,
                                       interaction_other_prefix);
            append_interaction_message(6, interaction_message_buffer,
                                       interaction_actor_name(target));
        }
        show_interaction_message(6, interaction_message_buffer);
    }

    if ((record = find_interaction_record(target->records, 0x1a)) != 0)
        remove_interaction_record(target, record);

    if (attempt_target_interaction(actor, target) != 0) {
        wait_for_interaction(1);
        if (interaction_position_visible(
                interaction_shared.current_actor->row,
                interaction_shared.current_actor->column,
                actor->row, actor->column) != 0) {
            start_interaction_message(6, interaction_message_buffer,
                                      interaction_prefix);
            append_interaction_message(6, interaction_message_buffer,
                                       interaction_actor_name(actor));
            append_interaction_message(6, interaction_message_buffer,
                                       interaction_second_suffix);
            if (actor->target == interaction_shared.current_actor) {
                append_interaction_message(6, interaction_message_buffer,
                                           interaction_current_suffix);
            } else {
                append_interaction_message(6, interaction_message_buffer,
                                           interaction_other_prefix);
                append_interaction_message(6, interaction_message_buffer,
                                           interaction_actor_name(target));
            }
            show_interaction_message(6, interaction_message_buffer);
        }
        apply_target_followup(actor, target);
    }

    direction = interaction_action_divisor(actor);
    actor->action_progress +=
        interaction_action_progress(actor) / direction + 1;
    return 1;
}
