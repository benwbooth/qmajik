/* Menu-driven item crafting/attachment action recovered from MAJIK.EXE. */

struct craft_item {
    struct craft_item far *next;
    struct craft_item far *previous;
    int kind;
    char unused_0a[2];
    unsigned int link_flags;
    char unused_0e[2];
    unsigned int flags;
    unsigned char subtype;
    unsigned char group;
    struct craft_item far *contents;
};

struct craft_equipment {
    struct craft_item far *first;
    struct craft_item far *second;
};

struct craft_source_actor {
    char unused_00[0x1c];
    struct craft_equipment far *equipment;
    char unused_20[8];
    unsigned char crafting_value;
};

struct craft_action {
    char unused_00[0x12];
    int attempts;
};

struct craft_definition {
    char unused_00[5];
    char far *marker;
    char unused_09[2];
};

struct craft_item_definition {
    char unused_00[5];
    char far *name;
    char unused_09[4];
    int attachment_value;
    char unused_0f[18];
};

extern unsigned char type_data_tail;
extern unsigned char nd003a;
extern unsigned char far nd005;
#define craft_definition_groups \
    ((struct craft_definition far * far * far)(&nd003a + 16765U))
#define craft_tool_marker ((char far *)(&nd003a + 12816U))
#define craft_item_definitions \
    ((struct craft_item_definition far *)(&type_data_tail - 4257U))
#define craft_menu_count (*(int far *)(&nd005 + 3780))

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

extern struct craft_item far *select_menu_list_record(char far *prompt,
                                                      int silent);
extern struct craft_item far *select_actor_from_menu(char far *prompt,
                                                     int silent);

int craft_item_attachment(struct craft_source_actor far *actor,
                          struct craft_action far *action)
{
    struct craft_item far *owner;
    struct craft_item far *tool;
    void far *attachment;
    struct craft_item far *record;
    int attempt_count;
    register int attempt;
    register int scale;

    if (actor->equipment == 0)
        return 0;

    tool = 0;
    clear_message_area();
    clear_screen_entries();

    owner = actor->equipment->first;
    if (owner != 0) {
        if ((craft_definition_groups[owner->group] +
             owner->subtype)->marker == craft_tool_marker) {
            add_text_list_entry(owner, 0, 0);
            tool = owner;
        }
    }

    owner = actor->equipment->second;
    if (owner != 0) {
        if ((craft_definition_groups[owner->group] +
             owner->subtype)->marker == craft_tool_marker) {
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
    if ((tool->flags & 0x20) != 0) {
        write_message_line(craft_used_tool_message);
        return 0;
    }

    attempt_count = action->attempts / 5 + 1;
    for (attempt = 0; attempt < attempt_count; ++attempt) {
        clear_screen_entries();
        owner = select_special_item(actor);
        if (craft_menu_count == 0) {
            write_message_line(craft_no_source_message);
            return 0;
        }
        if (craft_menu_count > 1)
            owner = select_menu_list_record(craft_source_prompt, 0);
        if (owner == 0) {
            write_message_line(craft_null_message);
            walk_mutating_effects(tool, 0x3ec);
            return 0;
        }

        clear_screen_entries();
        owner = select_flagged_node(owner);
        if (craft_menu_count == 0) {
            write_message_line(craft_no_owner_message);
            walk_mutating_effects(tool, 0x3ec);
            return 0;
        }
        if (craft_menu_count > 1)
            owner = select_menu_list_record(craft_owner_prompt, 0);
        if (owner == 0) {
            write_message_line(craft_null_message);
            walk_mutating_effects(tool, 0x3ec);
            return 0;
        }

        clear_screen_entries();
        record = owner->contents;
        while (record != 0) {
            if ((record->kind & 0x8000) != 0 &&
                craft_kind_types[record->kind & 0x7fff] != 0)
                add_text_list_entry(record, 0, 0);
            while ((record->link_flags & 1) != 0)
                record = record->next;
            record = record->next;
        }

        record = select_actor_from_menu(craft_item_prompt, 0);
        if (record == 0) {
            write_message_line(craft_null_message);
            --attempt;
            continue;
        }

        if (random_below(attempt_count * 3) <= attempt + 1) {
            if (actor->equipment->first == tool)
                actor->equipment->first = 0;
            if (actor->equipment->second == tool)
                actor->equipment->second = 0;
            release_pooled_chain(tool);
            play_sound_effect(14);
            write_message_line(craft_destroyed_message);
            return 1;
        }

        scale = actor->crafting_value / 2;
        switch (craft_kind_types[record->kind & 0x7fff]) {
        case 1:
            attachment = (void far *)create_word_record(
                record->kind, record->flags, scale, 0x3ec, 0x6e);
            attach_generation_record(&tool->contents, attachment, 1);
            attachment = (void far *)create_word_record(
                record->kind, record->flags, scale, 0x3eb, 0x7b);
            break;
        case 2:
            attachment = (void far *)create_word_record(
                record->kind, record->flags, scale, 0x417,
                craft_item_definitions[record->kind & 0x7fff].attachment_value);
            break;
        default:
            goto bad_craft_kind;
        }

        attach_generation_record(&tool->contents, attachment, 0);
        tool->flags |= 0x20;
        strcpy(shared_message_buffer, craft_message_prefix);
        strcat(shared_message_buffer,
               craft_item_definitions[record->kind & 0x7fff].name);
        strcat(shared_message_buffer, craft_message_suffix);
        write_message_line(shared_message_buffer);
        goto craft_attempt_done;

bad_craft_kind:
        write_message_line(craft_bad_kind_message);
craft_attempt_done:
        ;
    }

    walk_mutating_effects(tool, 0x3ec);
    return 1;
}

#undef craft_menu_count
#undef craft_item_definitions
#undef craft_tool_marker
#undef craft_definition_groups
