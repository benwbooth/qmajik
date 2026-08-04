/* Square list-table clearing pass recovered from MAJIK.EXE. */

#ifdef QMAJIK_NATIVE_DATA_CELL
/* The three per-square list tables (catalog 9): record lists at
   0x4_0AD2 (1000 slots), floor lists at 0x4_0ACA (300 slots),
   creature lists at 0x4_0ACE (65 slots). */
#define gapzero_large (*(void far * far * near *)((unsigned char near *)&nd002 + 18))
#define gapzero_medium (*(void far * far * near *)((unsigned char near *)&nd002 + 10))
#define gapzero_small (*(void far * far * near *)((unsigned char near *)&nd002 + 14))
#else
void far * far *gapzero_large;
void far * far *gapzero_medium;
void far * far *gapzero_small;
#endif

/* Null every slot of the record-, floor- and creature-list tables. */
int clear_square_list_tables(void)
{
    int index;

    for (index = 0; index < 1000; ++index) {
        gapzero_large[index] = 0;
    }
    for (index = 0; index < 300; ++index) {
        gapzero_medium[index] = 0;
    }
    for (index = 0; index < 65; ++index) {
        gapzero_small[index] = 0;
    }
    return 0;
}
