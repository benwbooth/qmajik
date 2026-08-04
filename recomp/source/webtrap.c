#include "gstate.h"
/* Actor interaction with a web field recovered from MAJIK.EXE. */

struct web_status {
    char unused_00[6];
    unsigned char web_power;
};

struct web_actor {
    char unused_00[0x14];
    struct web_status far *status;
    char unused_18[0x13];
    unsigned char row;
    unsigned char column;
    char unused_2d[3];
    unsigned char flags;
};

struct web_source {
    char unused_00[0x12];
    int amount;
};

struct web_record {
    char unused_00[8];
    int duration;
};

struct web_cell {
    int list_index;
    char unused_02[6];
};

struct web_row {
    struct web_cell cells[50];
};

struct web_shared_state {
    char unused_0000[0x108];
    struct web_row far *cells;
    char unused_010c[0x37];
    struct web_actor far *current_actor;
};

extern unsigned char actor_detach_error;
#define shared_web_state \
    (*(struct web_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define web_cell_heads \
    (*(struct web_record far * far * far *)&actor_detach_error)
#ifndef web_message_buffer
extern char far shared_message_buffer[];
#define web_message_buffer shared_message_buffer
#endif

char web_escape_self[] = "you rip through the web!";
char web_escape_actor[] = " it rips through the web!";
char web_stuck_self[] = "you stick to the web!";
char web_stuck_format[] = "the %s is stuck to the web";

int apply_web_to_actor(struct web_actor far *actor,
                       struct web_source far *source)
{
    struct web_record far *web;

    if (total_actor_effect(actor, 0x406, actor->status->web_power) -
            source->amount / 6 > 17) {
        if (shared_web_state.current_actor == actor) {
            write_message_line(web_escape_self);
        } else if (find_visible_actor(
                       shared_web_state.current_actor->row,
                       shared_web_state.current_actor->column,
                       actor->row, actor->column) != 0L) {
            write_message_line(web_escape_actor);
        }
    } else {
        web = web_cell_heads[
            shared_web_state.cells[actor->row].cells[actor->column].list_index];
        if (shared_web_state.current_actor == actor) {
            write_message_line(web_stuck_self);
        } else if (find_visible_actor(
                       shared_web_state.current_actor->row,
                       shared_web_state.current_actor->column,
                       actor->row, actor->column) != 0L) {
            sprintf(web_message_buffer, web_stuck_format,
                    describe_related_owner(actor));
            write_message_line(web_message_buffer);
        }
        actor->flags |= 0x40;
        create_event_record(0, actor, 0, 0, 0, 0,
                            web->duration * 50, 0x96, 0x40);
    }
    return 0;
}


#undef web_cell_heads
#undef shared_web_state
