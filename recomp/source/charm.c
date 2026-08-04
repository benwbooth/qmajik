#include "gstate.h"
/* Random charm escape recovered from MAJIK.EXE. */

struct shared_position_record {
    char unused_0000[0x143];
    void far *current_position;
};

#define shared_position \
    (*(struct shared_position_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below();
extern int write_message_line();
extern int select_record_mode();
extern int object_attempt_step();
extern int update_actor_rest();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char charmed_text[] = "you are still charmed";
#endif

int possibly_escape_charm(void far *position)
{
    int direction;

    if (random_below(20) < 2) {
        if (shared_position.current_position == position) {
            write_message_line(charmed_text);
            select_record_mode(position, 1);
        }
        while ((direction = random_below(9)) == 5)
            ;
        object_attempt_step(position, direction);
        update_actor_rest(position);
        return 1;
    }
    return 0;
}
