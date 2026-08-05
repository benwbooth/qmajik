#include "actors.h"
#include "effects.h"
/* Menu-driven spell weaving onto a gem recovered from MAJIK.EXE. */

enum gem_weaving_rule {
    GEM_WEAVING_ATTEMPT_DIVISOR = 5,
    GEM_WEAVING_BASE_ATTEMPT = 1,
    GEM_SHATTER_ROLL_MULTIPLIER = 3,
    GEM_SHATTER_ROLL_BASE = 1,
    GEM_ATTACHMENT_LEVEL_DIVISOR = 2,
    GEM_PICKUP_ATTACHMENT_HANDLER = 110,
    GEM_FASTENED_ATTACHMENT_HANDLER = 123
};

extern unsigned char master_variant_table_end;
extern unsigned char item_definition_data;
extern unsigned char far menu_display_data;
extern char far shared_message_buffer[];
#define craft_definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define craft_gem_variants ((char far *)(&item_definition_data + 12816U))
#define craft_item_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define craft_menu_count (*(int far *)(&menu_display_data + 3780))

#include "crftkind.h"

#ifndef QMAJIK_CRAFT_KIND_TYPES_DEFINED
int craft_kind_types[QMAJIK_CRAFT_KIND_COUNT] =
    QMAJIK_CRAFT_KIND_INITIALIZER;
#endif
char craft_no_tool_message[] = "no gem in hand!";
char craft_tool_prompt[] = "which gem? ";
char craft_tool_null_message[] = "neither";
char craft_used_tool_message[] = "gem has spells on it already ";
char craft_no_source_message[] = "no spellbook in pack";
char craft_source_prompt[] = "which book?";
char craft_null_message[] = "none";
char craft_no_owner_message[] = "no pages in spellbook!";
char craft_owner_prompt[] = "Which page?";
char craft_item_prompt[] = "which spell?";
char craft_destroyed_message[] = "the gem explodes into fine shards!";
#ifndef craft_message_buffer
char craft_message_buffer[1] = {0};
#endif
char craft_message_prefix[] = "adding";
char craft_message_suffix[] = " to gem";
char craft_bad_kind_message[] = "cannot weave this spell!";

extern void far *select_menu_list_record(char far *prompt, int silent);
extern void far *select_ability_from_menu(char far *prompt, int silent);

/* Weave spells onto a gem held in hand: pick the gem (its kind's
   variant table must be the gem table, and it must not be woven
   already, flag 0x20), then for attempts/5+1 rounds pick a spellbook,
   a page, and a master-variant spell whose craft_kind_types class is
   nonzero.  Class 1 spells attach a tag-0x3ec/handler-0x6e record plus
   a tag-0x3eb/handler-0x7b one; class 2 a tag-0x417 record with the
   definition's own handler — magnitude is half the actor's level.
   Each round risks shattering the gem; the gem's 0x3ec effects run on
   the way out. */
int craft_item_attachment(qmajik_actor far *actor,
                          qmajik_pool_record far *action)
{
    qmajik_item far *owner;
    qmajik_item far *tool;
    qmajik_pool_record far *attachment;
    qmajik_pool_record far *record;
    int attempt_count;
    register int attempt;
    register int scale;

    if (actor->equipment_slots == 0)
        return 0;

    tool = 0;
    clear_message_area();
    clear_screen_entries();

    owner = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
    if (owner != 0) {
        if (craft_definition_groups[owner->item_class][owner->kind]
                .variants == (qmajik_item_variant far *)craft_gem_variants) {
            add_text_list_entry(owner, 0, 0);
            tool = owner;
        }
    }

    owner = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
    if (owner != 0) {
        if (craft_definition_groups[owner->item_class][owner->kind]
                .variants == (qmajik_item_variant far *)craft_gem_variants) {
            add_text_list_entry(owner, 0, 0);
            tool = owner;
        }
    }

    if (craft_menu_count == 0) {
        write_message_line(craft_no_tool_message);
        return 0;
    }
    if (craft_menu_count > 1)
        tool = select_menu_list_record(craft_tool_prompt, 1);
    if (tool == 0) {
        write_message_line(craft_tool_null_message);
        return 0;
    }
    if ((tool->flags & QMAJIK_ITEM_SPELL_WOVEN) != 0) {
        write_message_line(craft_used_tool_message);
        return 0;
    }

    attempt_count = action->magnitude / GEM_WEAVING_ATTEMPT_DIVISOR +
                    GEM_WEAVING_BASE_ATTEMPT;
    for (attempt = 0; attempt < attempt_count; ++attempt) {
        clear_screen_entries();
        owner = list_pack_spellbooks(actor);
        if (craft_menu_count == 0) {
            write_message_line(craft_no_source_message);
            return 0;
        }
        if (craft_menu_count > 1)
            owner = select_menu_list_record(craft_source_prompt, 0);
        if (owner == 0) {
            write_message_line(craft_null_message);
            walk_mutating_effects(tool, QMAJIK_TAG_ON_PICK_UP);
            return 0;
        }

        clear_screen_entries();
        owner = list_spellbook_pages(owner);
        if (craft_menu_count == 0) {
            write_message_line(craft_no_owner_message);
            walk_mutating_effects(tool, QMAJIK_TAG_ON_PICK_UP);
            return 0;
        }
        if (craft_menu_count > 1)
            owner = select_menu_list_record(craft_owner_prompt, 0);
        if (owner == 0) {
            write_message_line(craft_null_message);
            walk_mutating_effects(tool, QMAJIK_TAG_ON_PICK_UP);
            return 0;
        }

        clear_screen_entries();
        record = QMAJIK_ITEM_CONTENTS(owner);
        while (record != 0) {
            if ((record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
                craft_kind_types[record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK] != 0)
                add_text_list_entry(record, 0, 0);
            while ((record->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                record = record->next;
            record = record->next;
        }

        record = select_ability_from_menu(craft_item_prompt, 0);
        if (record == 0) {
            write_message_line(craft_null_message);
            --attempt;
            continue;
        }

        if (random_below(attempt_count * GEM_SHATTER_ROLL_MULTIPLIER) <=
            attempt + GEM_SHATTER_ROLL_BASE) {
            if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == tool)
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == tool)
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
            release_item_chain(tool);
            play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
            write_message_line(craft_destroyed_message);
            return 1;
        }

        scale = actor->level / GEM_ATTACHMENT_LEVEL_DIVISOR;
        switch (craft_kind_types[record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]) {
        case QMAJIK_CRAFT_PAIRED_ATTACHMENT:
            attachment = (qmajik_pool_record far *)make_record(
                record->kind, record->strength, scale,
                QMAJIK_TAG_ON_PICK_UP, GEM_PICKUP_ATTACHMENT_HANDLER);
            attach_generation_record(
                &QMAJIK_ITEM_CONTENTS(tool), attachment,
                QMAJIK_RECORD_RUN_CONTINUES);
            attachment = (qmajik_pool_record far *)make_record(
                record->kind, record->strength, scale,
                QMAJIK_TAG_FASTENED_ITEM,
                GEM_FASTENED_ATTACHMENT_HANDLER);
            break;
        case QMAJIK_CRAFT_SINGLE_ATTACHMENT:
            attachment = (qmajik_pool_record far *)make_record(
                record->kind, record->strength, scale,
                QMAJIK_TAG_TAUGHT_SPELL,
                craft_item_definitions[
                    record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                    .handler);
            break;
        default:
            goto bad_craft_kind;
        }

        attach_generation_record(&QMAJIK_ITEM_CONTENTS(tool), attachment, 0);
        tool->flags |= QMAJIK_ITEM_SPELL_WOVEN;
        strcpy(shared_message_buffer, craft_message_prefix);
        strcat(shared_message_buffer,
               craft_item_definitions[record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].name);
        strcat(shared_message_buffer, craft_message_suffix);
        write_message_line(shared_message_buffer);
        goto craft_attempt_done;

bad_craft_kind:
        write_message_line(craft_bad_kind_message);
craft_attempt_done:
        ;
    }

    walk_mutating_effects(tool, QMAJIK_TAG_ON_PICK_UP);
    return 1;
}

#undef craft_menu_count
#undef craft_item_definitions
#undef craft_gem_variants
#undef craft_definition_groups
