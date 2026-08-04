/* Relocation-aware initialized data recovered from MAJIK.EXE. */
/* Ordinary packed Turbo C; every far pointer remains a linker fixup. */
struct nd002a_layout;
extern struct nd002a_layout nd002a;
struct nd002a_layout {
    unsigned char b0000[4];
};
struct nd002a_layout nd002a = {
    {
        0x73, 0x31, 0x00, 0x00,
    },
};
unsigned char actor_detach_error = 0;
static unsigned char nd002a_to_actor_groups[3] = {0, 0, 0};
unsigned char actor_groups_anchor = 0;
static unsigned char nd002a_to_field_groups[3] = {0, 0, 0};
unsigned char field_groups_anchor = 0;
static unsigned char nd002a_tail[3] = {0, 0, 0};
