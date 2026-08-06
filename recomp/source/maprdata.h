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
    unsigned char serialized_bytes_0000[85];
} map_message_data_layout;

extern map_runtime_data_layout map_runtime_data;
extern map_message_data_layout map_message_data;

#endif
