#include "gstate.h"
/* Randomized intoxication/status changes recovered from MAJIK.EXE. */

struct intoxication_status {
    char unused_0000[6];
    unsigned char first_attribute;
    unsigned char second_attribute;
    char unused_0008[0x11];
    unsigned char intoxication;
};

struct intoxication_actor {
    char unused_0000[0x14];
    struct intoxication_status far *status;
    char unused_0018[0x13];
    unsigned char row;
    unsigned char column;
};

struct intoxication_shared_state {
    char unused_0000[0x143];
    struct intoxication_actor far *current_actor;
};

#define shared_intoxication_state \
    (*(struct intoxication_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int random_below();
extern int write_message_line();
extern int path_reaches_coordinate();
extern int strcpy();
extern char far *describe_related_owner();
extern int strcat();
extern void process_all_stages(struct intoxication_actor far *actor);

#ifndef QMAJIK_NATIVE_DATA_STAT
char intoxication_message_buffer[160];
char intoxication_prefix[] = "the ";
char intoxication_seen_suffix[] = " is stiffening";
char intoxication_first_message[] = "you are stiffening";
char intoxication_second_message[] = "you are slower";
char intoxication_third_message[] = "you are weaker";
char intoxication_fourth_message[] = "you are less agile";
#endif

int apply_random_intoxication(struct intoxication_actor far *actor)
{
    if (random_below(20) < 11) {
        if (shared_intoxication_state.current_actor == actor) {
            write_message_line(intoxication_first_message);
        } else if (path_reaches_coordinate(
                       shared_intoxication_state.current_actor,
                       actor->row, actor->column) != 0) {
            strcpy(intoxication_message_buffer,
                                intoxication_prefix);
            strcat(intoxication_message_buffer,
                                 describe_related_owner(actor));
            strcat(intoxication_message_buffer,
                                 intoxication_seen_suffix);
            write_message_line(intoxication_message_buffer);
        }

        if (random_below(20) < 11) {
            if (shared_intoxication_state.current_actor == actor)
                write_message_line(intoxication_second_message);
            ++actor->status->intoxication;
        }
        if (random_below(20) < 11) {
            if (shared_intoxication_state.current_actor == actor)
                write_message_line(intoxication_third_message);
            --actor->status->first_attribute;
        }
        if (random_below(20) < 11) {
            if (shared_intoxication_state.current_actor == actor)
                write_message_line(intoxication_fourth_message);
            --actor->status->second_attribute;
        }

        if (shared_intoxication_state.current_actor == actor)
            process_all_stages(actor);
    }
    return 0;
}
