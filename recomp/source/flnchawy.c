#include "gstate.h"
/* Actor flinch/displacement action recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[8];
    void far *items;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int play_sound_effect();
extern int write_message_line();
extern int strcpy();
extern int strcat();
extern char far *describe_related_owner();
extern void far *find_record_by_key_8();
extern void apply_escalating_wound();

#ifndef QMAJIK_NATIVE_DATA_STAT
char flinch_message_buffer[157];
char flinch_message_prefix[] = "the ";
char flinch_message_self[] = "you are splashed!";
char flinch_message_suffix[] = " is splashed";
char flinch_message_blocked[] =
    "fortunately you can breathe water!";
#endif

int process_flinch(struct actor_record far *actor, void far *source)
{
    if (shared_actor_state.current_actor == actor) {
        play_sound_effect(11);
        write_message_line(flinch_message_self);
    } else {
        strcpy(flinch_message_buffer, flinch_message_prefix);
        strcat(flinch_message_buffer, describe_related_owner(actor));
        strcat(flinch_message_buffer, flinch_message_suffix);
        write_message_line(flinch_message_buffer);
    }

    if (find_record_by_key_8(actor->items, 0x5d) != 0) {
        if (shared_actor_state.current_actor == actor)
            write_message_line(flinch_message_blocked);
    } else {
        apply_escalating_wound(actor, source);
    }
    return 0;
}
