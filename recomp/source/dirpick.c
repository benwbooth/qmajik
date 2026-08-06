#include "qapi.h"
#include "gstate.h"
/* Actor direction selection recovered from MAJIK.EXE. */

enum direction_message_offset {
    DIRECTION_CANCEL_MESSAGE_OFFSET = 370,
    DIRECTION_PROMPT_MESSAGE_OFFSET = 465,
    DIRECTION_INVALID_MESSAGE_OFFSET = 482
};

/* +0x143: the hero far pointer (0x4_06B3). */
#define current_actor \
    (*(qmajik_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* +0x114/+0x116: the map corner the view shows (0x4_0684/0x4_0686). */
#define viewport_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define viewport_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))


#define direction_cancel_message \
    QMAJIK_COMMAND_TEXT(DIRECTION_CANCEL_MESSAGE_OFFSET)
#define direction_prompt_message \
    QMAJIK_COMMAND_TEXT(DIRECTION_PROMPT_MESSAGE_OFFSET)
#define direction_invalid_message \
    QMAJIK_COMMAND_TEXT(DIRECTION_INVALID_MESSAGE_OFFSET)

/* Pick a numpad-style direction (1..9, 5 excluded) for an action: a
   monster aims at its quarry (the original passes the row delta for
   both arguments, so the column delta never weighs in) or wanders at
   random; the hero is prompted and answers with an arrow/corner key.
   Returns 0 when the hero presses escape. */
int choose_actor_direction(qmajik_actor far *actor)
{
    register int direction;

    if (actor != current_actor && actor->quarry != 0)
        return direction_from_delta(
            actor->row - actor->quarry->row,
            actor->row - actor->quarry->row);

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
        case QMAJIK_KEY_ESCAPE:
            write_message_line(direction_cancel_message);
            goto cancelled;
        case QMAJIK_KEY_HOME:
            return 7;
        case QMAJIK_KEY_END:
            return 1;
        case QMAJIK_KEY_PAGE_UP:
            return 9;
        case QMAJIK_KEY_PAGE_DOWN:
            return 3;
        case QMAJIK_KEY_LEFT:
            return 4;
        case QMAJIK_KEY_RIGHT:
            return 6;
        case QMAJIK_KEY_UP:
            return 8;
        case QMAJIK_KEY_DOWN:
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
