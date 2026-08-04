/* Relocation-aware initialized data recovered from MAJIK.EXE. */
/* Ordinary packed Turbo C; every far pointer remains a linker fixup. */
struct nd002a_layout {
    unsigned char b0000[4];
};
static struct nd002a_layout nd002a = {
    {
        0x73, 0x31, 0x00, 0x00,
    },
};
unsigned char actor_detach_error = 0;
static unsigned char nd002a_tail[11] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
