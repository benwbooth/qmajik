#include "gstate.h"
/* Actor removal, messaging, and linked cleanup recovered from MAJIK.EXE. */

struct actor_record {
    struct actor_record far *next;
    char unused_04[9];
    unsigned char row;
    unsigned char column;
    char unused_0f;
    int kind;
    char unused_12[2];
    void far *effects;
};

struct effect_record {
    struct effect_record far *next;
    char unused_04[14];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd003a;
#define effect_action_table \
    ((void far * far *)(&nd003a + 16944U))
extern int detach_object_chain();
extern int path_reaches_coordinate();
extern int strcpy();
extern int strcat();
extern int write_message_line();
extern char far *format_item_display_name();
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * find_record_by_key_8();
#else
extern void far * find_record_by_key_8();
#endif
extern int clear_bytes();
extern int release_pooled_chain();

char actor_removal_prefix[] = "The";
char actor_removal_suffix[] = " is destroyed";
#ifndef actor_removal_message
extern char far shared_message_buffer[];
#define actor_removal_message shared_message_buffer
#endif

void far *remove_actor_record(struct actor_record far *actor,
                              void far *announce_source)
{
    struct actor_record far *cursor;
    struct effect_record far *effect;

    if (actor->kind == 0x80)
        return 0;

    if (actor->row != 0 && actor->column != 0)
        detach_object_chain(actor);

    if (announce_source != 0 &&
        path_reaches_coordinate(shared_actor_state.current_actor,
                      actor->row, actor->column) != 0) {
        strcpy(actor_removal_message,
                            actor_removal_prefix);
        strcat(actor_removal_message, format_item_display_name(actor));
        strcat(actor_removal_message,
                             actor_removal_suffix);
        write_message_line(actor_removal_message);
    }

    cursor = actor;
    while (cursor != 0) {
        if ((effect = find_record_by_key_8(cursor->effects, 0x95)) != 0)
            clear_bytes(effect_action_table[effect->amount], 0x28);
        cursor = cursor->next;
    }
    release_pooled_chain(actor);
    return 0;
}
