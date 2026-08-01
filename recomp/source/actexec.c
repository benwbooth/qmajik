/* Actor-selected action execution recovered from MAJIK.EXE. */

struct action_auxiliary {
    char unused_00[9];
    unsigned char quality;
};

struct action_actor {
    char unused_00[0x14];
    struct action_auxiliary far *auxiliary;
    char unused_18[0x0c];
    int progress;
    char unused_26[2];
    unsigned char skill;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
};

struct action_item {
    struct action_item far *next;
    char unused_04[4];
    unsigned int definition;
    char unused_0a[2];
    unsigned int flags;
    char unused_0e[4];
    int amount;
};

struct action_definition {
    char unused_00[3];
    unsigned char amount_divisor;
    unsigned char action_code;
    char unused_05[0x1c];
};

struct action_definition action_definitions[128] = { { { 0 }, 1, 0 } };
static char action_aborted_message[] = "aborted";
int action_destination_row;
int action_destination_column;

extern struct action_actor far *action_focus_actor;
extern int select_action_target(struct action_actor far *actor,
                                int far *row, int far *column);
extern int compute_action_strength(struct action_actor far *actor,
                                   int kind, int quality);
extern int trace_selected_action(int far *row, int far *column,
                                 int selected_row, int selected_column,
                                 int strength, int action_code, int mode);
extern void apply_action_item(struct action_item far *item, int amount,
                              int row, int column);
extern int action_progress_reward(struct action_actor far *actor);
extern void show_action_message(char far *message);

int execute_selected_action(struct action_actor far *actor,
                            struct action_item far *item)
{
    int saved_row;
    int saved_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int score;
    int item_amount;
    int selected_row;
    int selected_column;
    unsigned char action_code;
    register int strength;
    register int actor_row;

    selected_row = 0;
    selected_column = 0;
    row_address = &selected_row;
    column_address = &selected_column;
    if (select_action_target(actor, row_address, column_address) == 0) {
        if (action_focus_actor == actor)
            show_action_message(action_aborted_message);
        return 0;
    }

    score = compute_action_strength(
        actor, 0x41b, actor->auxiliary->quality);
    strength = score * 10 + actor->skill * 5;
    strength = strength < 10 ? 10 : strength;
    action_code =
        action_definitions[item->definition & 0x7fff].action_code;

    actor_row = actor->row;
    saved_row = *row_address;
    actor_column = actor->column;
    saved_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (action_focus_actor != actor) {
        if (trace_selected_action(
                row_address, column_address,
                saved_row, saved_column, strength,
                action_code, 0) == 0)
            return 0;
    } else {
        trace_selected_action(row_address, column_address,
                              saved_row, saved_column, strength,
                              action_code, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    action_destination_row = actor_row;
    action_destination_column = actor_column;
    while (item != 0) {
        item_amount =
            item->amount /
            action_definitions[item->definition & 0x7fff].amount_divisor;
        apply_action_item(item, item_amount, actor_row, actor_column);
        if ((item->flags & 2) == 0)
            break;
        item = item->next;
    }

    if (action_focus_actor != actor)
        actor->progress += action_progress_reward(actor);
    return 1;
}
