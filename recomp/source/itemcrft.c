/* Menu-driven spell weaving onto a gem recovered from MAJIK.EXE. */

/* Record used both as an item (gem/book) and as a spell record. */
struct craft_item {
    struct craft_item far *next;          /* +0x00 chain link */
    struct craft_item far *previous;      /* +0x04 backward link */
    int kind;                             /* +0x08 kind word; 0x8000 marks a master-variant spell */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int link_flags;              /* +0x0c attach flags; bit 0 chains grouped records */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int flags;                   /* +0x10 item flags; 0x20 = gem already woven */
    unsigned char subtype;                /* +0x12 kind within the class table */
    unsigned char group;                  /* +0x13 which class table */
    struct craft_item far *contents;      /* +0x14 the chain hanging beneath it */
};

/* The two hand slots out of the sixteen equipment-slot pointers. */
struct craft_equipment {
    struct craft_item far *first;
    struct craft_item far *second;
};

/* Creature record head; slots and level are used. */
struct craft_source_actor {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 the 28-byte stats block */
    void far *inventory;                  /* +0x18 carried-item list */
    struct craft_equipment far *equipment;/* +0x1c equipment-slot pointers */
    char before_stored_moves[4];          /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                     /* +0x24 banked turn credit */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 creature level — the weave strength's base */
};

/* The triggering effect record; its magnitude sets the attempt count. */
struct craft_action {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int record_kind;             /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int link_flags;              /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int attempts;                         /* +0x12 magnitude */
};

/* Kind entry (11 bytes) inside a class table. */
struct craft_definition {
    unsigned char glyph;                  /* +0x00 the kind's ground glyph */
    char far *name;                       /* +0x01 the kind's name */
    char far *variants;                   /* +0x05 the kind's variant table — the gem identity test */
    unsigned int rank_flags;              /* +0x09 */
};

/* Master variant table entry (33 bytes, table at image 0x4CA50). */
struct craft_item_definition {
    char before_glyph[4];                 /* +0x00 leading bytes, unread here */
    unsigned char glyph;                  /* +0x04 display glyph */
    char far *name;                       /* +0x05 the spell's name */
    unsigned int flags;                   /* +0x09 behaviour flags */
    unsigned int strength;                /* +0x0b */
    int attachment_value;                 /* +0x0d handler number stored into woven records */
    unsigned int map_object_handler;      /* +0x0f run while lying on the map */
    unsigned int actor_handler;           /* +0x11 run while on a creature */
    unsigned int direct_handler;          /* +0x13 always run */
    unsigned int record_kind;             /* +0x15 effect kind it creates */
    unsigned int clear_mask;              /* +0x17 state bits its expiry clears */
    unsigned int duration_scale;          /* +0x19 */
    char far *description;                /* +0x1b condition text */
    unsigned int record_handler;          /* +0x1f handler stored into created records */
};

extern unsigned char master_variant_table_end;
extern unsigned char nd003a;
extern unsigned char far nd005;
#define craft_definition_groups \
    ((struct craft_definition far * far * far)(&nd003a + 16765U))
#define craft_gem_variants ((char far *)(&nd003a + 12816U))
#define craft_item_definitions \
    ((struct craft_item_definition far *)(&master_variant_table_end - 4257U))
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
extern struct craft_item far *select_ability_from_menu(char far *prompt,
                                                     int silent);

/* Weave spells onto a gem held in hand: pick the gem (its kind's
   variant table must be the gem table, and it must not be woven
   already, flag 0x20), then for attempts/5+1 rounds pick a spellbook,
   a page, and a master-variant spell whose craft_kind_types class is
   nonzero.  Class 1 spells attach a tag-0x3ec/handler-0x6e record plus
   a tag-0x3eb/handler-0x7b one; class 2 a tag-0x417 record with the
   definition's own handler — magnitude is half the actor's level.
   Each round risks shattering the gem; the gem's 0x3ec effects run on
   the way out. */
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
             owner->subtype)->variants == craft_gem_variants) {
            add_text_list_entry(owner, 0, 0);
            tool = owner;
        }
    }

    owner = actor->equipment->second;
    if (owner != 0) {
        if ((craft_definition_groups[owner->group] +
             owner->subtype)->variants == craft_gem_variants) {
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
        owner = list_pack_spellbooks(actor);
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
        owner = list_spellbook_pages(owner);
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

        record = select_ability_from_menu(craft_item_prompt, 0);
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
            release_item_chain(tool);
            play_sound_effect(14);
            write_message_line(craft_destroyed_message);
            return 1;
        }

        scale = actor->level / 2;
        switch (craft_kind_types[record->kind & 0x7fff]) {
        case 1:
            attachment = (void far *)make_record(
                record->kind, record->flags, scale, 0x3ec, 0x6e);
            attach_generation_record(&tool->contents, attachment, 1);
            attachment = (void far *)make_record(
                record->kind, record->flags, scale, 0x3eb, 0x7b);
            break;
        case 2:
            attachment = (void far *)make_record(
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
#undef craft_gem_variants
#undef craft_definition_groups
