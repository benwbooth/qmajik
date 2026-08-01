/* Visible-target map blink wrapper recovered from MAJIK.EXE. */

struct target_blink_actor {
    char unused_0000[0x2b];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    unsigned char glyph;
};

struct target_blink_context {
    char unused_0000[0x10];
    struct target_blink_actor far *target;
};

extern int blink_map_position(unsigned char glyph, int row, int column);

int blink_visible_target(struct target_blink_context far *context)
{
    if (context->target != 0 && (context->target->flags & 0x80) == 0)
        blink_map_position(context->target->glyph,
                           context->target->row,
                           context->target->column);
    return 0;
}
