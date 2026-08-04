#include "gstate.h"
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

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int path_reaches_coordinate();
extern int strcpy();
extern int strcat();
extern char far *format_item_display_name(struct actor_record far *actor);
extern int write_message_line();
extern void dispatch_action_chain(struct actor_record far *actor,
                               struct effect_record far *effect);

#ifndef QMAJIK_NATIVE_DATA_STAT
char visible_effect_message[64];
char visible_effect_prefix_one[] = "the light from the";
char visible_effect_prefix_two[] = "the darkness from the";
char visible_effect_suffix[] = " goes out!";
#endif

int report_visible_effect(struct actor_record far *actor,
                          struct effect_record far *effect)
{
    if (actor != 0 && actor->kind != 0x80 && effect->kind != 0x80 &&
        actor->row != 0 && actor->column != 0) {
        if (path_reaches_coordinate(shared_actor_state.current_actor,
                             actor->row, actor->column) != 0) {
            if (effect->event_code == -32752)
                strcpy(visible_effect_message,
                                visible_effect_prefix_one);
            if (effect->event_code == -32751)
                strcpy(visible_effect_message,
                                visible_effect_prefix_two);
            strcat(visible_effect_message,
                              format_item_display_name(actor));
            strcat(visible_effect_message,
                              visible_effect_suffix);
            write_message_line(visible_effect_message);
        }
        dispatch_action_chain(actor, effect);
    }
    return 1;
}
