#ifndef QMAJIK_MAP_RUNTIME_DATA_H
#define QMAJIK_MAP_RUNTIME_DATA_H

/* Canonical runtime block for map-generation state and relocated messages. */
typedef struct map_runtime_data_layout {
    unsigned char serialized_bytes_0000[22];
    void far *relocated_pointer_0001;
    void far *relocated_pointer_0002;
    void far *relocated_pointer_0003;
    void far *relocated_pointer_0004;
    void far *relocated_pointer_0005;
    void far *relocated_pointer_0006;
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
