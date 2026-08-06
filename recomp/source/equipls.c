#include "qapi.h"
#include "actors.h"
#include "menus.h"
#include "menudata.h"
/* Equipment-list command. Recovered from MAJIK.EXE. */

#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)


#define action_e_not_wearing ((char near *)&menu_display_data + 6301)
#define action_e_equipment ((char near *)&menu_display_data + 6322)
#define action_e_no_limbs ((char near *)&menu_display_data + 6333)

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
