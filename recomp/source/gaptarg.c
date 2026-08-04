#include "gstate.h"
/* Unnamed encoded map-target dispatch recovered from MAJIK.EXE. */

struct unnamed_target_cell {
    unsigned int object_index;
    unsigned int actor_index;
    char unused_04[4];
};

typedef struct unnamed_target_cell unnamed_target_row[50];

struct unnamed_target_selector {
    char unused_00[18];
    unsigned int encoded_position;
};

struct unnamed_target_actor {
    char unused;
};

struct unnamed_target_position {
    char unused;
};

extern unsigned char actor_detach_error;
#define target_map_cells \
    (*(unnamed_target_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 264U))
#define target_actor_table \
    (*(struct unnamed_target_actor far * far * far *) \
         (&actor_detach_error + 4U))
#define target_object_table \
    (*(struct unnamed_target_position far * far * far *) \
         &actor_detach_error)
extern int far resolve_item_impact(struct unnamed_target_actor far *actor,
                                   void far *item);
extern int far apply_mode_four_action(
    void far *owner, struct unnamed_target_position far *position);

int dispatch_unnamed_encoded_target(
    void far *owner, struct unnamed_target_selector far *selector)
{
    struct unnamed_target_actor far *actor;
    struct unnamed_target_position far *position;

    if ((actor = target_actor_table[
             target_map_cells[selector->encoded_position & 0xff]
                             [(selector->encoded_position & 0xff00) >> 8]
                                 .actor_index]) != 0) {
        resolve_item_impact(actor, owner);
    } else {
        if ((position = target_object_table[
                 target_map_cells[selector->encoded_position & 0xff]
                                 [(selector->encoded_position & 0xff00) >> 8]
                                     .object_index]) != 0)
            apply_mode_four_action(owner, position);
    }
    return 0;
}

#undef target_object_table
#undef target_actor_table
#undef target_map_cells
