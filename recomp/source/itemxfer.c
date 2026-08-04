/* Menu-driven spell transcription between spellbooks recovered from MAJIK.EXE. */

/* Spell record inside a page's contents chain. */
struct transfer_item {
    struct transfer_item far *next;       /* +0x00 chain link */
    struct transfer_item far *previous;   /* +0x04 backward link */
    int kind;                             /* +0x08 kind word; 0x8000 marks a master-variant spell */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    unsigned int magnitude;               /* +0x12 */
    struct transfer_item far *contents;   /* +0x14 the chain hanging beneath it */
};

/* Mixed view: the acting creature (variant/kind index), the chosen
   books (item flags), and the pages (contents chain) all pass through
   this shape. */
struct transfer_actor {
    struct transfer_actor far *next;      /* +0x00 chain link */
    char before_flags[0x0c];              /* backward link and item head fields — unread here */
    unsigned int flags;                   /* +0x10 item flags; 0x40/0x80 mark the readable book classes */
    char before_items[2];                 /* +0x12 kind/class bytes — unread here */
    struct transfer_item far *items;      /* +0x14 the contents chain (a book's pages, a page's spells) */
    char before_variant[0x0e];            /* +0x18 creature middle — unread here */
    unsigned char variant;                /* +0x26 creature variant */
    unsigned char kind_index;             /* +0x27 creature-kind index */
};

/* Creature template (50 bytes); only the traits word is read. */
struct transfer_definition {
    char before_traits[0x2e];             /* numbers, dice, stats, grants — unread here */
    unsigned int traits;                  /* +0x2e trait bits; bit 8 selects which book class reads */
    unsigned int template_flags;          /* +0x30 */
};

/* Bestiary kind-pointer entry (12 bytes, table at nd004+0x3144). */
struct transfer_definition_group {
    struct transfer_definition far *definitions; /* +0x00 the kind's variant templates */
    int variant_count;                    /* +0x04 how many templates */
    char after_count[6];                  /* +0x06 unread here */
};

/* Master variant table entry (33 bytes); only the depth byte is read. */
struct transfer_item_definition {
    char before_depth[2];                 /* +0x00 unread here */
    unsigned char depth;                  /* +0x02 books stepped past before inserting */
    unsigned char divisor;                /* +0x03 spread divisor used elsewhere */
    unsigned char glyph;                  /* +0x04 display glyph */
    char far *name;                       /* +0x05 the spell's name */
    unsigned int flags;                   /* +0x09 behaviour flags */
    unsigned int strength;                /* +0x0b */
    unsigned int handler;                 /* +0x0d handler number */
    unsigned int map_object_handler;      /* +0x0f run while lying on the map */
    unsigned int actor_handler;           /* +0x11 run while on a creature */
    unsigned int direct_handler;          /* +0x13 always run */
    unsigned int record_kind;             /* +0x15 effect kind it creates */
    unsigned int clear_mask;              /* +0x17 state bits its expiry clears */
    unsigned int duration_scale;          /* +0x19 */
    char far *description;                /* +0x1b condition text */
    unsigned int record_handler;          /* +0x1f handler stored into created records */
};

extern unsigned char nd004;
#define name_group_table_base ((unsigned char far *)&nd004 + 0x3144)
extern unsigned char master_variant_table_end;
#define transfer_definition_groups \
    ((struct transfer_definition_group far *)name_group_table_base)
#define transfer_item_definitions \
    ((struct transfer_item_definition far *)(&master_variant_table_end - 4257U))
extern int far transfer_menu_count;
extern unsigned char far nd005;
#define transfer_menu_count (*(int far *)(&nd005 + 3780))

extern void far *list_pack_spellbooks();
extern void far *list_spellbook_pages();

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

    definition = transfer_definition_groups[actor->kind_index].definitions;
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
    if ((definition->traits & 8) != 0) {
        if ((chosen->flags & 0x40) == 0) {
            write_message_line(transfer_bad_target);
            return 0;
        }
    } else if ((chosen->flags & 0x80) == 0) {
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
    item = source->items;
    while (item != 0) {
        if ((item->kind & 0x8000) != 0)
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
    if ((definition->traits & 8) != 0) {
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
            free_record_chain(item);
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
