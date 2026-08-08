#ifndef QMAJIK_MENU_TYPES_H
#define QMAJIK_MENU_TYPES_H

#include "display.h"

enum qmajik_menu_layout {
    QMAJIK_MENU_LABEL_TAIL_BYTES = 59,
    QMAJIK_MENU_TEXT_BYTES = 60,
    QMAJIK_MENU_BUFFER_CAPACITY = 52,
    QMAJIK_MENU_BUFFER_LAST_INDEX = 51,
    QMAJIK_MENU_SCREEN_CAPACITY = 64,
    QMAJIK_MENU_WORK_ENTRY_CAPACITY = QMAJIK_MENU_BUFFER_CAPACITY + 1
};

/* Every menu slot is the same 64-byte record.  The first caption byte
   doubles as the keyboard selection key in keyed menus. */
typedef struct qmajik_menu_entry {
    char text[QMAJIK_MENU_TEXT_BYTES];
    union {
        void far *record;
        long storage;
    } target;
} qmajik_menu_entry;

#endif
