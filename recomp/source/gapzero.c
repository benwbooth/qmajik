/* Unnamed far-table clearing pass recovered from MAJIK.EXE. */

#ifdef QMAJIK_NATIVE_DATA_CELL
#define gapzero_large (*(void far * far * near *)((unsigned char near *)&nd002 + 18))
#define gapzero_medium (*(void far * far * near *)((unsigned char near *)&nd002 + 10))
#define gapzero_small (*(void far * far * near *)((unsigned char near *)&nd002 + 14))
#else
void far * far *gapzero_large;
void far * far *gapzero_medium;
void far * far *gapzero_small;
#endif

int clear_unnamed_far_tables(void)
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
