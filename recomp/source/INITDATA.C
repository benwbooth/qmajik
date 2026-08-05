/* Relocation-aware movement and startup data recovered from MAJIK.EXE. */
/* Byte literals serialize the original data image; pointer-slot ordinals
   are stable evidence labels, and every pointer remains a linker fixup. */
typedef struct movement_and_startup_data_layout
    movement_and_startup_data_layout;
extern movement_and_startup_data_layout movement_and_startup_data;
#ifndef QMAJIK_STARTUP_MESSAGE_DATA_TYPE_DEFINED
#define QMAJIK_STARTUP_MESSAGE_DATA_TYPE_DEFINED
typedef struct startup_message_data_layout startup_message_data_layout;
#endif
extern startup_message_data_layout startup_message_data;
struct movement_and_startup_data_layout {
    unsigned char serialized_bytes_0000[74];
    void far *relocated_pointer_0001;
    void far *relocated_pointer_0002;
    void far *relocated_pointer_0003;
    void far *relocated_pointer_0004;
    void far *relocated_pointer_0005;
    void far *relocated_pointer_0006;
    void far *relocated_pointer_0007;
    void far *relocated_pointer_0008;
    void far *relocated_pointer_0009;
    void far *relocated_pointer_0010;
    void far *relocated_pointer_0011;
    void far *relocated_pointer_0012;
    void far *relocated_pointer_0013;
    void far *relocated_pointer_0014;
    void far *relocated_pointer_0015;
    void far *relocated_pointer_0016;
    void far *relocated_pointer_0017;
    void far *relocated_pointer_0018;
    void far *relocated_pointer_0019;
    void far *relocated_pointer_0020;
    void far *relocated_pointer_0021;
    void far *relocated_pointer_0022;
    void far *relocated_pointer_0023;
    void far *relocated_pointer_0024;
    void far *relocated_pointer_0025;
    void far *relocated_pointer_0026;
    void far *relocated_pointer_0027;
    void far *relocated_pointer_0028;
    void far *relocated_pointer_0029;
    void far *relocated_pointer_0030;
    void far *relocated_pointer_0031;
    void far *relocated_pointer_0032;
    void far *relocated_pointer_0033;
    void far *relocated_pointer_0034;
    void far *relocated_pointer_0035;
    void far *relocated_pointer_0036;
    unsigned char serialized_bytes_0037[72];
};
movement_and_startup_data_layout movement_and_startup_data = {
    {
        0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x01, 0x00, 0xff, 0xff, 0x00, 0x00, 0x01, 0x00, 0xff, 0xff,
        0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x04, 0x00, 0x03, 0x00, 0x01, 0x00,
        0x06, 0x00, 0x02, 0x00, 0x01, 0x00, 0x07, 0x00, 0x05, 0x00, 0x05, 0x00, 0x09, 0x00, 0x03, 0x00,
        0x04, 0x00, 0x08, 0x00, 0x07, 0x00, 0x09, 0x00, 0x08, 0x00, 0x06, 0x00, 0x00, 0x00, 0x0a, 0x00,
        0x17, 0x00, 0x0e, 0x00, 0x00, 0x00, 0xe8, 0x03, 0x00, 0x00,
    },
    (void far *)((unsigned char far *)&startup_message_data + 0x87),
    (void far *)((unsigned char far *)&startup_message_data + 0x9f),
    (void far *)((unsigned char far *)&startup_message_data + 0xa6),
    (void far *)((unsigned char far *)&startup_message_data + 0xaf),
    (void far *)((unsigned char far *)&startup_message_data + 0xb6),
    (void far *)((unsigned char far *)&startup_message_data + 0xc7),
    (void far *)((unsigned char far *)&startup_message_data + 0xd5),
    (void far *)((unsigned char far *)&startup_message_data + 0xe5),
    (void far *)((unsigned char far *)&startup_message_data + 0xec),
    (void far *)((unsigned char far *)&startup_message_data + 0xf6),
    (void far *)((unsigned char far *)&startup_message_data + 0xfe),
    (void far *)((unsigned char far *)&startup_message_data + 0x104),
    (void far *)((unsigned char far *)&startup_message_data + 0x10a),
    (void far *)((unsigned char far *)&startup_message_data + 0x110),
    (void far *)((unsigned char far *)&startup_message_data + 0x118),
    (void far *)((unsigned char far *)&startup_message_data + 0x120),
    (void far *)((unsigned char far *)&startup_message_data + 0x13f),
    (void far *)((unsigned char far *)&startup_message_data + 0x157),
    (void far *)((unsigned char far *)&startup_message_data + 0x172),
    (void far *)((unsigned char far *)&startup_message_data + 0x182),
    (void far *)((unsigned char far *)&startup_message_data + 0x195),
    (void far *)((unsigned char far *)&startup_message_data + 0x1a6),
    (void far *)((unsigned char far *)&startup_message_data + 0x1ad),
    (void far *)((unsigned char far *)&startup_message_data + 0x1b5),
    (void far *)((unsigned char far *)&startup_message_data + 0x1c8),
    (void far *)((unsigned char far *)&startup_message_data + 0x1d1),
    (void far *)((unsigned char far *)&startup_message_data + 0x1d8),
    (void far *)((unsigned char far *)&startup_message_data + 0x1ea),
    (void far *)((unsigned char far *)&startup_message_data + 0x1fa),
    (void far *)((unsigned char far *)&startup_message_data + 0x208),
    (void far *)((unsigned char far *)&startup_message_data + 0x216),
    (void far *)((unsigned char far *)&startup_message_data + 0x21d),
    (void far *)((unsigned char far *)&startup_message_data + 0x224),
    (void far *)((unsigned char far *)&startup_message_data + 0x23b),
    (void far *)((unsigned char far *)&startup_message_data + 0x24f),
    (void far *)((unsigned char far *)&startup_message_data + 0x25e),
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    },
};
