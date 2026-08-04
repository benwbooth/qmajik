#include "gstate.h"
/* Directional fear-action creation and messaging recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct source_effect {
    char unused_00[0x12];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x135];
    struct actor_record far *focus_actor;
    char unused_0139[10];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int apply_record_delta(struct actor_record far *from,
                                struct actor_record far *to);
extern int random_below();
extern int select_record_mode();
extern void far *create_at_head_8();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern int write_message_line();
extern char far *describe_related_owner();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char scare_action_message[157];
char scare_action_prefix[] = "the ";
char scare_action_suffix[] = " runs away";
char scare_action_self[] = "you are running away";
#endif

int create_directional_fear_action(struct actor_record far *actor,
                                   struct source_effect far *source)
{
    register int direction;

    direction = apply_record_delta(shared_actor_state.focus_actor, actor);
    if (direction == 0) {
        do {
        } while ((direction = random_below(9)) == 5);
    }

    select_record_mode(actor, 1);
    source = create_at_head_8(actor, 0xa9, source->amount, direction,
                                 0x414, 0x8c);

    if (shared_actor_state.current_actor == actor) {
        write_message_line(scare_action_self);
    } else if (find_visible_actor(shared_actor_state.current_actor->row,
                             shared_actor_state.current_actor->column,
                             actor->row, actor->column) != 0) {
        strcpy(scare_action_message, scare_action_prefix);
        strcat(scare_action_message, describe_related_owner(actor));
        strcat(scare_action_message, scare_action_suffix);
        write_message_line(scare_action_message);
    }
    return 1;
}
