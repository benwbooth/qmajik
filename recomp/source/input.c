/* Blocking key reader recovered from MAJIK+0x072E4. */

extern unsigned bios_key(int command);

unsigned read_key_code(void)
{
    unsigned key;
    unsigned ascii;
    unsigned scan;

    key = bios_key(0);
    ascii = key & 0xff;
    scan = (key & 0xff00) >> 8;
    return ascii == 0 ? scan + 0x100 : ascii;
}
