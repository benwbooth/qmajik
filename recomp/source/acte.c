/* Equipment-list keyboard action recovered from MAJIK.EXE. */

/*
 * Partial view of a creature record (recomp/NAMING.md): only the
 * equipment-slot pointer at +0x1c is read here; the fields ahead of it
 * document the shared layout.
 */
struct action_e_actor {
    struct action_e_actor far *next;
    struct action_e_actor far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words, read as one field elsewhere */
    void far *quarry;           /* +0x10: what it has fixed on */
    void far *stats;            /* +0x14: 28-byte stats/kind block */
    void far *pack;             /* +0x18: carried-inventory chain */
    void far *slots;            /* +0x1c: sixteen equipment-slot pointers, null where empty */
};

#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_count (*(int near *)((unsigned char near *)&nd005 + 3780))
#else
static int menu_list_count;
#endif

extern int clear_screen_entries(void);
extern int draw_actor_inventory();
extern int write_message_line(char far *text);
extern void far *select_menu_list_record(char far *prompt, int silent);

#ifdef QMAJIK_NATIVE_DATA_MENU
#define action_e_not_wearing ((char near *)&nd005 + 6301)
#define action_e_equipment ((char near *)&nd005 + 6322)
#define action_e_no_limbs ((char near *)&nd005 + 6333)
#else
char action_e_not_wearing[] = "not wearing anything";
char action_e_equipment[] = "Equipment:";
char action_e_no_limbs[] = "You have no limbs!";
#endif

/* E command: list everything the actor has equipped (mask 0 passes every
   slot) and offer the selection menu; without a slot array there are no
   limbs to wear anything on. */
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
