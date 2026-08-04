#include "gstate.h"
/* Small record-effect routines recovered from MAJIK.EXE. */

#define active_record \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 323U))
extern int write_message_line();

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
char message_0432[] = "your magical energies swell";
#endif
#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
char message_048f[] = "the magical aura fades away";
#endif

#ifndef QMAJIK_EFFECTS_COMMON
#define QMAJIK_EFFECTS_COMMON

struct charge_meter {
    char unused[0x12];
    unsigned char maximum;
    unsigned char current;
};

struct effect_owner {
    char unused[0x14];
    struct charge_meter far *meter;
};

struct effect_value {
    char unused[0x12];
    int value;
};

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int add_scaled_charge(struct effect_owner far *owner,
                      struct effect_value far *effect)
{
    owner->meter->current += owner->meter->maximum * effect->value / 30;
    owner->meter->current =
        owner->meter->current > owner->meter->maximum
            ? owner->meter->maximum
            : owner->meter->current;
    if (active_record == owner)
        write_message_line(message_0432);
    return 0;
}
#endif

struct effect_node {
    struct effect_node far *next;
    char unused[4];
    unsigned flags;
    char unused_10[8];
    int value;
};

struct effect_list_owner {
    char unused[0x14];
    struct effect_node far *effects;
};

extern int detach_and_free_object_run();

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int consume_eligible_effect(struct effect_list_owner far *owner,
                            struct effect_value far *threshold)
{
    struct effect_node far *effect;

    effect = owner->effects;
    while (effect != 0) {
        if ((effect->flags & 0x8000) != 0 &&
            effect->value <= threshold->value) {
            detach_and_free_object_run(owner, effect);
            write_message_line(message_048f);
            break;
        }
        effect = effect->next;
    }
    return 1;
}
#endif

#undef active_record
