/* Relocation-aware map runtime data recovered from MAJIK.EXE. */
/* Byte literals serialize the original data image; pointer-slot ordinals
   are stable evidence labels, and every pointer remains a linker fixup. */
#include "maprdata.h"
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
