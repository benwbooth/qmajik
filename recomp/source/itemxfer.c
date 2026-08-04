/* Menu-driven intrusive item transfer recovered from MAJIK.EXE. */

struct transfer_item {
    struct transfer_item far *next;
    struct transfer_item far *previous;
    int kind;
    char unused_0a[0x0a];
    struct transfer_item far *contents;
};

struct transfer_actor {
    struct transfer_actor far *next;
    char unused_04[0x0c];
    unsigned int flags;
    char unused_12[2];
    struct transfer_item far *items;
    char unused_18[0x0e];
    unsigned char subtype;
    unsigned char category;
};

struct transfer_definition {
    char unused_00[0x2e];
    unsigned int flags;
    char unused_30[2];
};

struct transfer_definition_group {
    struct transfer_definition far *definitions;
    char unused_04[8];
};

struct transfer_item_definition {
    char unused_00[2];
    unsigned char depth;
    char unused_03[0x1e];
};

extern unsigned char nd004;
#define name_group_table_base ((unsigned char far *)&nd004 + 0x3144)
extern unsigned char type_data_tail;
#define transfer_definition_groups \
    ((struct transfer_definition_group far *)name_group_table_base)
#define transfer_item_definitions \
    ((struct transfer_item_definition far *)(&type_data_tail - 4257U))
extern int far transfer_menu_count;
extern unsigned char far nd005;
#define transfer_menu_count (*(int far *)(&nd005 + 3780))

extern void far *select_special_item();
extern void far *select_flagged_node();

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

int transfer_selected_item(struct transfer_actor far *actor,
                           struct transfer_item far *item)
{
    struct transfer_actor far *chosen;
    struct transfer_actor far *target;
    struct transfer_actor far *source;
    struct transfer_item far *insertion;
    struct transfer_definition far *definition;
    register int index;
    register int count;

    definition = transfer_definition_groups[actor->category].definitions;
    definition += actor->subtype;
    clear_screen_entries();
    chosen = select_special_item(actor);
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
    if ((definition->flags & 8) != 0) {
        if ((chosen->flags & 0x40) == 0) {
            write_message_line(transfer_bad_target);
            return 0;
        }
    } else if ((chosen->flags & 0x80) == 0) {
        write_message_line(transfer_bad_target);
        return 0;
    }

    clear_screen_entries();
    source = select_flagged_node(chosen);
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
    item = source->items;
    while (item != 0) {
        if ((item->kind & 0x8000) != 0)
            add_text_list_entry(item, 0, 0);
        item = item->next;
    }
    item = select_actor_from_menu(transfer_item_prompt, 0);
    if (item == 0) {
        write_message_line(transfer_no_owner);
        return 0;
    }

    clear_screen_entries();
    target = select_special_item(actor);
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
    if ((definition->flags & 8) != 0) {
        if ((target->flags & 0x40) == 0) {
            write_message_line(transfer_bad_target);
            return 0;
        }
    } else if ((target->flags & 0x80) == 0) {
        write_message_line(transfer_bad_target);
        return 0;
    }

    if (target == chosen) {
        write_message_line(transfer_same_target);
        return 1;
    }

    count = transfer_item_definitions[item->kind & 0x7fff].depth;
    for (index = 0; index < count; ++index)
        target = target->next;

    insertion = target->items;
    while (insertion != 0) {
        if ((insertion->kind & 0x8000) != 0 &&
            insertion->kind >= item->kind)
            break;
        insertion = insertion->next;
    }

    if (source->items == item)
        source->items = item->next;
    if (item->previous != 0)
        item->previous->next = item->next;
    if (item->next != 0)
        item->next->previous = item->previous;
    item->previous = 0;
    item->next = 0;

    if (insertion == 0) {
        attach_generation_record(&target->items, item, 0);
    } else {
        if (insertion->kind == item->kind) {
            write_message_line(transfer_duplicate_kind);
            recycle_node_chain(item);
            return 1;
        }
        if (target->items == insertion)
            target->items = item;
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
