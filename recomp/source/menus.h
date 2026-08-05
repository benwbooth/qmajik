#ifndef QMAJIK_MENU_TYPES_H
#define QMAJIK_MENU_TYPES_H

#include "display.h"

enum qmajik_menu_layout {
    QMAJIK_MENU_LABEL_TAIL_BYTES = 59,
    QMAJIK_MENU_TEXT_BYTES = 60,
    QMAJIK_MENU_BUFFER_CAPACITY = 52,
    QMAJIK_MENU_BUFFER_LAST_INDEX = 51,
    QMAJIK_MENU_SCREEN_CAPACITY = 64,
    QMAJIK_MENU_RIGHT_HAND_LABEL_OFFSET = 114,
    QMAJIK_MENU_LEFT_HAND_LABEL_OFFSET = 118,
    QMAJIK_MENU_NOTHING_SELECTED_POINTER_OFFSET = 16,
    QMAJIK_MENU_ACTION_BLOCKED_POINTER_OFFSET = 20,
    QMAJIK_MENU_ENTRY_DATA_OFFSET = 178,
    QMAJIK_MENU_LABEL_DATA_OFFSET = 3570,
    QMAJIK_MENU_LABEL_COUNTER_OFFSET = 3778,
    QMAJIK_MENU_ENTRY_COUNT_OFFSET = 3780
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

/* Accessors take the serialized menu-data anchor as an argument so this
   header does not need to redeclare its generated struct type. */
#define QMAJIK_MENU_LIST_COUNT_NEAR(anchor)                         \
    (*(int near *)((unsigned char near *)&(anchor) +                \
                   QMAJIK_MENU_ENTRY_COUNT_OFFSET))
#define QMAJIK_MENU_LIST_COUNT_FAR(anchor)                          \
    (*(int far *)((unsigned char far *)&(anchor) +                  \
                  QMAJIK_MENU_ENTRY_COUNT_OFFSET))
#define QMAJIK_MENU_ACTION_BLOCKED_NEAR(anchor)                     \
    (*(char far * near *)((unsigned char near *)&(anchor) +         \
                          QMAJIK_MENU_ACTION_BLOCKED_POINTER_OFFSET))
#define QMAJIK_MENU_ACTION_BLOCKED_FAR(anchor)                      \
    (*(char far * far *)((unsigned char far *)&(anchor) +           \
                         QMAJIK_MENU_ACTION_BLOCKED_POINTER_OFFSET))
#define QMAJIK_MENU_NOTHING_SELECTED_NEAR(anchor)                   \
    (*(char far * near *)((unsigned char near *)&(anchor) +         \
                          QMAJIK_MENU_NOTHING_SELECTED_POINTER_OFFSET))

#endif
