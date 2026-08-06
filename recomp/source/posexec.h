#ifndef QMAJIK_POSITION_EXECUTION_INTERNALS_H
#define QMAJIK_POSITION_EXECUTION_INTERNALS_H

typedef int (far *position_handler)();

#include "typeview.h"

#define position_action_definitions \
    ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define position_handlers \
    ((position_handler near *)(QMAJIK_TYPE_BYTES + \
                               QMAJIK_TYPE_HANDLER_TABLE_OFFSET))

extern unsigned char floor_list_table;
extern unsigned char video_class;

#define position_shared shared_game_state
#define position_screen                                            \
    (*(qmajik_display_runtime far *)                                \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define position_object_groups \
    (*(void far * far * near *)&floor_list_table)
#define position_actor_groups \
    (*(void far * far * near *)(&floor_list_table + 4U))

#endif
