#include "qapi.h"
#include "menus.h"
/* Text-list entry construction recovered from MAJIK.EXE. */

/* View of the caption/names block at 0x4_A140 (menu_display_data; catalog 7): the
   menu slots start at +0xb2, the per-slot label templates at +0xdf2,
   and the two counters behind them track the next label and the number
   of filled slots. */
struct text_list_state {
    unsigned char captions_head[QMAJIK_MENU_ENTRY_DATA_OFFSET];
                                        /* opening strings, message pointers,
                                           pin-slot table, routes, slot captions */
    qmajik_menu_entry entries[QMAJIK_MENU_BUFFER_CAPACITY];
                                        /* +178: the menu slots */
    qmajik_menu_entry unaddressed_entry; /* a 53rd slot, never filled here */
    char far *label_templates[QMAJIK_MENU_BUFFER_CAPACITY];
    int next_label;                     /* +0xec2: labels handed out so far */
    int entry_count;                    /* +0xec4: menu slots filled */
};

#ifdef QMAJIK_NATIVE_DATA_MENU
#define text_list_state \
    (*(struct text_list_state near *)((unsigned char near *)&menu_display_data))
#else
struct text_list_state text_list_state;
#endif

#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define colon_text ((char near *)&menu_display_data + 5083)
#else
static char colon_text[] = ":";
#endif

/* Append one menu entry: take the next label template, add a colon, the
   optional suffix (a slot caption) and another colon, and remember the
   record the entry stands for. Entries past slot 51 are dropped. */
int add_text_list_entry(void far *object, char far *suffix)
{
    if (text_list_state.entry_count <= QMAJIK_MENU_BUFFER_LAST_INDEX) {
        text_list_state.entries[text_list_state.entry_count].target.record =
            object;
        strcpy(
            text_list_state.entries[text_list_state.entry_count].text,
            text_list_state.label_templates[text_list_state.next_label++]);
        strcat(
            text_list_state.entries[text_list_state.entry_count].text,
            colon_text);
        if (suffix != 0) {
            strcat(
                text_list_state.entries[text_list_state.entry_count].text,
                suffix);
            strcat(
                text_list_state.entries[text_list_state.entry_count].text,
                colon_text);
        }
        ++text_list_state.entry_count;
    }
    return 0;
}
