#include "gstate.h"
/* Item-factory helpers recovered from MAJIK.EXE (factory block 0x0_D010).
   The "actor" records this module builds are item records; their effect
   chains carry the enchantments, properties and bonuses. */

/* Pool record view in prepare_record field order (recomp/NAMING.md):
   kind +0x08, handler +0x0a, flags +0x0c, tag +0x0e, strength +0x10,
   magnitude +0x12. */
struct actor_value_node {
    struct actor_value_node far *next;
    struct actor_value_node far *previous;
    int kind;
    int handler;
    int flags;
    int tag;
    int strength;
    int magnitude;
};

/* Item record under construction (recomp/NAMING.md item family). */
struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    unsigned int level;         /* +0x08: the clamped level the factory fills */
    unsigned char quality;      /* +0x0a: grade/10 + 2 plus a level roll */
    unsigned char appearance;   /* +0x0b: copied from the descriptor */
    unsigned char grade;        /* +0x0c: copied from the descriptor */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f: variant within the kind's descriptor table */
    unsigned int flags;         /* +0x10: 1 next fastened on, 8 flag-eight,
                                   0x10 in-pile, 0x100/0x200 bonus families */
    unsigned char kind;         /* +0x12: kind within the class table */
    unsigned char item_class;   /* +0x13: which class table */
    struct actor_value_node far *effects;       /* +0x14: the item's effect chain */
};

/* 33-byte variant descriptor (catalog 7). */
struct actor_definition {
    char far *name;             /* +0x00: display name */
    int dice_count;             /* +0x04 */
    int dice_faces;             /* +0x06 */
    int dice_base;              /* +0x08: armour/bonus dice */
    char undecoded[8];          /* +0x0a */
    unsigned char rank;         /* +0x12: lowest level the variant appears at */
    unsigned char grade;        /* +0x13 */
    unsigned char appearance;   /* +0x14 */
    unsigned int far *enchantments;     /* +0x15: paired enchantment indices, zero-ended */
    unsigned int far *properties;       /* +0x19: property-index groups, zero-ended */
    unsigned int categories;    /* +0x1d: 0x400 may be blessed */
    unsigned int flags;         /* +0x1f: 0x200 armour dice, 0x400 withholds
                                   flag-eight, 0x800 quantity dice */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct actor_variant_group {
    unsigned char glyph;        /* +0x00: a zero glyph byte ends the kind table */
    char name[4];               /* +0x01: far pointer to the kind's name */
    struct actor_definition far *descriptors;   /* +0x05 */
    int rank_flags;             /* +0x09: passed as the descriptor-count bound */
};

/* Ten-byte property entry (catalog 7, table at 0x4_1156): a template for
   the effect record a property attaches. */
struct generation_template {
    unsigned int kind;          /* +0x00: top bit 0x8000 = magnitude is the item's
                                   level and the low bits index the master table */
    unsigned int into_handler;  /* +0x02 */
    int into_tag;               /* +0x04 */
    int magnitude;              /* +0x06 */
    unsigned int chain;         /* +0x08: next property in the chain, or zero */
};

#ifdef QMAJIK_NATIVE_DATA_C0D
#define actor_category_groups ((struct actor_variant_group far * near *)((unsigned char near *)&nd003 + 16775))
#define generation_templates (*(struct generation_template near (*)[1])((unsigned char near *)&nd003 + 1654))
#else
struct actor_variant_group far *actor_category_groups[1];
struct generation_template generation_templates[1];
#endif

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* Attach one effect record to the item's chain, filling the header in
   prepare_record order (kind/strength/magnitude/tag/handler). */
void add_actor_record(struct actor_record far *item, int kind,
                      int strength, int magnitude, int tag,
                      int handler)
{
    struct actor_value_node far *record;

    record = allocate_common_node();
    record->kind = kind;
    record->magnitude = magnitude;
    record->tag = tag;
    record->handler = handler;
    record->strength = strength;
    record->flags = 0;
    record->next = item->effects;
    record->previous = 0;
    if (record->next != 0)
        record->next->previous = record;
    item->effects = record;
}

/* Kept because the original binary carries it; always returns zero. */
int unused_actor_generation_helper(int unused)
{
    return 0;
}

/* Count the leading descriptors whose rank is within the level, bounded
   by the kind entry's own limit. */
int count_actor_definitions(struct actor_definition far *descriptors,
                            int level, int maximum)
{
    int count;

    for (count = 0;
         descriptors->rank <= level && count < maximum;
         ++count)
        ++descriptors;
    return count;
}

/* Count the index pairs in the descriptor's zero-ended enchantment list. */
int count_equipment_choices(struct actor_definition far *descriptor,
                            int unused_level)
{
    int far *value;
    int count;

    if (descriptor->enchantments == 0)
        return 0;
    value = descriptor->enchantments;
    count = 0;
    while (*value != 0) {
        ++value;
        ++count;
        if (*value == 0)
            ++value;
    }
    return count;
}

/* Count the kind entries in a class table (a zero glyph byte ends it). */
int actor_variant_count(int category)
{
    int count;
    struct actor_variant_group far *entry;

    entry = actor_category_groups[category];
    count = 0;
    while (entry->glyph != 0) {
        ++entry;
        ++count;
    }
    return count;
}

/* Count the property groups whose first property's magnitude is within
   the level; each group is a zero-ended run of property indices. */
int count_record_lists(struct actor_definition far *descriptor,
                       int maximum_level)
{
    int far *value;
    struct generation_template far *property;
    int count;

    if (descriptor->properties == 0)
        return 0;
    value = descriptor->properties;
    if (*value == 0)
        return 0;
    count = 0;
    while (*value != 0) {
        property = generation_templates + *value;
        if (property->magnitude > maximum_level)
            break;
        ++count;
        while (*value != 0)
            ++value;
        ++value;
    }
    return count;
}

/* Return the word offset of the wanted property group within the
   descriptor's property list. */
int choose_record_list(struct actor_definition far *descriptor,
                       int wanted_group)
{
    int far *value;
    int offset;
    int group;

    if (descriptor->properties != 0) {
        value = descriptor->properties;
        if (*value != 0) {
            offset = 0;
            group = 1;
            while (*value != 0) {
                if (group == wanted_group)
                    return offset;
                while (*value != 0) {
                    ++offset;
                    ++value;
                }
                ++offset;
                ++group;
                ++value;
            }
        }
    }
    return 0;
}

#endif

/* Randomized item stocking and pile construction from MAJIK.EXE. */

struct population_record;
struct actor_record;

/* Item record view (same layout as actor_record above). */
struct population_actor {
    struct population_actor far *next;
    struct population_actor far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: 0x10 marks a pile member */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct population_record far *effects;      /* +0x14 */
};

/* 33-byte variant descriptor; only the flag word is read. */
struct population_definition {
    char name_dice_and_pointers[0x1f];
    unsigned int flags;         /* +0x1f: 0x8000 lets the item anchor a pile */
};

/* Eleven-byte kind entry from a class table. */
struct population_group {
    unsigned char glyph;
    char name[4];
    struct population_definition far *descriptors;      /* +0x05 */
    int rank_flags;             /* +0x09 */
};

struct population_record {
    char bytes[1];
};

#ifdef QMAJIK_NATIVE_DATA_C0D
#define population_groups ((struct population_group far * near *)((unsigned char near *)&nd003 + 16775))
#else
struct population_group far *population_groups[1];
#endif
#define current_generation_level \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))

extern int actor_variant_count(int category);
extern struct actor_record far *create_generated_actor(
    int item_class, int kind, int variant_index, int level,
    int enchantment_index, int property_group);

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* Stock the level with items: up to level*8+10 spawns (never more than
   forty; catalog 18) of classes weighted by dungeon depth (band odds
   75/51 within 15/30/50/75 rising at depths 5/15/30), item level
   d8 + level*3/5 - 4.  Common items may carry a conceal effect
   (kind 0x55, tag 0x413, glyph 0xfa or rarely 0xdb); pile-anchoring
   descriptors (flag 0x8000) start a pile of d4 + level/5 - 1 buried
   (flag 0x10) followers fastened behind the anchor. */
int populate_generated_actors(int level)
{
    int attempts;
    int kind;
    int pile_remaining;
    int threshold;
    struct population_actor far *current;
    struct population_actor far *anchor;
    struct population_definition far *descriptor;
    struct population_group far *kind_entry;
    unsigned long record;
    register int item_class;
    register int value;

    anchor = 0;
    pile_remaining = 0;

    if (current_generation_level < 5)
        threshold = 15;
    else if (current_generation_level < 15)
        threshold = 30;
    else if (current_generation_level < 30)
        threshold = 50;
    else
        threshold = 75;

    for (attempts = 0; attempts < level * 8 + 10; ++attempts) {
        if (attempts > 40)
            return 0;

        if (random_below(100) < threshold) {
            if (random_below(100) < 75)
                item_class = 1;
            else if (random_below(100) < 51)
                item_class = 2;
            else
                item_class = 3;
        } else {
            value = random_below(6) + 2;
            if (value == 3)
                item_class = 1;
            else
                item_class = value;
        }

        kind = random_below(actor_variant_count(item_class)) - 1;
        if (current_generation_level < 6 &&
            random_below(50) < 3) {
            item_class = 4;
            kind = 13;
        } else if (current_generation_level < 6 &&
                   random_below(50) < 3) {
            item_class = 1;
            kind = 18;
        }

        current = create_generated_actor(
            item_class, kind, -1,
            random_below(8) + (level * 3) / 5 - 4,
            -1, -1);

        if (current == 0) {
            --attempts;
            goto next_attempt;
        }

        if (anchor == 0)
            goto first_actor;

        kind_entry = population_groups[current->item_class] + current->kind;
        descriptor = kind_entry->descriptors + current->variant;
        if (current->appearance >= anchor->appearance)
            goto place_actor;
        if ((descriptor->flags & 0x8000) != 0)
            goto place_actor;
        if (item_class == 8)
            goto place_actor;

        /* bury the item in the anchor's pile */
        --pile_remaining;
        current->row = anchor->row;
        current->column = anchor->column;
        current->previous = anchor;
        current->next = anchor->next;
        current->flags |= 0x10;
        if (current->next != 0)
            current->next->previous = current;
        anchor->next = current;
        if (pile_remaining != 0)
            goto check_leader;
        anchor = 0;
        goto next_attempt;

first_actor:
        if (random_below(100) < current_generation_level) {
            if (random_below(20) < 11)
                value = 0xfa;
            else
                value = 0xdb;
            record = create_word_record(0x55, 0, value, 0x413, 0);
            insert_node_after(current->effects, record);
        }

place_actor:
        place_map_object(0, 0, current);

check_leader:
        if (anchor == 0) {
            kind_entry = population_groups[current->item_class] + current->kind;
            descriptor = kind_entry->descriptors + current->variant;
            if ((descriptor->flags & 0x8000) != 0) {
                pile_remaining = random_below(4) + level / 5 - 1;
                if (pile_remaining != 0)
                    anchor = current;
            }
        }

next_attempt:
        ;
    }
    return 0;
}
/* Random hoard drop recovered from MAJIK.EXE. */

extern int random_below(int limit);
extern int actor_variant_count(int kind);
/* Drop `count` random items (a count above eight collapses to one) of
   classes 0..4 or 7 at the square, all at the given item level. */
int create_random_records(int level, int count, int row, int column)
{
    int kind;
    void far *item;
    register int item_class;
    register int index;

    if (count > 8)
        count = 1;

    for (index = 0; index < count; index++) {
        do {
            item_class = random_below(8) - 1;
        } while (item_class > 4 && item_class != 7);

        kind = random_below(actor_variant_count(item_class)) - 1;
        item = create_generated_actor(item_class, kind, -1, level, -1, -1);
        if (item == 0)
            index--;
        else
            place_map_object(row, column, item);
    }
    return 0;
}

#endif

/* Item manufacture recovered from MAJIK.EXE. */



/* Master variant table entry (stride 33, table at 0x4_CA50). */
struct generation_definition {
    char undecoded_a[2];
    unsigned char generation_level;     /* +0x02: level band the entry belongs to */
    char undecoded_b[8];
    int strength;               /* +0x0b: copied into the record's strength word */
    int handler;                /* +0x0d: the variant's handler number */
    char undecoded_c[18];
};


/* Sixteen-byte enchantment entry (catalog 7, factory data +0x0a). */
struct item_definition {
    int magnitude;              /* +0x00: stored as the effect's magnitude */
    char undecoded[6];
    int dice_count;             /* +0x08 */
    int dice_faces;             /* +0x0a */
    int dice_base;              /* +0x0c: the quality bonus dice */
    char undecoded_tail[2];
};


/* Effect record view; only the magnitude is touched (curse inversion). */
struct actor_effect {
    char record_head[0x12];
    unsigned int magnitude;     /* +0x12 */
};

/* Effect record view; bit 1 of the flag word chains properties onward. */
struct generation_record {
    struct generation_record far *next;
    struct generation_record far *previous;
    char kind_and_handler[4];   /* +0x08 kind, +0x0a handler */
    unsigned int flags;         /* +0x0c */
};

extern unsigned char type_data_tail;
#define generation_definitions \
    ((struct generation_definition far *)(&type_data_tail - 4257U))
#ifdef QMAJIK_NATIVE_DATA_C0D
#define generation_item_definitions (*(struct item_definition near (*)[1])((unsigned char near *)&nd003 + 10))
#else
struct item_definition generation_item_definitions[1];
#endif

extern int actor_variant_count(int item_class);
extern int count_actor_definitions(struct actor_definition far *descriptors,
                                   int level, int count);
extern int count_equipment_choices(struct actor_definition far *descriptor,
                                   int level);
extern int count_record_lists(struct actor_definition far *descriptor,
                              int level);
extern int choose_record_list(struct actor_definition far *descriptor,
                              int choice);
extern void add_actor_record(struct actor_record far *item, int kind,
                             int strength, int magnitude, int tag,
                             int handler);
extern int attach_generation_record(struct generation_record far * far *records,
                                    struct generation_record far *record,
                                    unsigned int mode);

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* Manufacture one item: clamp the level to 1..30, pick the kind and a
   descriptor within rank, then fill the record from the descriptor -
   quality (grade/10 + 2 plus a level roll), armour dice (flag 0x200)
   as a kind/tag-0x40a effect, an enchantment pair (kind-4 effect plus
   quality dice), quantity dice (flag 0x800) as a kind-10 effect, and
   flag-eight unless withheld (flag 0x400).  Weapon-like classes may
   then gain a power bonus (flag 0x200 again, kind 0x9b, tag 0x40a) or,
   when the categories word allows blessing (0x400), to-hit and damage
   bonuses (kinds 0x99/0x9a, tags 0x408/0x409), and finally a property
   group whose templates attach chained effect records; a kind-0x80
   inversion mark turns the bonuses negative (cursed). */
struct actor_record far *create_generated_actor(
    int item_class, int kind, int variant_index, int level,
    int enchantment_index, int property_group)
{
    struct actor_definition far *descriptor;
    struct actor_definition far *descriptors;
    struct actor_record far *current;
    struct actor_record far *root;
    struct item_definition far *enchantment;
    struct generation_template far *property;
    struct actor_effect far *effect;
    struct actor_variant_group far *kind_table;
    unsigned int far *choice;
    unsigned int far *list;
    int flagged;
    int parameter;
    register int value;
    register int actor_level;

    actor_level = level;
    actor_level = actor_level > 30 ? 30 : actor_level;
    actor_level = actor_level < 1 ? 1 : actor_level;

    kind_table = actor_category_groups[item_class];
    if (kind == -1)
        kind = random_below(actor_variant_count(item_class)) - 1;

    descriptors = kind_table[kind].descriptors;
    if (variant_index < 0) {
        parameter = kind_table[kind].rank_flags;
        value = count_actor_definitions(descriptors, actor_level,
                                        parameter);
        if (value < 1)
            return 0;
        variant_index = random_below(value) - 1;
    }

    descriptor = descriptors + variant_index;
    root = 0;

    while (descriptor != 0) {
        current = allocate_record_24();
        if (root == 0) {
            root = current;
        } else {
            root->flags |= 1;
            current->previous = root;
            current->next = root->next;
            if (current->next != 0) {
                current->flags |= 1;
                current->next->previous = current;
            }
            root->next = current;
        }

        current->level = actor_level;
        current->appearance = descriptor->appearance;
        current->grade = descriptor->grade;
        current->variant = (unsigned char)variant_index;
        current->item_class = (unsigned char)item_class;
        current->kind = (unsigned char)kind;

        if ((descriptor->flags & 0x200) != 0) {
            flagged = add_random_rolls(descriptor->dice_base,
                                       descriptor->dice_count,
                                       descriptor->dice_faces);
            add_actor_record(current, 0x40a, 0, flagged, 0x40a, 0);
        }

        if (enchantment_index < 0) {
            value = count_equipment_choices(descriptor, actor_level);
            enchantment_index = value != 0
                ? (random_below(value) - 1) * 2
                : 0;
        }

        if (descriptor->grade != 0)
            current->quality = descriptor->grade / 10 + 2;
        else
            current->quality = 10;
        current->quality += random_below(current->level);

        if (descriptor->enchantments != 0) {
            choice = descriptor->enchantments;
            choice = choice + enchantment_index;
            enchantment = generation_item_definitions + *choice;
            current->quality += add_random_rolls(enchantment->dice_base,
                                                 enchantment->dice_count,
                                                 enchantment->dice_faces);
            add_actor_record(current, 4, 0, enchantment->magnitude, 0, 0);
        }

        if ((descriptor->flags & 0x800) != 0) {
            flagged = add_random_rolls(0,
                                       descriptor->flags & 0xff,
                                       4);
            add_actor_record(current, 10, 0, flagged, 0, 0);
        }

        if ((descriptor->flags & 0x400) == 0)
            current->flags |= 8;

        if (item_class < 4 || item_class > 6) {
            if ((descriptor->flags & 0x200) != 0 &&
                random_below(20) < 14) {
                current->flags |= 0x200;
                if (actor_level < 3)
                    value = 0;
                else
                    value = random_below(actor_level / 4);
                add_actor_record(current, 0x9b, 0, value, 0x40a, 0);
                if (random_below(20) < 11)
                    break;
            }

            if ((descriptor->categories & 0x400) != 0 &&
                random_below(20) < 14) {
                current->flags |= 0x100;
                if (actor_level < 3)
                    value = 0;
                else
                    value = (random_below(3) + actor_level / 3) * 2;
                add_actor_record(current, 0x99, 0, value, 0x408, 0);

                if (actor_level < 3)
                    value = 0;
                else
                    value = random_below(actor_level / 3);
                add_actor_record(current, 0x9a, 0, value, 0x409, 0);
                if (random_below(20) < 11)
                    break;
            }

            if (property_group < 0) {
                value = count_record_lists(descriptor, actor_level);
                if (value == 0)
                    break;
                value = random_below(value);
                property_group = choose_record_list(descriptor, value);
            }

            list = descriptor->properties;
            list = list + property_group;
            while (*list != 0) {
                property = generation_templates + *list;
                while (property != 0) {
                    flagged = property->kind & 0x8000;
                    effect = (struct actor_effect far *)create_word_record(
                        property->kind,
                        flagged ? generation_definitions[
                            property->kind & 0x7fff].strength : 0,
                        flagged ? actor_level : property->magnitude,
                        property->into_tag,
                        property->into_handler);
                    if (property->chain != 0) {
                        attach_generation_record(
                            (struct generation_record far * far *)&current->effects,
                            (struct generation_record far *)effect, 1);
                        property = generation_templates + property->chain;
                    } else {
                        attach_generation_record(
                            (struct generation_record far * far *)&current->effects,
                            (struct generation_record far *)effect, 0);
                        property = 0;
                    }
                }
                ++list;
            }
        }

        descriptor = 0;
    }

    /* a kind-0x80 inversion mark makes the attached bonuses negative */
    if ((current->flags & 0x200) != 0) {
        if (find_record_by_key_8(current->effects, 0x80) == 0)
            goto finished;
        effect = find_record_by_key_8(current->effects, 0x9b);
    } else {
        if ((current->flags & 0x100) == 0)
            goto finished;
        if (find_record_by_key_8(current->effects, 0x80) == 0)
            goto finished;
        effect = find_record_by_key_8(current->effects, 0x99);
        if (effect != 0)
            effect->magnitude *= -1;
        effect = find_record_by_key_8(current->effects, 0x9a);
    }
    if (effect != 0)
        effect->magnitude *= -1;

finished:
    return root;
}

#endif

/* Item record view for the spellbook builder. */
struct generated_actor {
    struct generated_actor far *next;
    struct generated_actor far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    void far *effects;          /* +0x14 */
};

extern int divine_spells[];
extern int arcane_spells[];
#define generation_list_one ((int far *)divine_spells)
#define generation_list_two ((int far *)arcane_spells)

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* Append a record to the tail of the item's effect chain; mode bit 1
   marks the record as chained to the one that follows. */
int attach_generation_record(struct generation_record far * far *head,
                             struct generation_record far *record,
                             unsigned int flags)
{
    struct generation_record far *cursor;

    cursor = *head;
    record->flags |= flags;
    if (cursor != 0) {
        while (cursor->next != 0)
            cursor = cursor->next;
        record->previous = cursor;
        cursor->next = record;
    } else {
        *head = record;
    }
    return 0;
}

#endif

/* Eleven-byte kind entry; the win check compares entries by address only. */
struct item_variant {
    char bytes[11];
};

/* Item record view: descriptor coordinates plus the fastening flag. */
struct chained_record {
    struct chained_record far *next;
    char previous_and_level[6]; /* +0x04 previous link, +0x08 level */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bit 1 fastens the next item on */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
};

#ifdef QMAJIK_NATIVE_DATA_C0D
#define variant_groups ((struct item_variant far * near *)((unsigned char near *)&nd003 + 16775))
#define first_chain_variant (*(struct item_variant near *)((unsigned char near *)&nd003 + 15917))
#define following_chain_variant (*(struct item_variant near *)((unsigned char near *)&nd003 + 16720))
#else
struct item_variant far *variant_groups[1];
struct item_variant first_chain_variant;
struct item_variant following_chain_variant;
#endif

#ifdef QMAJIK_NATIVE_DATA_C0D
#define chain_complete_message_one ((char far *)((char near *)&nd003 + 20985))
#define chain_complete_message_two ((char far *)((char near *)&nd003 + 21018))
#define chain_complete_message_three ((char far *)((char near *)&nd003 + 21038))
#else
char chain_complete_message_one[] = "you have collected all the gems!";
char chain_complete_message_two[] = "you are a winner!!!";
char chain_complete_message_three[] = "please retire this character";
#endif

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* The win condition: the item must be the first special kind at variant
   seven, with exactly thirteen items of the second special kind (again
   variant seven) fastened behind it; success prints the three victory
   messages.  The caller's actor far pointer arrives as two unused words. */
int inspect_thirteen_link_chain(int unused_actor_offset,
                                int unused_actor_segment,
                                struct chained_record far *record)
{
    struct chained_record far *cursor;
    register int gems;

    gems = 0;
    if (variant_groups[record->item_class] + record->kind !=
            &first_chain_variant ||
        record->variant != 7)
        goto invalid_chain;

    if ((record->flags & 1) != 0)
        cursor = record->next;
    else
        goto clear_cursor;
    goto test_cursor;

scan_cursor:
    if (variant_groups[cursor->item_class] + cursor->kind !=
            &following_chain_variant ||
        cursor->variant != 7)
        goto invalid_chain;

    gems++;
    if (gems != 13)
        goto advance_cursor;
    write_message_line(chain_complete_message_one);
    write_message_line(chain_complete_message_two);
    write_message_line(chain_complete_message_three);

invalid_chain:
    return 0;

advance_cursor:
    if ((cursor->flags & 1) == 0)
        goto clear_cursor;
    cursor = cursor->next;
    goto test_cursor;

clear_cursor:
    cursor = 0;

test_cursor:
    if (cursor != 0)
        goto scan_cursor;
    goto invalid_chain;
}

#endif

#ifndef QMAJIK_PARTYALL_HEAD_ONLY

/* Build the starting spell library: a stack of nine class-1 kind-11
   items chained together, each named through a kind-0x94 override
   (7 or 8 titles the anchor by the flag bits - 1 divine, 2 arcane -
   and 0..7 title the rest), then for each requested level fill the
   books with spells from the divine/arcane lists at even odds, each as
   a master-table property record (kind | 0x8000, strength and handler
   from the master entry, tag 0x464, magnitude = the level count). */
struct generated_actor far *generate_layered_party(unsigned int flags,
                                                    int levels)
{
    struct generated_actor far *root;
    struct generated_actor far *current;
    unsigned long record;
    register int index;
    register int level;

    root = create_generated_actor(1, 11, 0, 1, -1, -1);
    root->flags |= 1;
    root->flags |= flags << 6;
    record = create_word_record(0x94, 0,
                                (flags & 1) != 0 ? 7 : 8,
                                0, 0);
    attach_generation_record(&root->effects, record, 0);

    for (level = 8; level > 0; --level) {
        current = create_generated_actor(1, 11, 3, 1, -1, -1);
        record = create_word_record(0x94, 0, level - 1, 0, 0);
        attach_generation_record(&current->effects, record, 0);

        current->next = root->next;
        root->next = current;
        if (current->next != 0) {
            current->flags |= 1;
            current->next->previous = current;
        }
    }

    current = root->next;
    if (levels > 7)
        levels = 7;

    for (level = 0; level < levels; ++level) {
        if ((flags & 1) != 0) {
            index = 0;
            while ((unsigned int)generation_definitions[
                       generation_list_one[index]].generation_level !=
                   (unsigned int)level + 1)
                ++index;

            goto check_one_definition;
one_definition:
                if (random_below(100) > 50) {
                    record = create_word_record(
                        generation_list_one[index] | 0x8000,
                        generation_definitions[
                            generation_list_one[index]].strength,
                        levels, 0x464,
                        generation_definitions[
                            generation_list_one[index]].handler);
                    attach_generation_record(
                        (struct generation_record far * far *)&current->effects,
                        (struct generation_record far *)record, 0);
                }
                ++index;
                if (generation_list_one[index] == 0xff)
                    goto one_done;
check_one_definition:
            if ((unsigned int)generation_definitions[
                    generation_list_one[index]].generation_level ==
                (unsigned int)level + 1)
                goto one_definition;
one_done:
            ;
        }

        if ((flags & 2) != 0) {
            index = 0;
            while ((unsigned int)generation_definitions[
                       generation_list_two[index]].generation_level !=
                   (unsigned int)level + 1)
                ++index;

            goto check_two_definition;
two_definition:
                if (random_below(100) > 50) {
                    record = create_word_record(
                        generation_list_two[index] | 0x8000,
                        generation_definitions[
                            generation_list_two[index]].strength,
                        levels, 0x464,
                        generation_definitions[
                            generation_list_two[index]].handler);
                    attach_generation_record(
                        (struct generation_record far * far *)&current->effects,
                        (struct generation_record far *)record, 0);
                }
                ++index;
                if (generation_list_two[index] == 0xff)
                    goto two_done;
check_two_definition:
            if ((unsigned int)generation_definitions[
                    generation_list_two[index]].generation_level ==
                (unsigned int)level + 1)
                goto two_definition;
two_done:
            ;
        }
        current = current->next;
    }
    return root;
}

#endif


#undef generation_list_two
#undef generation_list_one
#undef generation_definitions
#undef current_generation_level
