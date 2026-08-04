#include "gstate.h"
/* Focused-actor lingering-status message recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00;
};

struct effect_record {
    char unused_00[8];
    unsigned int kind;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char type_table[];
extern int random_below();
extern int sprintf();
extern int write_message_line();
extern int update_actor_rest();

#ifndef QMAJIK_NATIVE_DATA_STAT
char message_buffer[536];
static char lingering_status_format[] = "you are still %s";
#endif

int report_lingering_status(struct actor_record far *actor,
                            struct effect_record far *effect)
{
    if (shared_actor_state.current_actor == actor) {
        if (random_below(10) < 6) {
            sprintf(
                message_buffer, lingering_status_format,
                *(char far * far *)(
                    type_table + (effect->kind & 0x7fff) * 33 + 0x1b));
            write_message_line(message_buffer);
        }
    }
    update_actor_rest(actor);
    return 1;
}
