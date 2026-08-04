#include "gstate.h"
/* Global sleep transition pass recovered from MAJIK.EXE. */

struct actor_record {
    struct actor_record far *next;
    char unused_04[0x0c];
    void far *sleep_link;
    char unused_14[0x13];
    unsigned char actor_kind;
    char unused_28[3];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct shared_actor_state_record {
    char unused_0000[0x13f];
    struct actor_record far *actors;
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record *)QMAJIK_GAME_DATA_BASE)
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern char far *describe_related_owner();
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern int sprintf();
extern int write_message_line();
extern void select_record_mode();

static char opens_eyes_format[] = "the %s opens his eyes!";
static char falls_asleep_format[] = "the %s falls asleep!";

int wake_matching_actors(void)
{
    struct actor_record far *actor;

    actor = shared_actor_state.actors;
    while (actor != 0) {
        if (actor->actor_kind == 5) {
            if (shared_actor_state.current_actor != actor) {
                if ((actor->flags & 2) != 0) {
                    if (find_visible_actor(
                            shared_actor_state.current_actor->row,
                            shared_actor_state.current_actor->column,
                            actor->row, actor->column) != 0) {
                        sprintf(message_buffer, opens_eyes_format,
                                describe_related_owner(actor));
                        write_message_line(message_buffer);
                    }
                    actor->sleep_link = shared_actor_state.current_actor;
                    select_record_mode(actor, 1);
                }
            }
        }
        actor = actor->next;
    }
    return 0;
}

int put_matching_actors_to_sleep(void)
{
    struct actor_record far *actor;

    actor = shared_actor_state.actors;
    while (actor != 0) {
        if (actor->actor_kind == 5) {
            if (shared_actor_state.current_actor != actor) {
                if (find_visible_actor(
                        shared_actor_state.current_actor->row,
                        shared_actor_state.current_actor->column,
                        actor->row, actor->column) != 0) {
                    sprintf(message_buffer, falls_asleep_format,
                            describe_related_owner(actor));
                    write_message_line(message_buffer);
                }
                actor->sleep_link = 0;
                select_record_mode(actor, 2);
            }
        }
        actor = actor->next;
    }
    return 0;
}
