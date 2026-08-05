#include "gstate.h"
/* Actor direction selection recovered from MAJIK.EXE. */

/* Partial creature-record view down to the position bytes (catalog 3). */
struct direction_actor {
    struct direction_actor far *next;       /* +0x00 */
    struct direction_actor far *previous;   /* +0x04 */
    void far *effects;                      /* +0x08: its effect chain */
    unsigned int flags;                     /* +0x0c */
    unsigned int tag;                       /* +0x0e */
    struct direction_actor far *target;     /* +0x10: quarry - what it has fixed on */
    void far *stats;                        /* +0x14: 28-byte stats block */
    void far *pack;                         /* +0x18: pack chain */
    void far *hands;                        /* +0x1c: equipment-slot pointers */
    void far *pending_cast;                 /* +0x20: spell event being cast (castcmd.c) */
    int stored_moves;                       /* +0x24: banked turn credit */
    unsigned char variant;                  /* +0x26 */
    unsigned char kind_index;               /* +0x27 */
    unsigned char level;                    /* +0x28 */
    unsigned char armour;                   /* +0x29 */
    unsigned char shield;                   /* +0x2a */
    unsigned char row;                      /* +0x2b: the square it stands on */
    unsigned char column;                   /* +0x2c */
};

/* +0x143: the hero far pointer (0x4_06B3). */
#define current_actor \
    (*(struct direction_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* +0x114/+0x116: the map corner the view shows (0x4_0684/0x4_0686). */
#define viewport_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define viewport_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))

extern int write_message_line(char far *message);
extern int random_below(int upper);
extern int direction_from_delta(int row_delta, int column_delta);
extern void gotoxy(int row, int column);
extern int read_key_code(void);

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define direction_cancel_message ((char near *)&command_message_data + 370)
#define direction_prompt_message ((char near *)&command_message_data + 465)
#define direction_invalid_message ((char near *)&command_message_data + 482)
#else
char direction_cancel_message[] = "aborted";
char direction_prompt_message[] = "which direction?";
char direction_invalid_message[1] = {0};
#endif

/* Pick a numpad-style direction (1..9, 5 excluded) for an action: a
   monster aims at its quarry (the original passes the row delta for
   both arguments, so the column delta never weighs in) or wanders at
   random; the hero is prompted and answers with an arrow/corner key.
   Returns 0 when the hero presses escape. */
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
        case 0x147:             /* home */
            return 7;
        case 0x14f:             /* end */
            return 1;
        case 0x149:             /* page up */
            return 9;
        case 0x151:             /* page down */
            return 3;
        case 0x14b:             /* left arrow */
            return 4;
        case 0x14d:             /* right arrow */
            return 6;
        case 0x148:             /* up arrow */
            return 8;
        case 0x150:             /* down arrow */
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
