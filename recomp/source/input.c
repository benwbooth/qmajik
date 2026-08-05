#include "qconst.h"
/* Blocking key reader recovered from MAJIK.EXE (READ_KEY, MAJIK+0x072E4). */

extern unsigned bioskey(int command);

/* Blocks on bioskey(0) and answers the ASCII code, or the scan code
   raised by the extended-key base for arrows and friends. */
unsigned read_key_code(void)
{
    unsigned key;
    unsigned ascii;
    unsigned scan;

    key = bioskey(0);
    ascii = key & QMAJIK_LOW_BYTE_MASK;
    scan = (key & QMAJIK_HIGH_BYTE_MASK) >> 8;
    return ascii == 0 ? scan + QMAJIK_EXTENDED_KEY_BASE : ascii;
}
