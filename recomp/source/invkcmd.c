#include "qapi.h"
#include "invoke.h"
/* Item or innate-ability invocation command. Recovered from MAJIK.EXE. */

extern char far *action_blocked_message;
extern int menu_list_count;
extern unsigned char far menu_display_data;
#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern unsigned int read_key_code(void);
#endif
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern qmajik_pool_record far *select_ability_from_menu(char far *prompt,
                                                        int silent);
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect mode);
#endif
#ifndef __clang__
extern int pace_after_effects(qmajik_actor far *actor);
#endif

#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define invoke_confused ((char near *)&item_command_data + 1027)
#define invoke_prompt ((char near *)&item_command_data + 1120)
#define invoke_ability_suffix ((char near *)&item_command_data + 1158)
#define invoke_nothing_available ((char near *)&item_command_data + 1176)
#define invoke_select_prompt ((char near *)&item_command_data + 1069)
#define invoke_nothing_selected ((char near *)&item_command_data + 1195)
#define invoke_missing_handler ((char near *)&item_command_data + 1211)
#else
static char invoke_confused[] = "too confused to invoke!";
static char invoke_prompt[] = "Invoke (i)tem or (a)bility or <ESC>? ";
static char invoke_ability_suffix[] = "intrinsic ability";
static char invoke_nothing_available[] = "nothing to invoke!";
static char invoke_select_prompt[] = "Invoke what? ";
static char invoke_nothing_selected[] = "nothing invoked";
static char invoke_missing_handler[] = "inv9";
#endif

/* The I command: invoke an (i)tem or an intrinsic (a)bility. A watched
   hero is scolded (modes bit 0x4); ESC backs out; 'i' defers to
   invoke_equipped_abilities. 'a' lists the creature's own effect records
   whose kind carries the master-variant bit (0x8000) and runs the
   chosen ability's handler (0 prints the inv9 diagnostic). Costs half
   the actor's minimum action value plus one. */
int invoke_item_or_ability(qmajik_actor far *actor)
{
    qmajik_pool_record far *ability;
    register int key;
    register int invocation_result;

    if (actor == current_actor &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
        return 0;
    }
    key = 0;
    while (key != 'i' && key != 'a' && key != QMAJIK_KEY_ESCAPE) {
        write_message_line(invoke_prompt);
        key = read_key_code();
    }
    if (key == QMAJIK_KEY_ESCAPE)
        return 0;
    if (key == 'i') {
        invocation_result = invoke_equipped_abilities(actor);
        return invocation_result;
    }

    clear_screen_entries();
    ability = actor->effects;
    while (ability != 0) {
        invocation_result = ability->kind;
        if ((invocation_result & QMAJIK_MASTER_VARIANT_MARK) != 0)
            add_text_list_entry(ability, invoke_ability_suffix);
        /* Step past records marked skipped-in-scan (flag 0x1). */
        while ((ability->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
            ability = ability->next;
        if (ability != 0)
            ability = ability->next;
    }
    if (menu_list_count == 0) {
        write_message_line(invoke_nothing_available);
        return 0;
    }
    ability = select_ability_from_menu(invoke_select_prompt, 0);
    if (ability == 0) {
        write_message_line(invoke_nothing_selected);
        return 0;
    }
    play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
    if (ability->handler != 0)
        invoke_handlers[ability->handler](actor, ability);
    else
        write_message_line(invoke_missing_handler);
    actor->stored_moves +=
        pace_after_effects(actor) / QMAJIK_INVOCATION_PACE_DIVISOR +
        QMAJIK_INVOCATION_PACE_BASE;
    return 1;
}

#undef menu_list_count
#undef action_blocked_message
