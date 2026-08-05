#include "qapi.h"
#include "actors.h"
#include "menus.h"
/* Equipment-list command. Recovered from MAJIK.EXE. */

#ifndef QMAJIK_NATIVE_DATA_MENU
extern unsigned char menu_display_data;
#endif
#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)

#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int draw_actor_inventory();
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define action_e_not_wearing ((char near *)&menu_display_data + 6301)
#define action_e_equipment ((char near *)&menu_display_data + 6322)
#define action_e_no_limbs ((char near *)&menu_display_data + 6333)
#else
char action_e_not_wearing[] = "not wearing anything";
char action_e_equipment[] = "Equipment:";
char action_e_no_limbs[] = "You have no limbs!";
#endif

/* E command: list everything the actor has equipped (mask 0 passes every
   slot) and offer the selection menu; without a slot array there are no
   limbs to wear anything on. */
int list_equipment(qmajik_actor far *actor)
{
    if (actor->equipment_slots != 0) {
        clear_screen_entries();
        draw_actor_inventory(actor, 0);
        if (menu_list_count == 0)
            write_message_line(action_e_not_wearing);
        else
            select_menu_list_record(action_e_equipment, 1);
    } else {
        write_message_line(action_e_no_limbs);
    }
    return 0;
}
