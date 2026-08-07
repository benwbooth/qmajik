#ifndef QMAJIK_MAP_RUNTIME_DATA_H
#define QMAJIK_MAP_RUNTIME_DATA_H

/* Canonical runtime block for map-generation state and relocated messages. */
typedef struct map_runtime_data_layout {
    unsigned char map_generation_state[22];
    char far *wall_collision_text;
    char far *closed_door_text;
    char far *triggered_trap_text;
    char far *cell_group_error_text;
    char far *cell_object_group_error_text;
    char far *misc_group_error_text;
} map_runtime_data_layout;

typedef struct map_message_data_layout {
    unsigned char reserved_prefix[10];
} map_message_data_layout;

extern map_runtime_data_layout map_runtime_data;
extern map_message_data_layout map_message_data;
extern char map_wall_collision_text[];
extern char map_closed_door_text[];
extern char map_triggered_trap_text[];
extern char map_cell_group_error_text[];
extern char map_cell_object_group_error_text[];
extern char map_misc_group_error_text[];

#endif
