/* Monster wear and take-off actions recovered from MAJIK.EXE. */

/* Bare 20-byte pool record (catalog section 1): an item's effect chain. */
struct slave_record {
    struct slave_record far *next;      /* +0x00 */
    struct slave_record far *previous;  /* +0x04 */
    int kind;                           /* +0x08 */
    int handler;                        /* +0x0a */
    int flags;                          /* +0x0c */
    int tag;                            /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12 */
};

/* Item record (catalog section 6). */
struct slave_item {
    struct slave_item far *next;    /* +0x00 */
    struct slave_item far *previous;/* +0x04 */
    int level;                      /* +0x08: the clamped level the factory fills */
    unsigned char quality;          /* +0x0a */
    unsigned char appearance;       /* +0x0b */
    unsigned char grade;            /* +0x0c */
    unsigned char row;              /* +0x0d: the square it lies on */
    unsigned char column;           /* +0x0e */
    unsigned char variant;          /* +0x0f: variant within the kind's descriptors */
    unsigned int flags;             /* +0x10: bit 1 links a fastened chain */
    unsigned char kind;             /* +0x12: kind within the class table */
    unsigned char class;            /* +0x13: which class table */
    struct slave_record far *effects; /* +0x14: the item's effect chain */
};

/* The sixteen equipment-slot pointers hanging at creature+0x1c. */
struct slave_equipment {
    struct slave_item far *slots[16];
};

/* Stats-block view (catalog section 4); nothing in it is read here. */
struct slave_stats {
    unsigned char stat_copy[6];     /* +0x00: working copies of the six base stats */
    unsigned char first_base_stat;  /* +0x06: stats_base[0] */
    unsigned char resistance;       /* +0x07: stats_base[1] */
};

/* Partial view of a creature record (catalog section 3). */
struct slave_actor {
    struct slave_actor far *next;   /* +0x00: pool-record chain */
    struct slave_actor far *previous;/* +0x04 */
    void far *effects;              /* +0x08: the creature's effect chain */
    void far *owner;                /* +0x0c: the creature it serves, when recruited */
    void far *quarry;               /* +0x10: what it has fixed on */
    struct slave_stats far *stats;  /* +0x14: the 28-byte stats block */
    struct slave_item far *inventory; /* +0x18: carried-item list */
    struct slave_equipment far *equipment; /* +0x1c: the equipment-slot block */
    void far *slots_spare;          /* +0x20: cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24: banked turn credit */
    unsigned char variant;          /* +0x26: variant template index */
    unsigned char kind_index;       /* +0x27: creature-kind index */
    unsigned char level;            /* +0x28 */
    unsigned char armour;           /* +0x29 */
    unsigned char shield;           /* +0x2a */
    unsigned char row;              /* +0x2b: the square it stands on */
    unsigned char column;           /* +0x2c */
    unsigned char state_flags;      /* +0x2d */
    unsigned char glyph;            /* +0x2e */
    unsigned char temperament;      /* +0x2f */
    unsigned char modes;            /* +0x30: bit 0x10 = flying (treads softly) */
};

/* Item variant descriptor, 33 bytes (catalog section 7). */
struct slave_descriptor {
    char descriptor_head[4];        /* leading fields the catalog leaves unnamed */
    int armour_count;               /* +0x04: armour dice count */
    int armour_faces;               /* +0x06 */
    int armour_base;                /* +0x08 */
    char detail_fields[8];          /* +0x0a: fields between the dice and the rank */
    unsigned char rank;             /* +0x12: entry rank */
    unsigned char grade;            /* +0x13 */
    unsigned char appearance;       /* +0x14 */
    void far *enchantments;         /* +0x15: enchantment list, or null */
    void far *properties;           /* +0x19: property list; a zero word ends it */
    unsigned int categories;        /* +0x1d: bit 0x100 = wearing it claims slot 1 */
    unsigned int descriptor_flags;  /* +0x1f: bit 0x4000 = fastens onto a worn item
                                       (the catalog's listed-when-contained bit) */
};

/* Item kind entry, 11 bytes (catalog section 7). */
struct slave_definition {
    char kind_head[5];                          /* leading kind-entry fields */
    struct slave_descriptor far *descriptors;   /* +0x05: the kind's variant descriptors */
    unsigned int rank_flags;                    /* +0x09: kind rank flags */
};

#ifdef QMAJIK_C284_TRANSLATION_UNIT
/* Per-class kind-table pointers (nd003a+16765; the class-tables region
   the catalog places at 0x4_4C67, section 7). */
#define definition_groups \
    ((struct slave_definition far * far *)(&nd003a + 16765U))
#define message_buffer ((char far *)shared_message_buffer)
#else
extern struct slave_definition far * far definition_groups[];
extern char far message_buffer[];
#endif
extern int far menu_list_count;
extern unsigned char far nd005;
/* How many entries the last inventory menu drew (nd005+0xEC4). */
#define menu_list_count (*(int far *)(&nd005 + 3780))

extern int clear_screen_entries(void);
extern int draw_actor_inventory(struct slave_actor far *actor,
                                unsigned int display_mask);
extern struct slave_item far *select_menu_list_record(
    char far *prompt, int silent);
extern int select_actor_hand_slot(struct slave_actor far *actor);
extern int find_available_hand_slot(struct slave_actor far *actor,
                                    struct slave_item far *item);
extern int random_below(int upper);
extern int place_current_linked_target(struct slave_actor far *actor);
extern int visit_chained_owner_actions(void far *item, int wanted_kind);
extern int show_generic_fatal_message(int first, int second);
extern char far *format_item_display_name(struct slave_item far *item);
extern int walk_mutating_effects(struct slave_item far *item,
                                 int wanted_kind);
extern int refresh_actor_item(struct slave_actor far *actor,
                              struct slave_item far *item);

int wear_selected_item(struct slave_actor far *actor,
                       struct slave_item far *selected);
int detach_selected_item(struct slave_actor far *actor,
                         struct slave_item far *selected);
int takeoff_selected_item(struct slave_actor far *actor,
                          struct slave_item far *selected);

static char monster_cannot_wear[] =
    "the monster is unable to wear things";
static char monster_flying_wear[] =
    "the monster is flying and cannot wear things";
static char nothing_chosen[] = "nothing chosen";
static char monster_flying_takeoff[] =
    "the monster is flying and cannot takeoff things";
static char nothing_worn[] = "not wearing anything";
static char takeoff_prompt[] = "Take off what?";
static char nothing_to_fast[] = "there is nothing to fasten it to!";
static char no_place_to_put[] = "no place to put it";
#ifdef QMAJIK_C284_TRANSLATION_UNIT
/* The "the " string inside the game-state block (DGROUP offset 293). */
#define article ((char near *)293)
#else
static char article[] = "the ";
#endif
static char puts_the[] = " puts the";
static char in_pack[] = "in it's pack";
static char puts_on[] = " puts on the";
static char takes_off[] = " takes off the";

/* Monster 'wear' command: refused without an equipment block or while
   flying (mode 0x10); otherwise the chosen item goes to
   wear_selected_item. */
int action_w_for_actor(struct slave_actor far *actor)
{
    struct slave_item far *selected;

    if (actor->equipment == 0) {
        write_message_line(monster_cannot_wear);
        return 0;
    }
    if ((actor->modes & 0x10) != 0) {
        write_message_line(monster_flying_wear);
        return 0;
    }
    clear_screen_entries();
    selected = notify_matching_items(actor, 0x3ff, 0x4000);
    if (selected == 0) {
        write_message_line(nothing_chosen);
        return 0;
    }
    return wear_selected_item(actor, selected);
}

/* Monster 'take off' command: same guards, then the worn-item menu
   picks what takeoff_selected_item removes. */
int action_t_for_actor(struct slave_actor far *actor)
{
    struct slave_item far *selected;

    if (actor->equipment == 0) {
        write_message_line(monster_cannot_wear);
        return 0;
    }
    if ((actor->modes & 0x10) != 0) {
        write_message_line(monster_flying_takeoff);
        return 0;
    }
    clear_screen_entries();
    draw_actor_inventory(actor, 0x3ff);
    if (menu_list_count == 0) {
        write_message_line(nothing_worn);
        return 0;
    }
    selected = select_menu_list_record(takeoff_prompt, 1);
    if (selected == 0) {
        write_message_line(nothing_chosen);
        return 0;
    }
    return takeoff_selected_item(actor, selected);
}

/* Put the item on.  Fastenable items (descriptor flag 0x4000) chain
   onto the end of a chosen hand slot's item (item flag bit 1 links the
   chain); ordinary items take a free slot, and one whose category bit
   0x100 claims slot 1 first sends the current occupant back to the
   pack.  Kind 0x3eb lets a held item veto its removal; kind 0x3e9
   fires the worn item's on-wear effects. */
int wear_selected_item(struct slave_actor far *actor,
                       struct slave_item far *selected)
{
    struct slave_item far * far *equipment_cursor;
    struct slave_item far *chain_cursor;
    struct slave_descriptor far *descriptor;
    struct slave_definition far *definition;
    register int index;

    equipment_cursor = actor->equipment->slots;
    definition = &definition_groups[selected->class][selected->kind];
    descriptor = &definition->descriptors[selected->variant];
    if ((descriptor->descriptor_flags & 0x4000) == 0)
        goto regular_item;

    if ((index = select_actor_hand_slot(actor)) < 0) {
        write_message_line(nothing_to_fast);
        goto failed;
    }
    equipment_cursor += index;
    if (detach_selected_item(actor, selected) != 0)
        goto succeeded;
    chain_cursor = *equipment_cursor;
    while (chain_cursor->next != 0 &&
           (chain_cursor->flags | 1) != 0)  /* (sic: |, always true) */
        chain_cursor = chain_cursor->next;
    chain_cursor->next = selected;
    selected->previous = chain_cursor;
    chain_cursor->flags |= 1;
    goto equipped;

regular_item:
    if ((index = find_available_hand_slot(actor, selected)) < 0) {
        write_message_line(no_place_to_put);
        goto failed;
    }
    goto regular_item_selected;

failed:
    return 0;

regular_item_selected:
    if (detach_selected_item(actor, selected) != 0)
        goto succeeded;

    if ((descriptor->categories & 0x100) != 0) {
        if (actor->equipment->slots[1] != 0) {
            if (visit_chained_owner_actions(
                    actor->equipment->slots[1], 0x3eb) != 0)
                goto finished;
            insert_inventory_chain(actor, actor->equipment->slots[1]);
            strcpy(message_buffer, (char far *)article);
            strcat(message_buffer, describe_related_owner(actor));
            strcat(message_buffer, puts_the);
            strcat(message_buffer,
                   format_item_display_name(
                       actor->equipment->slots[1]));
            strcat(message_buffer, in_pack);
            write_message_line(message_buffer);
            if (actor->equipment->slots[1] ==
                actor->equipment->slots[0])
                actor->equipment->slots[0] = 0;
        }
        actor->equipment->slots[1] = selected;
    }
    equipment_cursor += index;
    *equipment_cursor = selected;

equipped:
    strcpy(message_buffer, (char far *)article);
    strcat(message_buffer, describe_related_owner(actor));
    strcat(message_buffer, puts_on);
    strcat(message_buffer, format_item_display_name(selected));
    play_sound_effect(0);
    write_message_line(message_buffer);
    walk_mutating_effects(selected, 0x3e9);

finished:
    actor->stored_moves += actor_minimum_value(actor);
succeeded:
    return 1;
}

/* Free the item from wherever it is held.  Pack items just unlink; an
   item in hand slot 0 or 1 may veto (kind 0x3eb) - a veto still costs
   the turn.  Returns non-zero when the caller must stop. */
int detach_selected_item(struct slave_actor far *actor,
                         struct slave_item far *selected)
{
    if (actor->equipment->slots[0] != selected &&
        actor->equipment->slots[1] != selected) {
        unlink_actor_node(actor, selected);
        goto zero_return;
    }
    if (actor->equipment->slots[0] == selected) {
        if (visit_chained_owner_actions(selected, 0x3eb) != 0)
            goto finished;
        actor->equipment->slots[0] = 0;
    }
    if (actor->equipment->slots[1] != selected)
        goto zero_return;
    if (visit_chained_owner_actions(selected, 0x3eb) == 0)
        goto clear_secondary;

finished:
    actor->stored_moves += actor_minimum_value(actor);
    return 1;

clear_secondary:
    actor->equipment->slots[1] = 0;
zero_return:
    return 0;
}

/* Take the item off.  Ordinary items stamp their fastened chain with
   the actor's square and may be vetoed by kind 0x3ea (on-take-off);
   fastened items (descriptor flag 0x4000) instead unlink from their
   chain, clearing the link bits.  Either way the item returns to the
   pack with a message. */
int takeoff_selected_item(struct slave_actor far *actor,
                          struct slave_item far *selected)
{
    struct slave_item far * far *equipment_cursor;
    struct slave_item far *chain_cursor;
    struct slave_descriptor far *descriptor;
    struct slave_definition far *definition;
    register int index;

    definition = &definition_groups[selected->class][selected->kind];
    descriptor = &definition->descriptors[selected->variant];
    chain_cursor = selected;
    chain_cursor->row = actor->row;
    chain_cursor->column = actor->column;
    if ((descriptor->descriptor_flags & 0x4000) == 0) {
        while (chain_cursor != 0) {
            chain_cursor->row = actor->row;
            chain_cursor->column = actor->column;
            if ((chain_cursor->flags & 1) != 0)
                chain_cursor = chain_cursor->next;
            else
                chain_cursor = 0;
        }
        if (visit_chained_owner_actions(selected, 0x3ea) != 0)
            goto finished;
    }

    equipment_cursor = actor->equipment->slots;
    definition = &definition_groups[selected->class][selected->kind];
    descriptor = &definition->descriptors[selected->variant];
    if ((descriptor->descriptor_flags & 0x4000) != 0) {
        if (visit_action_nodes(selected->effects, 0x3ea,
                               selected) != 0)
            goto finished;
        if ((selected->flags & 1) == 0)
            selected->previous->flags &= 0xfffe;
        selected->flags &= 0xfffe;
        selected->previous->next = selected->next;
        if (selected->next != 0)
            selected->next->previous = selected->previous;
        selected->next = 0;
        selected->previous = 0;
    } else {
        for (index = 0; index < 16; ++index) {
            if (*equipment_cursor == selected)
                *equipment_cursor = 0;
            ++equipment_cursor;
        }
    }

    insert_inventory_chain(actor, selected);
    strcpy(message_buffer, (char far *)article);
    strcat(message_buffer, describe_related_owner(actor));
    strcat(message_buffer, takes_off);
    strcat(message_buffer, format_item_display_name(selected));
    play_sound_effect(0);
    write_message_line(message_buffer);

finished:
    actor->stored_moves += actor_minimum_value(actor);
    return 1;
}

#undef menu_list_count
#ifdef QMAJIK_C284_TRANSLATION_UNIT
#undef message_buffer
#undef definition_groups
#endif
