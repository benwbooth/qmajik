/* Innate-item invocation helper recovered from MAJIK.EXE. */

/* 28-byte stats block (catalog 4). */
struct innate_stats {
    unsigned char stat_copy[6];
    unsigned char stats_base[6];
    unsigned char seventh_stat;     /* +0x0c to-hit in the combat formulas */
    unsigned char eighth_stat;      /* +0x0d damage in the combat formulas */
    unsigned int maximum_hit_points;/* +0x0e */
    unsigned int hit_points;        /* +0x10 */
    unsigned char morale;           /* +0x12 */
    unsigned char mana;             /* +0x13 invocations spend this */
};

/* Effect record on an item: tag 0x417 marks an invocation, and the
   kind word's low fifteen bits index the master variant table. */
struct innate_effect {
    struct innate_effect far *next;
    struct innate_effect far *previous;
    unsigned int kind;              /* +0x08 */
    int handler;                    /* +0x0a index into the handler table */
};

/* Item record (catalog 6). */
struct innate_item {
    struct innate_item far *next;
    struct innate_item far *previous;
    int level;                      /* +0x08 the clamped level the factory fills */
    unsigned char quality;          /* +0x0a */
    unsigned char appearance;       /* +0x0b */
    unsigned char grade;            /* +0x0c */
    unsigned char row;              /* +0x0d the square it lies on */
    unsigned char column;           /* +0x0e */
    unsigned char variant;          /* +0x0f variant within the kind's descriptors */
    unsigned int flags;             /* +0x10 */
    unsigned char kind;             /* +0x12 kind within the class table */
    unsigned char class;            /* +0x13 which class table */
    struct innate_effect far *effects;  /* +0x14 the item's effect chain */
};

/* The sixteen equipment-slot pointers hanging at creature+0x1c. */
struct innate_equipment {
    struct innate_item far *slots[16];
};

/* Creature record (catalog 3). */
struct innate_actor {
    struct innate_actor far *next;
    struct innate_actor far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
    void far *owner;                /* +0x0c the creature it is tamed to */
    void far *quarry;               /* +0x10 */
    struct innate_stats far *stats; /* +0x14 */
    void far *pack;                 /* +0x18 carried-inventory chain */
    struct innate_equipment far *hands;     /* +0x1c equipment-slot pointers */
    void far *spare_pointer;        /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 action cost accumulator */
    unsigned char variant;          /* +0x26 */
    unsigned char kind_index;       /* +0x27 */
    unsigned char level;            /* +0x28 */
    unsigned char armour;           /* +0x29 */
    unsigned char shield;           /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
    unsigned char state_flags;      /* +0x2d bit 0x80: no longer there */
    unsigned char glyph;            /* +0x2e */
    unsigned char temperament;      /* +0x2f */
    unsigned char modes;            /* +0x30 bit 0x4: the shopkeeper is watching */
};

/* 33-byte master variant table entry (0x4_CA50, catalog 7/8): only the
   mana cost and the name pointer are read here. */
struct master_variant {
    unsigned char detail;           /* +0x00 purpose not recovered */
    unsigned char mana_cost;        /* +0x01 */
    char glyph_words[3];            /* +0x02; the variant's glyph sits at +0x04 */
    char far *name;                 /* +0x05 announced when invoked */
    char variant_tail[0x18];        /* +0x09 expiry and ring fields (catalog 7) */
};

typedef int (far *innate_handler)(struct innate_actor far *actor,
                                  struct innate_effect far *effect);

#ifndef QMAJIK_INVOKE_TRANSLATION_UNIT
extern struct innate_actor far *current_actor;
#endif
extern char far *action_blocked_message;
extern int menu_list_count;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))
#define menu_list_count (*(int far *)(&nd005 + 3780))
extern unsigned char master_variant_table_end;
/* The master variant table lies 4257 bytes before the type-data tail
   anchor; 5841 bytes past the table sits the handler table (0x4_E121,
   catalog 8). */
#define master_variants \
    ((struct master_variant far *)(&master_variant_table_end - 4257U))
#define invoke_handlers \
    ((innate_handler far *)((&master_variant_table_end - 4257U) + 5841U))

extern int write_message_line(char far *message);
extern void far *find_record_by_kind();
extern struct innate_effect far *find_record_by_tag(void far *records,
                                                       int tag);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern struct innate_item far *select_menu_list_record(char far *prompt,
                                                        int silent);
extern int play_sound_effect(int sound);
extern int pace_after_effects();

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define innate_confused ((char near *)&nd007 + 1027)
#define innate_none_available ((char near *)&nd007 + 1051)
#define innate_prompt ((char near *)&nd007 + 1069)
#define innate_none_selected ((char near *)&nd007 + 1083)
#define innate_not_enough_mana ((char near *)&nd007 + 1099)
#define innate_missing_handler ((char near *)&nd007 + 1115)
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
int invoke_innate_action(struct innate_actor far *actor)
{
    struct innate_item far *item;
    struct innate_item far * far *slot;
    struct innate_effect far *effect;
    register int index;

    if (actor == current_actor && (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        return 0;
    }
    if (find_record_by_kind(actor->effects, 0x89) != 0) {
        write_message_line(innate_confused);
        return 0;
    }
    if (actor->hands == 0)
        return 0;

    clear_screen_entries();
    slot = actor->hands->slots;
    for (index = 0; index < 16; ++index) {
        item = *slot;
        while (item != 0) {
            if (find_record_by_tag(item->effects, 0x417) != 0)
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

    effect = find_record_by_tag(item->effects, 0x417);
    while (effect != 0) {
        index = effect->kind & 0x7fff;
        write_message_line(master_variants[index].name);
        if (actor->stats->mana < master_variants[index].mana_cost) {
            write_message_line(innate_not_enough_mana);
            goto done;
        }
        play_sound_effect(8);
        if (effect->handler != 0)
            invoke_handlers[effect->handler](actor, effect);
        else
            write_message_line(innate_missing_handler);
        if ((actor->state_flags & 0x80) != 0)
            return 1;
        actor->stats->mana -= master_variants[index].mana_cost;
        effect = find_record_by_tag(effect->next, 0x417);
    }

done:
    actor->stored_moves += pace_after_effects(actor) / 2 + 1;
    return 1;
}

#undef menu_list_count
#undef action_blocked_message
#undef master_variants
