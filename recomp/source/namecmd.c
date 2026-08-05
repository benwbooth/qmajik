/* Monster-or-item naming command. Recovered from MAJIK.EXE. */

/* Partial creature view: only the banked-move word at +0x24 is used. */
struct action_n_actor {
    char header_and_pointers[0x24];     /* chain links, effects, quarry,
                                           stats, pack, hands (catalog 3) */
    int stored_moves;                   /* +0x24: banked turn credit */
};

extern int clear_message_area(void);
extern int write_message_line(char far *text);
extern int read_and_echo_key(void);
extern int action_n_name_monster();
extern int action_n_name_item();

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define action_n_prompt ((char near *)2672)
#else
char action_n_prompt[] = "name (m)onster, (i)tem, <esc> ";
#endif

/* The 'n' command: ask whether to name a (m)onster or an (i)tem, run
   the chosen helper (nameacts.c), and charge one banked move when the
   naming succeeded. Escape backs out for free. */
int name_target(struct action_n_actor far *actor)
{
    register int key;
    register int naming_result;

    clear_message_area();
    key = 0;
    naming_result = 0;
    while (key != 'm' && key != 'i' && key != 27) {
        write_message_line(action_n_prompt);
        key = read_and_echo_key();
    }
    if (key == 27)
        return 0;
    if (key == 'm')
        naming_result = action_n_name_monster(actor);
    else if (key == 'i')
        naming_result = action_n_name_item(actor);
    if (naming_result != 0)
        ++actor->stored_moves;
    return naming_result;
}
