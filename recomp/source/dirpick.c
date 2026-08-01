/* Actor direction selection recovered from MAJIK.EXE. */

struct direction_actor {
    char unused_00[0x10];
    struct direction_actor far *target;
    char unused_14[0x17];
    unsigned char row;
    unsigned char column;
};

extern struct direction_actor far * far current_actor;
extern int far viewport_row;
extern int far viewport_column;

extern void display_direction_message(char far *message);
extern int random_below(int upper);
extern int direction_from_delta(int row_delta, int column_delta);
extern void position_direction_cursor(int row, int column);
extern int read_direction_key(void);

char direction_cancel_message[1] = {0};
char direction_prompt_message[1] = {0};
char direction_invalid_message[1] = {0};

int choose_actor_direction(struct direction_actor far *actor)
{
    register int direction;

    if (actor != current_actor && actor->target != 0)
        return direction_from_delta(
            actor->row - actor->target->row,
            actor->row - actor->target->row);

    if (actor != current_actor) {
        do {
        } while ((direction = random_below(9)) == 5);
        return direction;
    }

    display_direction_message(direction_prompt_message);
    position_direction_cursor(
        actor->row - viewport_row + 1,
        actor->column - viewport_column + 1);

    direction = 0;
    for (;;) {
        direction = read_direction_key();
        switch (direction) {
        case 0x1b:
            display_direction_message(direction_cancel_message);
            goto cancelled;
        case 0x147:
            return 7;
        case 0x14f:
            return 1;
        case 0x149:
            return 9;
        case 0x151:
            return 3;
        case 0x14b:
            return 4;
        case 0x14d:
            return 6;
        case 0x148:
            return 8;
        case 0x150:
            return 2;
        default:
            display_direction_message(direction_invalid_message);
            break;
        }
    }

cancelled:
    return 0;
}
