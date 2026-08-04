#include "gstate.h"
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

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define action_definitions ((struct action_definition near *)QMAJIK_TYPE_BYTES)
#define action_aborted_message ((char near *)9713)
#else
struct action_definition action_definitions[128] = { { { 0 }, 1, 0 } };
static char action_aborted_message[] = "aborted";
#endif

#ifdef QMAJIK_TYPEDATA_INTERNAL
#define action_destination_row (*(int near *)6625)
#define action_destination_column (*(int near *)6627)
#else
int action_destination_row;
int action_destination_column;
#endif

#define action_focus_actor \
    (*(struct action_actor far * near *)(QMAJIK_GAME_DATA_BASE + 323U))
extern int resolve_record_position();
extern int total_actor_effect();
extern int walk_visible_coordinate_line();
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define apply_action_item apply_bounded_area
#else
extern void apply_action_item(struct action_item far *item, int amount,
                              int row, int column);
#endif
extern int actor_minimum_value();
extern int write_message_line(char far *message);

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
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (action_focus_actor == actor)
            write_message_line(action_aborted_message);
        return 0;
    }

    score = total_actor_effect(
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
        if (walk_visible_coordinate_line(
                row_address, column_address,
                saved_row, saved_column, strength,
                action_code, 0) == 0)
            return 0;
    } else {
        walk_visible_coordinate_line(row_address, column_address,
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
        actor->progress += actor_minimum_value(actor);
    return 1;
}
