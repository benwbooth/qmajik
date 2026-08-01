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

extern struct craft_definition far * far craft_definition_groups[];
extern struct craft_item_definition far craft_item_definitions[];
extern char far craft_tool_marker[];
extern int far craft_menu_count;

int craft_kind_types[1];
char craft_no_tool_message[1] = {0};
char craft_tool_prompt[1] = {0};
char craft_null_message[1] = {0};
char craft_used_tool_message[1] = {0};
char craft_no_source_message[1] = {0};
char craft_source_prompt[1] = {0};
char craft_no_owner_message[1] = {0};
char craft_owner_prompt[1] = {0};
char craft_item_prompt[1] = {0};
char craft_destroyed_message[1] = {0};
char craft_bad_kind_message[1] = {0};
char craft_message_buffer[1] = {0};
char craft_message_prefix[1] = {0};
char craft_message_suffix[1] = {0};

extern void reset_craft_menu(void);
extern void prepare_item_transfer(void);
extern void prepare_transfer_item(struct craft_item far *item,
                                  int first, int second);
extern struct craft_item far *get_craft_actor(
    struct craft_source_actor far *actor);
extern struct craft_item far *get_craft_owner(struct craft_item far *actor);
extern struct craft_item far *select_craft_actor(char far *prompt, int silent);
extern struct craft_item far *select_menu_list_record(char far *prompt,
                                                      int silent);
extern struct craft_item far *select_actor_from_menu(char far *prompt,
                                                     int silent);
extern void craft_diagnostic();
extern int craft_random(int limit);
extern void destroy_craft_item(struct craft_item far *item);
extern void refresh_craft_status(int kind);
extern unsigned long create_craft_attachment(int kind, int value,
                                             int scale, int effect,
                                             int parameter);
extern void insert_craft_attachment(struct craft_item far **head,
                                    void far *attachment, int mode);
extern void begin_craft_message(int channel, char near *buffer,
                                char far *text);
extern void append_craft_message(int channel, char near *buffer,
                                 char far *text);
extern void finish_craft_tool(struct craft_item far *tool, int effect);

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
    reset_craft_menu();
    prepare_item_transfer();

    owner = actor->equipment->first;
    if (owner != 0) {
        if ((craft_definition_groups[owner->group] +
             owner->subtype)->marker == craft_tool_marker) {
            prepare_transfer_item(owner, 0, 0);
            tool = owner;
        }
    }

    owner = actor->equipment->second;
    if (owner != 0) {
        if ((craft_definition_groups[owner->group] +
             owner->subtype)->marker == craft_tool_marker) {
            prepare_transfer_item(owner, 0, 0);
            tool = owner;
        }
    }

    if (craft_menu_count == 0) {
        craft_diagnostic(craft_no_tool_message);
        return 0;
    }
    if (craft_menu_count > 1)
        tool = select_menu_list_record(craft_tool_prompt, 1);
    if (tool == 0) {
        craft_diagnostic(craft_null_message);
        return 0;
    }
    if ((tool->flags & 0x20) != 0) {
        craft_diagnostic(craft_used_tool_message);
        return 0;
    }

    attempt_count = action->attempts / 5 + 1;
    for (attempt = 0; attempt < attempt_count; ++attempt) {
        prepare_item_transfer();
        owner = get_craft_actor(actor);
        if (craft_menu_count == 0) {
            craft_diagnostic(craft_no_source_message);
            return 0;
        }
        if (craft_menu_count > 1)
            owner = select_craft_actor(craft_source_prompt, 0);
        if (owner == 0) {
            craft_diagnostic(craft_null_message);
            finish_craft_tool(tool, 0x3ec);
            return 0;
        }

        prepare_item_transfer();
        owner = get_craft_owner(owner);
        if (craft_menu_count == 0) {
            craft_diagnostic(craft_no_owner_message);
            finish_craft_tool(tool, 0x3ec);
            return 0;
        }
        if (craft_menu_count > 1)
            owner = select_craft_actor(craft_owner_prompt, 0);
        if (owner == 0) {
            craft_diagnostic(craft_null_message);
            finish_craft_tool(tool, 0x3ec);
            return 0;
        }

        prepare_item_transfer();
        record = owner->contents;
        while (record != 0) {
            if ((record->kind & 0x8000) != 0 &&
                craft_kind_types[record->kind & 0x7fff] != 0)
                prepare_transfer_item(record, 0, 0);
            while ((record->link_flags & 1) != 0)
                record = record->next;
            record = record->next;
        }

        record = select_actor_from_menu(craft_item_prompt, 0);
        if (record == 0) {
            craft_diagnostic(craft_null_message);
            --attempt;
            continue;
        }

        if (craft_random(attempt_count * 3) <= attempt + 1) {
            if (actor->equipment->first == tool)
                actor->equipment->first = 0;
            if (actor->equipment->second == tool)
                actor->equipment->second = 0;
            destroy_craft_item(tool);
            refresh_craft_status(14);
            craft_diagnostic(craft_destroyed_message);
            return 1;
        }

        scale = actor->crafting_value / 2;
        switch (craft_kind_types[record->kind & 0x7fff]) {
        case 1:
            attachment = (void far *)create_craft_attachment(
                record->kind, record->flags, scale, 0x3ec, 0x6e);
            insert_craft_attachment(&tool->contents, attachment, 1);
            attachment = (void far *)create_craft_attachment(
                record->kind, record->flags, scale, 0x3eb, 0x7b);
            break;
        case 2:
            attachment = (void far *)create_craft_attachment(
                record->kind, record->flags, scale, 0x417,
                craft_item_definitions[record->kind & 0x7fff].attachment_value);
            break;
        default:
            goto bad_craft_kind;
        }

        insert_craft_attachment(&tool->contents, attachment, 0);
        tool->flags |= 0x20;
        begin_craft_message(6, (char near *)craft_message_buffer,
                            craft_message_prefix);
        append_craft_message(6, (char near *)craft_message_buffer,
                             craft_item_definitions[record->kind & 0x7fff].name);
        append_craft_message(6, (char near *)craft_message_buffer,
                             craft_message_suffix);
        craft_diagnostic(6, (char near *)craft_message_buffer);
        goto craft_attempt_done;

bad_craft_kind:
        craft_diagnostic(craft_bad_kind_message);
craft_attempt_done:
        ;
    }

    finish_craft_tool(tool, 0x3ec);
    return 1;
}
