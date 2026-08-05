#include "qapi.h"
#include "qconst.h"
/* Key acquisition and routed-input helper recovered from MAJIK.EXE. */

extern int far input_context;
extern char far last_key;

int read_and_route_key(void)
{
    register int column;
    register int row;
    int key;

    row = read_cursor_row();
    column = read_cursor_column();
    key = read_routed_key();
    if (key != QMAJIK_KEY_ESCAPE) {
        last_key = key;
        route_key(input_context, column, row, &last_key);
    }
    return key;
}
