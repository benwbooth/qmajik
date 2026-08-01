/* Unnamed far-table clearing pass recovered from MAJIK.EXE. */

void far * far *gapzero_large;
void far * far *gapzero_medium;
void far * far *gapzero_small;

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
