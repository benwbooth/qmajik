/* Name-target keyboard action recovered from MAJIK.EXE. */

struct action_n_actor {
    char unused_0000[0x24];
    int named_actions;
};

extern int clear_message_area(void);
extern int write_message_line(char far *text);
extern int read_and_route_key(void);
extern int action_n_name_monster(struct action_n_actor far *actor);
extern int action_n_name_item(struct action_n_actor far *actor);

char action_n_prompt[] = "name (m)onster, (i)tem, <esc> ";

int action_n(struct action_n_actor far *actor)
{
    register int key;
    register int result;

    clear_message_area();
    key = 0;
    result = 0;
    while (key != 'm' && key != 'i' && key != 27) {
        write_message_line(action_n_prompt);
        key = read_and_route_key();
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
