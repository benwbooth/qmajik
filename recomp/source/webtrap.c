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

extern struct web_shared_state shared_web_state;
extern struct web_record far * far *web_cell_heads;
extern char far web_message_buffer[];
extern int web_actor_value(struct web_actor far *actor, int kind, int power);
extern void display_web_message(char far *message);
extern long web_position_difference(int first_row, int first_column,
                                    int second_row, int second_column);
extern char far *web_actor_name(struct web_actor far *actor);
extern void format_web_message(char far *buffer, char far *format,
                               char far *name);
extern void schedule_web_event(int first, struct web_actor far *actor,
                               int second, int third, int fourth, int fifth,
                               int duration, int event, int flags);

char web_escape_self[] = "you rip through the web!";
char web_escape_actor[] = " it rips through the web!";
char web_stuck_self[] = "you stick to the web!";
char web_stuck_format[] = "the %s is stuck to the web";

int apply_web_to_actor(struct web_actor far *actor,
                       struct web_source far *source)
{
    struct web_record far *web;

    if (web_actor_value(actor, 0x406, actor->status->web_power) -
            source->amount / 6 > 17) {
        if (shared_web_state.current_actor == actor) {
            display_web_message(web_escape_self);
        } else if (web_position_difference(
                       shared_web_state.current_actor->row,
                       shared_web_state.current_actor->column,
                       actor->row, actor->column) != 0L) {
            display_web_message(web_escape_actor);
        }
    } else {
        web = web_cell_heads[
            shared_web_state.cells[actor->row].cells[actor->column].list_index];
        if (shared_web_state.current_actor == actor) {
            display_web_message(web_stuck_self);
        } else if (web_position_difference(
                       shared_web_state.current_actor->row,
                       shared_web_state.current_actor->column,
                       actor->row, actor->column) != 0L) {
            format_web_message(web_message_buffer, web_stuck_format,
                               web_actor_name(actor));
            display_web_message(web_message_buffer);
        }
        actor->flags |= 0x40;
        schedule_web_event(0, actor, 0, 0, 0, 0,
                           web->duration * 50, 0x96, 0x40);
    }
    return 0;
}
