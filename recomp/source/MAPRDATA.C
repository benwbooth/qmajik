/* Relocation-aware map runtime data recovered from MAJIK.EXE. */
/* Byte literals serialize the original data image; pointer-slot ordinals
   are stable evidence labels, and every pointer remains a linker fixup. */
typedef struct map_runtime_data_layout map_runtime_data_layout;
extern map_runtime_data_layout map_runtime_data;
#ifndef QMAJIK_MAP_MESSAGE_DATA_TYPE_DEFINED
#define QMAJIK_MAP_MESSAGE_DATA_TYPE_DEFINED
typedef struct map_message_data_layout map_message_data_layout;
#endif
extern map_message_data_layout map_message_data;
struct map_runtime_data_layout {
    unsigned char serialized_bytes_0000[22];
    void far *relocated_pointer_0001;
    void far *relocated_pointer_0002;
    void far *relocated_pointer_0003;
    void far *relocated_pointer_0004;
    void far *relocated_pointer_0005;
    void far *relocated_pointer_0006;
};
map_runtime_data_layout map_runtime_data = {
    {
        0x00, 0x00, 0x02, 0x00, 0x03, 0x00, 0x06, 0x00, 0x01, 0x00, 0x05, 0x00, 0x09, 0x00, 0x04, 0x00,
        0x07, 0x00, 0x08, 0x00, 0x00, 0x00,
    },
    (void far *)((unsigned char far *)&map_message_data + 0xa),
    (void far *)((unsigned char far *)&map_message_data + 0x21),
    (void far *)((unsigned char far *)&map_message_data + 0x35),
    (void far *)((unsigned char far *)&map_message_data + 0x46),
    (void far *)((unsigned char far *)&map_message_data + 0x4b),
    (void far *)((unsigned char far *)&map_message_data + 0x50),
};
