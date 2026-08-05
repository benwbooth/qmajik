#include "qapi.h"
#include "invoke.h"
/* Equipped-item invocation helper recovered from MAJIK.EXE. */

extern char far *action_blocked_message;
extern int menu_list_count;
extern unsigned char far menu_display_data;
#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
extern unsigned char master_variant_table_end;
/* The master variant table lies 4257 bytes before the type-data tail
   anchor; 5841 bytes past the table sits the handler table (0x4_E121,
   catalog 8). */
#define master_variants \
    ((qmajik_action_definition far *) \
        (&master_variant_table_end - \
         QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define invoke_handlers \
    ((qmajik_invoke_handler far *) \
        ((&master_variant_table_end - \
          QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET) + \
         QMAJIK_TYPE_HANDLER_TABLE_OFFSET))

#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern qmajik_pool_record far *find_record_by_tag(void far *records,
                                                  int tag);
#endif
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern qmajik_item far *select_menu_list_record(char far *prompt,
                                                int silent);
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect sound);
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define innate_confused ((char near *)&item_command_data + 1027)
#define innate_none_available ((char near *)&item_command_data + 1051)
#define innate_prompt ((char near *)&item_command_data + 1069)
#define innate_none_selected ((char near *)&item_command_data + 1083)
#define innate_not_enough_mana ((char near *)&item_command_data + 1099)
#define innate_missing_handler ((char near *)&item_command_data + 1115)
#else
static char innate_confused[] = "too confused to invoke!";
static char innate_none_available[] = "nothing to invoke";
static char innate_prompt[] = "Invoke what? ";
static char innate_none_selected[] = "Nothing invoked";
static char innate_not_enough_mana[] = "not enuff mana!";
static char innate_missing_handler[] = "inv1";
#endif

/* Invoke a carried item. A watched hero is scolded (modes bit 0x4), a
   confused one (kind-0x89 effect) refused. Every item in the sixteen
   equipment slots carrying a tag-0x417 invocation effect is listed;
   the chosen item's chain of them runs in order: each effect's kind
   indexes the master variant table for the name announced and the mana
   cost -- too little mana stops the chain, and the cost is deducted
   after the handler runs (0 prints the inv1 diagnostic). A handler
   that destroys the invoker (state flag 0x80) ends the turn at once.
   Costs half the actor's minimum action value plus one. */
int invoke_equipped_abilities(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    qmajik_pool_record far *effect;
    register int index;

    if (actor == current_actor &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
        return 0;
    }
    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(innate_confused);
        return 0;
    }
    if (actor->equipment_slots == 0)
        return 0;

    clear_screen_entries();
    slot = actor->equipment_slots;
    for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
        item = *slot;
        while (item != 0) {
            if (find_record_by_tag(item->effects, QMAJIK_TAG_TAUGHT_SPELL) != 0)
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

    effect = find_record_by_tag(item->effects, QMAJIK_TAG_TAUGHT_SPELL);
    while (effect != 0) {
        index = effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
        write_message_line(master_variants[index].name);
        if (actor->stats->mana <
            master_variants[index].definition_parameters[
                QMAJIK_ACTION_MANA_COST_PARAMETER_INDEX]) {
            write_message_line(innate_not_enough_mana);
            goto done;
        }
        play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
        if (effect->handler != 0)
            invoke_handlers[effect->handler](actor, effect);
        else
            write_message_line(innate_missing_handler);
        if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
            return 1;
        actor->stats->mana -=
            master_variants[index].definition_parameters[
                QMAJIK_ACTION_MANA_COST_PARAMETER_INDEX];
        effect = find_record_by_tag(effect->next, QMAJIK_TAG_TAUGHT_SPELL);
    }

done:
    actor->stored_moves +=
        pace_after_effects(actor) / QMAJIK_INVOCATION_PACE_DIVISOR +
        QMAJIK_INVOCATION_PACE_BASE;
    return 1;
}

#undef menu_list_count
#undef action_blocked_message
#undef master_variants
