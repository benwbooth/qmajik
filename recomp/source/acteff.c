#include "gstate.h"
/* Positioned actor-effect chain application recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x24];
    int value;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct effect_record {
    struct effect_record far *next;
    char unused_04[4];
    unsigned int kind;
    char unused_0a[2];
    unsigned int flags;
    char unused_0e[4];
    int amount;
};

struct type_definition {
    char unused_00[3];
    unsigned char divisor;
    char unused_04[29];
};

struct actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#ifndef QMAJIK_EFFECT_TRANSLATION_UNIT
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#else
extern struct type_definition type_table[];
#define QMAJIK_TYPE_BYTES type_table
#endif
#endif
#define actor_state \
    (*(struct actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int apply_bounded_area();
extern int actor_minimum_value();

#ifdef QMAJIK_TYPEDATA_INTERNAL
#define positioned_actor_row (*(int near *)6625)
#define positioned_actor_column (*(int near *)6627)
#else
int positioned_actor_row;
int positioned_actor_column;
#endif

int apply_actor_effect_chain(struct actor_record far *actor,
                             struct effect_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    positioned_actor_row = row;
    positioned_actor_column = column;

    while (record != 0) {
        scaled_amount = record->amount /
            ((struct type_definition near *)QMAJIK_TYPE_BYTES)
                [record->kind & 0x7fff].divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & 2) == 0)
            break;
        record = record->next;
    }
    if (actor_state.current_actor != actor)
        actor->value += actor_minimum_value(actor);
    return 1;
}
