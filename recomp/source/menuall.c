#include "qapi.h"
#include "qconst.h"
#include "records.h"
/* Original screen-menu, inventory, and equipment-action translation unit. */

#define QMAJIK_NATIVE_DATA_MENU 1
#include "MENUDATA.C"

/* Linked-record cleanup recovered from MAJIK.EXE. */

#ifndef __clang__
extern int free_record_chain();
#endif
#ifndef __clang__
extern int release_item_chain();
#endif

/* Unlink a record from its list, recycle everything hanging beneath it,
   then release the record itself to the pool. */
int unlink_and_recycle_record(qmajik_pool_record far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    free_record_chain(record->contents);
    release_item_chain(record);
    return 0;
}

#define QMAJIK_MENU_TRANSLATION_UNIT

#define QMAJIK_PART QMAJIK_PART_PRIMARY
#include "screenui.c"
#undef QMAJIK_PART

#include "listtext.c"

#define QMAJIK_PART QMAJIK_PART_SECONDARY
#include "screenui.c"
#undef QMAJIK_PART

#include "viewport.c"
#include "redraw.c"
#define prepare_menu_list copy_visible_terrain
#define begin_menu_page clear_screen_rows
#define finish_menu_list redraw_screen_rows
#include "menulist.c"
#undef finish_menu_list
#undef begin_menu_page
#undef prepare_menu_list

#define begin_selection_page copy_visible_terrain
#define prepare_selection_page clear_screen_rows
#define finish_selection_page redraw_screen_rows
#include "selmenu.c"
#undef finish_selection_page
#undef prepare_selection_page
#undef begin_selection_page
#include "step.c"

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_MENU_SYSTEM
#include "actmove.c"
#undef QMAJIK_SEGMENT

#include "position.c"
#include "throwcmd.c"
#undef special_shared
#define clear_item_notification_context clear_screen_entries
#define notify_item add_text_list_entry
#define finish_item_notifications select_menu_list_record
#include "itemnote.c"
#undef finish_item_notifications
#undef notify_item
#undef clear_item_notification_context
#include "handpick.c"
#undef definition_groups
#include "zapcmd.c"
#include "readcmd.c"
#include "handslot.c"
#undef definition_groups
#include "wearcmd.c"
#undef definition_groups
#undef special_shared
#include "takeoff.c"
#undef special_shared
#undef definition_groups

#define node headed_node
#include "linkhead.c"
#undef node

#include "fastunlk.c"

#define node plain_node
#include "linkunlk.c"
#undef node

#include "unlactor.c"
#include "packlist.c"
#include "packitem.c"
#include "receq.c"
#define inventory_items_match items_do_not_stack
#include "invadd.c"
#undef inventory_items_match
#include "packpick.c"
#include "cloneobj.c"
#include "targdisp.c"
#include "invtotal.c"
#include "dropcmd.c"
#undef definition_groups
#undef special_shared
#define item_descriptor drawn_item_descriptor
#define draw_inventory_item add_text_list_entry
#include "invdraw.c"
#undef draw_inventory_item
#undef item_descriptor
#include "equipls.c"
