/* Uppercase-I invoke action recovered from MAJIK.EXE. */

struct invoke_stats;

struct invoke_item {
    struct invoke_item far *next;
    char unused_0004[4];
    unsigned int definition;
    int handler;
    unsigned int chain_flags;
    char unused_000e[6];
    void far *effects;
};

struct invoke_actor {
    char unused_0000[8];
    struct invoke_item far *abilities;
    char unused_000c[8];
    struct invoke_stats far *stats;
    char unused_0018[0x0c];
    int action_count;
    char unused_0026[0x0a];
    unsigned char state_flags;
};

typedef int (far *invoke_handler)(struct invoke_actor far *actor,
                                  struct invoke_item far *item);

#ifndef QMAJIK_INVOKE_TRANSLATION_UNIT
extern struct invoke_actor far *current_actor;
#endif
extern char far *action_blocked_message;
extern int menu_list_count;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))
#define menu_list_count (*(int far *)(&nd005 + 3780))
#ifndef QMAJIK_INVOKE_TRANSLATION_UNIT
extern invoke_handler invoke_handlers[];
#endif
extern int write_message_line(char far *message);
extern unsigned int read_key_code(void);
#ifdef QMAJIK_INVOKE_TRANSLATION_UNIT
#define invoke_innate_action(actor)                                     \
    invoke_innate_action((struct innate_actor far *)(actor))
#else
extern int invoke_innate_action(struct invoke_actor far *actor);
#endif
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern struct invoke_item far *select_actor_from_menu(char far *prompt,
                                                       int silent);
extern int play_sound_effect(int mode);
#ifndef QMAJIK_INVOKE_TRANSLATION_UNIT
extern int actor_minimum_value(struct invoke_actor far *actor);
#endif

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define invoke_confused ((char near *)&nd007 + 1027)
#define invoke_prompt ((char near *)&nd007 + 1120)
#define invoke_ability_suffix ((char near *)&nd007 + 1158)
#define invoke_nothing_available ((char near *)&nd007 + 1176)
#define invoke_select_prompt ((char near *)&nd007 + 1069)
#define invoke_nothing_selected ((char near *)&nd007 + 1195)
#define invoke_missing_handler ((char near *)&nd007 + 1211)
#else
static char invoke_confused[] = "too confused to invoke!";
static char invoke_prompt[] = "Invoke (i)tem or (a)bility or <ESC>? ";
static char invoke_ability_suffix[] = "intrinsic ability";
static char invoke_nothing_available[] = "nothing to invoke!";
static char invoke_select_prompt[] = "Invoke what? ";
static char invoke_nothing_selected[] = "nothing invoked";
static char invoke_missing_handler[] = "inv9";
#endif

int action_i_upper(struct invoke_actor far *actor)
{
    struct invoke_item far *item;
    register int key;
    register int result;

    if (actor == current_actor && (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
        return 0;
    }
    key = 0;
    while (key != 'i' && key != 'a' && key != 27) {
        write_message_line(invoke_prompt);
        key = read_key_code();
    }
    if (key == 27)
        return 0;
    if (key == 'i') {
        result = invoke_innate_action(actor);
        return result;
    }

    clear_screen_entries();
    item = actor->abilities;
    while (item != 0) {
        result = item->definition;
        if ((result & 0x8000) != 0)
            add_text_list_entry(item, invoke_ability_suffix);
        while ((item->chain_flags & 1) != 0)
            item = item->next;
        if (item != 0)
            item = item->next;
    }
    if (menu_list_count == 0) {
        write_message_line(invoke_nothing_available);
        return 0;
    }
    item = select_actor_from_menu(invoke_select_prompt, 0);
    if (item == 0) {
        write_message_line(invoke_nothing_selected);
        return 0;
    }
    play_sound_effect(8);
    if (item->handler != 0)
        invoke_handlers[item->handler](actor, item);
    else
        write_message_line(invoke_missing_handler);
    actor->action_count += actor_minimum_value(actor) / 2 + 1;
    return 1;
}

#undef menu_list_count
#undef action_blocked_message
