#include "gstate.h"
/* Actor release and residual-effect cleanup recovered from MAJIK.EXE. */

struct effect_record {
    struct effect_record far *next;
    char unused_04[8];
    int kind;
};

struct actor_record {
    char unused_00[8];
    struct effect_record far *effects;
    void far *first_link;
    void far *second_link;
    char unused_14[0x17];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

struct display_state_record {
    char unused_0000[0x13b];
    struct display_cell far (*cells)[50];
};

#define display_state_record \
    (*(struct display_state_record *)QMAJIK_GAME_DATA_BASE)
extern int remove_actor_effect_chain();

static char freed_message[] = "it is freed";

int release_bound_actor(struct actor_record far *actor,
                        struct effect_record far *effect)
{
    if ((actor->flags & 0x80) == 0 && actor->first_link != 0 &&
        (effect == 0 || effect->kind != 0x80)) {
        select_record_mode(actor, 1);
        actor->first_link = 0;
        actor->second_link = 0;
        write_message_line(freed_message);

        effect = (struct effect_record far *)find_record_by_key_8(
            actor->effects, 0x58);
        if (effect != 0)
            remove_actor_effect_chain(actor, effect);

        effect = (struct effect_record far *)find_record_by_key_8(
            actor->effects, 0x59);
        if (effect != 0) {
remove_residual_effect:
            remove_actor_effect_chain(actor, effect);
        }
        effect = (struct effect_record far *)find_record_by_key_8(
            actor->effects, 0x81);
        if (effect != 0)
            goto remove_residual_effect;
        display_state_record.cells[actor->row][actor->column].flags |= 1;
    }
    return 1;
}
