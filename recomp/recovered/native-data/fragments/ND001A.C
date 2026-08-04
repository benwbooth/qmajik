/* Relocation-aware initialized data recovered from MAJIK.EXE. */
/* Ordinary packed Turbo C; every far pointer remains a linker fixup. */
struct nd001a_layout;
extern struct nd001a_layout nd001a;
struct nd001b_layout;
extern struct nd001b_layout nd001b;
struct nd001a_layout {
    unsigned char b0000[22];
    void far *p0001;
    void far *p0002;
    void far *p0003;
    void far *p0004;
    void far *p0005;
    void far *p0006;
};
struct nd001a_layout nd001a = {
    {
        0x00, 0x00, 0x02, 0x00, 0x03, 0x00, 0x06, 0x00, 0x01, 0x00, 0x05, 0x00, 0x09, 0x00, 0x04, 0x00,
        0x07, 0x00, 0x08, 0x00, 0x00, 0x00,
    },
    (void far *)((unsigned char far *)&nd001b + 0xa),
    (void far *)((unsigned char far *)&nd001b + 0x21),
    (void far *)((unsigned char far *)&nd001b + 0x35),
    (void far *)((unsigned char far *)&nd001b + 0x46),
    (void far *)((unsigned char far *)&nd001b + 0x4b),
    (void far *)((unsigned char far *)&nd001b + 0x50),
};
