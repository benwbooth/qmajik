#include "qapi.h"
#include "actors.h"
#include "menus.h"
/* Pack-list command. Recovered from MAJIK.EXE. */

/*
 * Partial view of an item record (recomp/NAMING.md item family): the walk
 * only reads the forward link and the flag word at +0x10.
 */
typedef qmajik_item action_i_item;

union action_i_item_pointer {
    long far_address;
    action_i_item far *pointer;
    struct {
        unsigned int offset;
        unsigned int segment;
    } words;
};

typedef qmajik_actor action_i_actor;

#ifndef QMAJIK_NATIVE_DATA_MENU
extern unsigned char menu_display_data;
#endif
#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)

#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define action_i_empty_pack ((char near *)&menu_display_data + 6021)
#define action_i_pack_prompt ((char near *)&menu_display_data + 6042)
#else
char action_i_empty_pack[] = "nothing in your pack";
char action_i_pack_prompt[] = "Pack: ";
#endif

/* i command: list the pack -- items buried in a pile (flag 0x10) are left
   out and each fastened run (flag 0x1 chains) counts as one entry -- then
   offer the pick menu. */
int list_pack(action_i_actor far *actor)
{
    union action_i_item_pointer item;

    if ((item.far_address = *(long far *)&actor->inventory) == 0L)
        goto empty_pack;
    clear_screen_entries();
    while (item.pointer != 0) {
        if ((item.pointer->flags & QMAJIK_ITEM_IN_PILE) == 0)
            add_text_list_entry(item.pointer, 0);
        while (item.pointer->next != 0 &&
               (item.pointer->flags & 1) != 0)
            item.pointer = item.pointer->next;
        if (item.pointer != 0)
            item.pointer = item.pointer->next;
    }
    if (menu_list_count != 0)
        goto select_item;

empty_pack:
    write_message_line(action_i_empty_pack);
    goto done;

select_item:
    item.pointer = select_menu_list_record(action_i_pack_prompt, 1);

done:
    return 0;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef action_i_pack_prompt
#undef action_i_empty_pack
#undef menu_list_count
#endif
