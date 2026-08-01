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

extern struct transfer_definition_group far transfer_definition_groups[];
extern struct transfer_item_definition far transfer_item_definitions[];
extern int far transfer_menu_count;

extern void prepare_item_transfer(void);
extern struct transfer_actor far *select_special_item(
    struct transfer_actor far *actor);
extern struct transfer_actor far *select_flagged_node(
    struct transfer_actor far *actor);
extern struct transfer_actor far *select_transfer_actor(char far *prompt,
                                                        int silent);
extern struct transfer_item far *select_transfer_item(char far *prompt,
                                                      int silent);
extern void prepare_transfer_item(struct transfer_item far *item,
                                  int first, int second);
extern void insert_transfer_item(struct transfer_item far **head,
                                 struct transfer_item far *item, int mode);
extern void handle_duplicate_transfer_item(struct transfer_item far *item);
extern void transfer_diagnostic(char far *message);

char transfer_first_source_missing[1] = {0};
char transfer_source_prompt[1] = {0};
char transfer_bad_target[1] = {0};
char transfer_owner_missing[1] = {0};
char transfer_owner_prompt[1] = {0};
char transfer_item_prompt[1] = {0};
char transfer_target_source_missing[1] = {0};
char transfer_second_source_missing[1] = {0};
char transfer_target_prompt[1] = {0};
char transfer_no_owner[1] = {0};
char transfer_same_target[1] = {0};
char transfer_complete[1] = {0};
char transfer_duplicate_kind[1] = {0};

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
    prepare_item_transfer();
    chosen = select_special_item(actor);
    if (transfer_menu_count == 0) {
        transfer_diagnostic(transfer_first_source_missing);
        return 0;
    }
    if (transfer_menu_count > 1)
        chosen = select_transfer_actor(transfer_source_prompt, 0);
    if (chosen == 0) {
        transfer_diagnostic(transfer_no_owner);
        return 0;
    }
    if ((definition->flags & 8) != 0) {
        if ((chosen->flags & 0x40) == 0) {
            transfer_diagnostic(transfer_bad_target);
            return 0;
        }
    } else if ((chosen->flags & 0x80) == 0) {
        transfer_diagnostic(transfer_bad_target);
        return 0;
    }

    prepare_item_transfer();
    source = select_flagged_node(chosen);
    if (transfer_menu_count == 0) {
        transfer_diagnostic(transfer_owner_missing);
        return 0;
    }
    if (transfer_menu_count > 1)
        source = select_transfer_actor(transfer_owner_prompt, 0);
    if (source == 0) {
        transfer_diagnostic(transfer_no_owner);
        return 0;
    }

    prepare_item_transfer();
    item = source->items;
    while (item != 0) {
        if ((item->kind & 0x8000) != 0)
            prepare_transfer_item(item, 0, 0);
        item = item->next;
    }
    item = select_transfer_item(transfer_item_prompt, 0);
    if (item == 0) {
        transfer_diagnostic(transfer_no_owner);
        return 0;
    }

    prepare_item_transfer();
    target = select_special_item(actor);
    if (transfer_menu_count == 0) {
        transfer_diagnostic(transfer_target_source_missing);
        return 0;
    }
    if (transfer_menu_count == 1) {
        transfer_diagnostic(transfer_second_source_missing);
        return 0;
    }
    target = select_transfer_actor(transfer_target_prompt, 0);
    if (target == 0) {
        transfer_diagnostic(transfer_no_owner);
        return 0;
    }
    if ((definition->flags & 8) != 0) {
        if ((target->flags & 0x40) == 0) {
            transfer_diagnostic(transfer_bad_target);
            return 0;
        }
    } else if ((target->flags & 0x80) == 0) {
        transfer_diagnostic(transfer_bad_target);
        return 0;
    }

    if (target == chosen) {
        transfer_diagnostic(transfer_same_target);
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
        insert_transfer_item(&target->items, item, 0);
    } else {
        if (insertion->kind == item->kind) {
            transfer_diagnostic(transfer_duplicate_kind);
            handle_duplicate_transfer_item(item);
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
    transfer_diagnostic(transfer_complete);
    return 1;
}
