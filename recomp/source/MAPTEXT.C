/* Map messages in their original data-segment order. */
#include "maprdata.h"
map_message_data_layout map_message_data = {
    {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    },
};

char map_wall_collision_text[] = "You run into the wall!";
char map_closed_door_text[] = "The door is closed!";
char map_triggered_trap_text[] = "A trap went off!";
char map_cell_group_error_text[] = "noMa";
char map_cell_object_group_error_text[] = "noMi";
char map_misc_group_error_text[] = "noMm";
