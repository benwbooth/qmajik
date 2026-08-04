#include "gstate.h"
/* Actor direction selection recovered from MAJIK.EXE. */

struct direction_actor {
    char unused_00[0x10];
    struct direction_actor far *target;
    char unused_14[0x17];
    unsigned char row;
    unsigned char column;
};

#define current_actor \
    (*(struct direction_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define viewport_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define viewport_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))

extern int write_message_line(char far *message);
extern int random_below(int upper);
extern int direction_from_delta(int row_delta, int column_delta);
extern void gotoxy(int row, int column);
extern int read_key_code(void);

#ifdef QMAJIK_NATIVE_DATA_C172
#define direction_cancel_message ((char near *)&nd006 + 370)
#define direction_prompt_message ((char near *)&nd006 + 465)
#define direction_invalid_message ((char near *)&nd006 + 482)
#else
char direction_cancel_message[] = "aborted";
char direction_prompt_message[] = "which direction?";
char direction_invalid_message[1] = {0};
#endif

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

    write_message_line(direction_prompt_message);
    gotoxy(
        actor->row - viewport_row + 1,
        actor->column - viewport_column + 1);

    direction = 0;
    for (;;) {
        direction = read_key_code();
        switch (direction) {
        case 0x1b:
            write_message_line(direction_cancel_message);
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
            write_message_line(direction_invalid_message);
            break;
        }
    }

cancelled:
    return 0;
}

#undef viewport_column
#undef viewport_row
#undef current_actor
