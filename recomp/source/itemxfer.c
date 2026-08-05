#include "qapi.h"
#include "actors.h"
#include "effects.h"
/* Menu-driven spell transcription between spellbooks recovered from MAJIK.EXE. */

extern unsigned char bestiary_data;
#define name_group_table_base \
    ((unsigned char far *)&bestiary_data + QMAJIK_BESTIARY_KIND_TABLE_OFFSET)
extern unsigned char master_variant_table_end;
#define transfer_definition_groups \
    ((qmajik_actor_kind far *)name_group_table_base)
#define transfer_item_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
extern int far transfer_menu_count;
extern unsigned char far menu_display_data;
#define transfer_menu_count (*(int far *)(&menu_display_data + 3780))

#ifndef __clang__
extern void far *list_pack_spellbooks();
#endif
#ifndef __clang__
extern void far *list_spellbook_pages();
#endif

char transfer_first_source_missing[] = "no spellbook in pack";
char transfer_source_prompt[] = "copy from which book?";
char transfer_bad_target[] = "cannot read this spellbook!";
#ifndef transfer_owner_missing
char transfer_owner_missing[] = "no pages in spellbook!";
#endif
char transfer_owner_prompt[] = "which page?";
#ifndef transfer_item_prompt
char transfer_item_prompt[] = "which spell?";
#endif
#ifndef transfer_target_source_missing
char transfer_target_source_missing[] = "no spellbook in pack";
#endif
char transfer_second_source_missing[] = "no spellbook to copy to";
char transfer_target_prompt[] = "copy to which book?";
#ifndef transfer_no_owner
char transfer_no_owner[] = "none";
#endif
char transfer_same_target[] = "cannot copy a spell onto itself";
char transfer_complete[] = "spell transcribed";
char transfer_duplicate_kind[] = "cannot copy spell onto itself";

/* Transcribe a spell between spellbooks: the actor's kind template
   (trait bit 8) decides which book class it can read (item flag 0x40
   or 0x80); pick a source book, a page, and a master-variant spell,
   then a distinct target book — stepping past the spell's depth worth
   of books — and splice the spell into the target's pages in ascending
   kind order, refusing duplicates. */
int transfer_selected_item(qmajik_actor far *actor,
                           qmajik_pool_record far *item)
{
    qmajik_item far *chosen;
    qmajik_item far *target;
    qmajik_item far *source;
    qmajik_pool_record far *insertion;
    qmajik_actor_template far *definition;
    register int index;
    register int count;

    definition = transfer_definition_groups[actor->kind_index].variants;
    definition += actor->variant;
    clear_screen_entries();
    chosen = list_pack_spellbooks(actor);
    if (transfer_menu_count == 0) {
        write_message_line(transfer_first_source_missing);
        return 0;
    }
    if (transfer_menu_count > 1)
        chosen = select_menu_list_record(transfer_source_prompt, 0);
    if (chosen == 0) {
        write_message_line(transfer_no_owner);
        return 0;
    }
    if ((definition->traits & QMAJIK_ACTOR_TRAIT_DIVINE_LIBRARY) != 0) {
        if ((chosen->flags & QMAJIK_ITEM_BOOK_TRADITION_ONE) == 0) {
            write_message_line(transfer_bad_target);
            return 0;
        }
    } else if ((chosen->flags & QMAJIK_ITEM_BOOK_TRADITION_TWO) == 0) {
        write_message_line(transfer_bad_target);
        return 0;
    }

    clear_screen_entries();
    source = list_spellbook_pages(chosen);
    if (transfer_menu_count == 0) {
        write_message_line(transfer_owner_missing);
        return 0;
    }
    if (transfer_menu_count > 1)
        source = select_menu_list_record(transfer_owner_prompt, 0);
    if (source == 0) {
        write_message_line(transfer_no_owner);
        return 0;
    }

    clear_screen_entries();
    item = QMAJIK_ITEM_CONTENTS(source);
    while (item != 0) {
        if ((item->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
            add_text_list_entry(item, 0, 0);
        item = item->next;
    }
    item = select_ability_from_menu(transfer_item_prompt, 0);
    if (item == 0) {
        write_message_line(transfer_no_owner);
        return 0;
    }

    clear_screen_entries();
    target = list_pack_spellbooks(actor);
    if (transfer_menu_count == 0) {
        write_message_line(transfer_target_source_missing);
        return 0;
    }
    if (transfer_menu_count == 1) {
        write_message_line(transfer_second_source_missing);
        return 0;
    }
    target = select_menu_list_record(transfer_target_prompt, 0);
    if (target == 0) {
        write_message_line(transfer_no_owner);
        return 0;
    }
    if ((definition->traits & QMAJIK_ACTOR_TRAIT_DIVINE_LIBRARY) != 0) {
        if ((target->flags & QMAJIK_ITEM_BOOK_TRADITION_ONE) == 0) {
            write_message_line(transfer_bad_target);
            return 0;
        }
    } else if ((target->flags & QMAJIK_ITEM_BOOK_TRADITION_TWO) == 0) {
        write_message_line(transfer_bad_target);
        return 0;
    }

    if (target == chosen) {
        write_message_line(transfer_same_target);
        return 1;
    }

    count = transfer_item_definitions[
                item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                .definition_parameters[
                    QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX];
    for (index = 0; index < count; ++index)
        target = target->next;

    insertion = QMAJIK_ITEM_CONTENTS(target);
    while (insertion != 0) {
        if ((insertion->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
            (int)insertion->kind >= (int)item->kind)
            break;
        insertion = insertion->next;
    }

    if (QMAJIK_ITEM_CONTENTS(source) == item)
        QMAJIK_ITEM_CONTENTS(source) = item->next;
    if (item->previous != 0)
        item->previous->next = item->next;
    if (item->next != 0)
        item->next->previous = item->previous;
    item->previous = 0;
    item->next = 0;

    if (insertion == 0) {
        attach_generation_record(&QMAJIK_ITEM_CONTENTS(target), item, 0);
    } else {
        if (insertion->kind == item->kind) {
            write_message_line(transfer_duplicate_kind);
            free_record_chain(item);
            return 1;
        }
        if (QMAJIK_ITEM_CONTENTS(target) == insertion)
            QMAJIK_ITEM_CONTENTS(target) = item;
        item->previous = insertion->previous;
        if (insertion->previous != 0)
            insertion->previous->next = item;
        item->next = insertion;
        insertion->previous = item;
    }
    write_message_line(transfer_complete);
    return 1;
}

#undef transfer_menu_count
#undef transfer_item_definitions
#undef transfer_definition_groups
