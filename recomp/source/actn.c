/* Name-target keyboard action recovered from MAJIK.EXE. */

struct action_n_actor {
    char unused_0000[0x24];
    int named_actions;
};

extern int clear_message_area(void);
extern int write_message_line(char far *text);
extern int read_and_echo_key(void);
extern int action_n_name_monster();
extern int action_n_name_item();

#ifdef QMAJIK_NATIVE_DATA_C172
#define action_n_prompt ((char near *)2672)
#else
char action_n_prompt[] = "name (m)onster, (i)tem, <esc> ";
#endif

int action_n(struct action_n_actor far *actor)
{
    register int key;
    register int result;

    clear_message_area();
    key = 0;
    result = 0;
    while (key != 'm' && key != 'i' && key != 27) {
        write_message_line(action_n_prompt);
        key = read_and_echo_key();
    }
    if (key == 27)
        return 0;
    if (key == 'm')
        result = action_n_name_monster(actor);
    else if (key == 'i')
        result = action_n_name_item(actor);
    if (result != 0)
        ++actor->named_actions;
    return result;
}
