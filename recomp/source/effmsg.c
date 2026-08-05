#include "qapi.h"
#include "records.h"
#include "gstate.h"
/* Visible item light/darkness expiry message and dispatch recovered from MAJIK.EXE. */
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern char far *format_item_display_name(qmajik_item far *item);
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern void run_leaving_handlers(qmajik_item far *item,
                                 qmajik_effect_record far *effect);
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char visible_effect_message[64];
char visible_effect_prefix_one[] = "the light from the";
char visible_effect_prefix_two[] = "the darkness from the";
char visible_effect_suffix[] = " goes out!";
#endif

/* When a placed item's light or darkness effect expires within the hero's
   sight, report "the light/
   darkness from the <item> goes out!", then dispatch the effect's action
   chain. Released records are skipped. */
int report_visible_effect(qmajik_item far *item,
                          qmajik_effect_record far *effect)
{
    if (item != 0 && item->flags != QMAJIK_RECORD_FREED &&
        effect->flags != QMAJIK_RECORD_FREED &&
        item->row != 0 && item->column != 0) {
        if (can_see_coordinate(shared_game_state.hero,
                               item->row, item->column) != 0) {
            if (effect->kind == QMAJIK_ITEM_LIGHT_EFFECT)
                strcpy(visible_effect_message,
                                visible_effect_prefix_one);
            if (effect->kind == QMAJIK_ITEM_DARKNESS_EFFECT)
                strcpy(visible_effect_message,
                                visible_effect_prefix_two);
            strcat(visible_effect_message,
                              format_item_display_name(item));
            strcat(visible_effect_message,
                              visible_effect_suffix);
            write_message_line(visible_effect_message);
        }
        run_leaving_handlers(item, effect);
    }
    return 1;
}
