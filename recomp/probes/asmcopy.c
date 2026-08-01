/*
 * Inline-assembler source-shape probe for GRAPHC getfillpattern.
 * This requires Turbo C's command-line -B option.
 */

static char held[8];

void far asmcopy(char far *destination)
{
    asm push si;
    asm push di;
    asm mov si, offset held;
    asm les di, destination;
    asm mov cx, 8;
    asm cld;
    asm rep movsb;
    asm pop di;
    asm pop si;
}
