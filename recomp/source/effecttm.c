#include "gstate.h"
/* Timed-effect countdown recovered from MAJIK.EXE. */

struct linked_source {
    char unused_00[8];
    int kind;
    char unused_0a[8];
    int type;
};

struct actor_record {
    char unused_00[0x2d];
    unsigned char flags;
};

struct timed_effect {
    unsigned long source;
    char unused_04[8];
    int kind;
    char unused_0e[4];
    int remaining;
};

struct actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define actor_state_record \
    (*(struct actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char type_table[];
#ifndef QMAJIK_MESSAGE_BUFFER_DECLARED
extern char far message_buffer[];
#endif

static char no_longer_message[] = "you are no longer as ";

int update_timed_effect(struct actor_record far *actor,
                        struct timed_effect far *effect, int amount)
{
    unsigned long source;

    if (effect->kind != 0x80) {
        if ((actor->flags & 0x80) == 0) {
            effect->remaining -= amount;
            if (effect->remaining != 0 &&
                actor_state_record.current_actor == actor) {
                if ((source = effect->source) != 0 &&
                    ((struct linked_source far *)source)->kind == 0x49) {
                    strcpy(message_buffer, no_longer_message);
                    strcat(
                        message_buffer,
                        *(char far * far *)(
                            type_table +
                            ((struct linked_source far *)source)->type * 33 +
                            0x1b));
                    write_message_line(message_buffer);
                }
            }
            if (effect->remaining == 0)
                remove_actor_effect_chain(actor, effect);
        }
    }
    return 1;
}

#undef actor_state_record
