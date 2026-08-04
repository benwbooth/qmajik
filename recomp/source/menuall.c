/* Original screen-menu, inventory, and equipment-action translation unit. */

#define QMAJIK_NATIVE_DATA_MENU 1
#include "N005.C"

/* Linked-record cleanup recovered from MAJIK.EXE. */

/* Pool record view: the six header words, then the contents chain the
   record keeps at +0x14 (recomp/NAMING.md). */
struct cleanup_node {
    struct cleanup_node far *next;
    struct cleanup_node far *previous;
    unsigned int kind;          /* +0x08 */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    unsigned int magnitude;     /* +0x12 */
    void far *contents;         /* +0x14: the list hanging beneath the record */
};

extern int recycle_node_chain();
extern int release_pooled_chain();

/* Unlink a record from its list, recycle everything hanging beneath it,
   then release the record itself to the pool. */
int unlink_and_recycle_record(struct cleanup_node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    recycle_node_chain(record->contents);
    release_pooled_chain(record);
    return 0;
}

#define QMAJIK_MENU_TRANSLATION_UNIT

#define QMAJIK_PART 1
#include "screen.c"
#undef QMAJIK_PART

#include "listtext.c"

#define QMAJIK_PART 2
#include "screen.c"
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

#define QMAJIK_SEGMENT 0x127b
#include "actmove.c"
#undef QMAJIK_SEGMENT

#include "position.c"
#include "actiont.c"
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
#include "actz.c"
#include "actionru.c"
#include "handslot.c"
#undef definition_groups
#include "actionw.c"
#undef definition_groups
#undef special_shared
#include "actiontu.c"
#undef special_shared
#undef definition_groups

#define node headed_node
#include "linkhead.c"
#undef node

#include "gapunlk.c"

#define node plain_node
#include "linkunlk.c"
#undef node

#include "unlactor.c"
#include "acti.c"
#include "actionpu.c"
#include "receq.c"
#define inventory_items_match records_are_different
#include "invadd.c"
#undef inventory_items_match
#include "gappack.c"
#include "cloneobj.c"
#include "gaptarg.c"
#include "invtotal.c"
#include "actiond.c"
#undef definition_groups
#undef special_shared
#define item_descriptor drawn_item_descriptor
#define draw_inventory_item add_text_list_entry
#include "invdraw.c"
#undef draw_inventory_item
#undef item_descriptor
#include "acte.c"
