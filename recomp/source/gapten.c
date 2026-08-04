#include "gstate.h"
/* Unnamed ten-actor population pass recovered from MAJIK.EXE. */

#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))
extern void far *create_generated_actor();
extern int place_map_object();

int populate_ten_unnamed_actors(void)
{
    int index;
    void far *object;

    for (index = 0; index < 10; ++index) {
        object = create_generated_actor(9, 7, -1, current_level, -1, -1);
        if (object != 0)
            place_map_object(0, 0, object);
    }
    return 0;
}
