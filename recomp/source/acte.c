/* Equipment-list keyboard action recovered from MAJIK.EXE. */

struct action_e_actor {
    char unused_0000[0x1c];
    void far *slots;
};

static int menu_list_count;

extern int clear_screen_entries(void);
extern int draw_actor_inventory(struct action_e_actor far *actor,
                                unsigned int display_mask);
extern int write_message_line(char far *text);
extern void far *select_menu_list_record(char far *prompt, int silent);

char action_e_not_wearing[] = "not wearing anything";
char action_e_equipment[] = "Equipment:";
char action_e_no_limbs[] = "You have no limbs!";

int action_e(struct action_e_actor far *actor)
{
    if (actor->slots != 0) {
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
