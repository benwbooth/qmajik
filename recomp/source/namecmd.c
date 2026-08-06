#include "qapi.h"
#include "actors.h"
#include "cmddata.h"
/* Monster-or-item naming command. Recovered from MAJIK.EXE. */

/* Partial creature view: only the banked-move word at +0x24 is used. */
typedef qmajik_actor action_n_actor;


/* The 'n' command: ask whether to name a (m)onster or an (i)tem, run
   the chosen helper (nameacts.c), and charge one banked move when the
   naming succeeded. Escape backs out for free. */
int name_target(action_n_actor far *actor)
{
    register int key;
    register int naming_result;

    clear_message_area();
    key = 0;
    naming_result = 0;
    while (key != 'm' && key != 'i' && key != 27) {
        write_message_line(cmd_name_target_prompt);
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
