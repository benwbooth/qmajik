/* Innate-item invocation helper recovered from MAJIK.EXE. */

struct innate_stats {
    char unused_0000[0x13];
    unsigned char mana;
};

struct innate_effect {
    struct innate_effect far *next;
    char unused_0004[4];
    unsigned int definition;
    int handler;
};

struct innate_item {
    struct innate_item far *next;
    char unused_0004[0x10];
    struct innate_effect far *effects;
};

struct innate_equipment {
    struct innate_item far *slots[16];
};

struct innate_actor {
    char unused_0000[8];
    void far *effects;
    char unused_000c[8];
    struct innate_stats far *stats;
    char unused_0018[4];
    struct innate_equipment far *hands;
    char unused_0020[4];
    int action_count;
    char unused_0026[7];
    unsigned char flags;
    char unused_002e[2];
    unsigned char state_flags;
};

struct innate_definition {
    unsigned char unused_0000;
    unsigned char mana_cost;
    char unused_0002[3];
    char far *name;
    char unused_0009[0x18];
};

typedef int (far *innate_handler)(struct innate_actor far *actor,
                                  struct innate_effect far *effect);

#ifndef QMAJIK_INVOKE_TRANSLATION_UNIT
extern struct innate_actor far *current_actor;
#endif
extern char far *action_blocked_message;
extern int menu_list_count;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))
#define menu_list_count (*(int far *)(&nd005 + 3780))
extern unsigned char type_data_tail;
#define innate_definitions \
    ((struct innate_definition far *)(&type_data_tail - 4257U))
#define invoke_handlers \
    ((innate_handler far *)((&type_data_tail - 4257U) + 5841U))

extern int write_message_line(char far *message);
extern void far *find_record_by_key_8();
extern struct innate_effect far *find_record_by_key_14(void far *records,
                                                       int kind);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern struct innate_item far *select_menu_list_record(char far *prompt,
                                                        int silent);
extern int play_sound_effect(int sound);
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define innate_confused ((char near *)&nd007 + 1027)
#define innate_none_available ((char near *)&nd007 + 1051)
#define innate_prompt ((char near *)&nd007 + 1069)
#define innate_none_selected ((char near *)&nd007 + 1083)
#define innate_not_enough_mana ((char near *)&nd007 + 1099)
#define innate_missing_handler ((char near *)&nd007 + 1115)
#else
static char innate_confused[] = "too confused to invoke!";
static char innate_none_available[] = "nothing to invoke";
static char innate_prompt[] = "Invoke what? ";
static char innate_none_selected[] = "Nothing invoked";
static char innate_not_enough_mana[] = "not enuff mana!";
static char innate_missing_handler[] = "inv1";
#endif

int invoke_innate_action(struct innate_actor far *actor)
{
    struct innate_item far *item;
    struct innate_item far * far *slot;
    struct innate_effect far *effect;
    register int index;

    if (actor == current_actor && (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
        return 0;
    }
    if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        write_message_line(innate_confused);
        return 0;
    }
    if (actor->hands == 0)
        return 0;

    clear_screen_entries();
    slot = actor->hands->slots;
    for (index = 0; index < 16; ++index) {
        item = *slot;
        while (item != 0) {
            if (find_record_by_key_14(item->effects, 0x417) != 0)
                add_text_list_entry(item, 0);
            item = item->next;
        }
        ++slot;
    }
    if (menu_list_count == 0) {
        write_message_line(innate_none_available);
        return 0;
    }
    item = select_menu_list_record(innate_prompt, 1);
    if (item == 0) {
        write_message_line(innate_none_selected);
        return 0;
    }

    effect = find_record_by_key_14(item->effects, 0x417);
    while (effect != 0) {
        index = effect->definition & 0x7fff;
        write_message_line(innate_definitions[index].name);
        if (actor->stats->mana < innate_definitions[index].mana_cost) {
            write_message_line(innate_not_enough_mana);
            goto done;
        }
        play_sound_effect(8);
        if (effect->handler != 0)
            invoke_handlers[effect->handler](actor, effect);
        else
            write_message_line(innate_missing_handler);
        if ((actor->flags & 0x80) != 0)
            return 1;
        actor->stats->mana -= innate_definitions[index].mana_cost;
        effect = find_record_by_key_14(effect->next, 0x417);
    }

done:
    actor->action_count += actor_minimum_value(actor) / 2 + 1;
    return 1;
}

#undef menu_list_count
#undef action_blocked_message
#undef innate_definitions
