/* Creature equipment and innate effects recovered from MAJIK.EXE. */

/* Item-record view (recomp/NAMING.md): the descriptor coordinates class
   (+0x13), kind (+0x12), and variant (+0x0f) locate its descriptor. */
struct generated_item {
    void far *next;                     /* +0x00 */
    void far *previous;                 /* +0x04 */
    int level;                          /* +0x08: clamped level the factory fills */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f: variant within the kind's table */
    unsigned int flags;                 /* +0x10 */
    unsigned char kind;                 /* +0x12: kind within the class table */
    unsigned char class_index;          /* +0x13: which class table */
};

/* The first two of a creature's sixteen equipment-slot pointers. */
struct creature_inventory {
    struct generated_item far *primary; /* slot 0: the wielded item */
    struct generated_item far *secondary; /* slot 1: mirrored for a both-hands item */
};

/* Partial creature-record view (recomp/NAMING.md). */
struct creature_record {
    struct creature_record far *next;   /* +0x00 */
    struct creature_record far *previous; /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    void far *leader;                   /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    struct creature_inventory far *equipment_slots; /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
};

/* Fifty-byte creature template (catalog section 5); only the traits
   word at +0x2e is read here. */
struct creature_definition {
    char far *name;                     /* +0x00: name list */
    void far *form_names;               /* +0x04: per-form name-index table */
    int hit_dice_count;                 /* +0x08 */
    int hit_dice_faces;                 /* +0x0a */
    int hit_dice_base;                  /* +0x0c */
    long experience;                    /* +0x0e */
    unsigned char glyph;                /* +0x12 */
    unsigned char armour;               /* +0x13 */
    unsigned char shield;               /* +0x14 */
    unsigned char base_level;           /* +0x15 */
    unsigned char pace;                 /* +0x16 */
    unsigned char strength;             /* +0x17 */
    unsigned char intelligence;         /* +0x18 */
    unsigned char agility;              /* +0x19 */
    unsigned char wisdom;               /* +0x1a */
    unsigned char constitution;         /* +0x1b */
    unsigned char sixth_stat;           /* +0x1c: sixth stat, identity undetermined */
    unsigned char to_hit;               /* +0x1d */
    unsigned char damage;               /* +0x1e */
    unsigned char armour_base;          /* +0x1f */
    unsigned char stealth_base;         /* +0x20 */
    unsigned char modes;                /* +0x21 */
    int first_grants;                   /* +0x22: grant-table flag words */
    int second_grants;                  /* +0x24 */
    int third_grants;                   /* +0x26 */
    int fourth_grants;                  /* +0x28 */
    int fifth_grants;                   /* +0x2a */
    int sixth_grants;                   /* +0x2c */
    unsigned traits;                    /* +0x2e: 2 = special grant + weapon, 8/0x10 = party of kind 1/2 */
    int flags;                          /* +0x30 */
};

/* Twelve-byte bestiary kind entry (nd004+0x3144). */
struct creature_definition_group {
    struct creature_definition far *definitions; /* +0x00: the kind's templates */
    int template_count;                 /* +0x04 */
    unsigned char undecoded_a[6];       /* +0x06: not yet decoded */
};

/* Thirty-three-byte item variant descriptor (catalog section 7); only
   the categories word at +0x1d is read here. */
struct item_property {
    char far *name;                     /* +0x00: name list [RE] */
    char dice_and_value_fields[0x0e];   /* +0x04: armour dice, value/quantity fields */
    unsigned char rank;                 /* +0x12 */
    unsigned char grade;                /* +0x13 */
    unsigned char appearance;           /* +0x14 */
    void far *enchantments;             /* +0x15: enchantment list, or null */
    void far *properties;               /* +0x19: property rows; zero word ends them */
    unsigned categories;                /* +0x1d: 0x800 = the item fills both hands */
    unsigned int flags;                 /* +0x1f: descriptor flags */
};

/* Eleven-byte item kind entry (catalog section 7). */
struct item_class {
    unsigned char undecoded_a[5];       /* +0x00: not yet decoded */
    struct item_property far *variants; /* +0x05: the kind's variant descriptors */
    unsigned int rank_flags;            /* +0x09 */
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define creature_definition_groups (*(struct creature_definition_group near (*)[1])((unsigned char near *)&nd004 + 12612))
#else
struct creature_definition_group creature_definition_groups[1];
#endif
#ifdef QMAJIK_NATIVE_DATA_C0D_EXTERNAL
#define item_class_groups ((struct item_class far * far *)((unsigned char far *)&nd003a + 16765))
#else
extern struct item_class far *item_class_groups[];
#endif
extern int random_below(int upper);
extern void far *create_generated_actor();
extern int insert_inventory_chain();
extern void far *generate_layered_party(int kind, int amount);
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void add_creature_definition_effect(
    struct creature_record far *creature, char far *definition, int level);
#endif

/* Six bytes at nd004+13464 - entry 1 of the seventh grant table - used
   as the effect template for trait-2 creatures ("crow feather" in the
   stand-alone fallback). */
#ifdef QMAJIK_NATIVE_DATA_C0F48
#define special_definition ((char near *)&nd004 + 13464)
#else
static char special_definition[] = "crow feather";
#endif

/* Outfits a fresh creature from its template's traits.  Trait bit 2
   attaches the special grant above and, 11 times in 20, hands it a
   class-2 (or usually class-5) weapon-slot item.  Otherwise a coin flip
   arms it the same way, mirroring the item into the off-hand slot when
   its descriptor's category bit 0x800 says it fills both hands.  Item
   class 2 is picked over 5 with chance level/5+1 in 100.  Trait bits 8
   and 0x10 chain a generated party of kind 1 or 2 (level/3+1 strong)
   onto the creature. */
int initialize_creature_extras(struct creature_record far *creature,
                               int level)
{
    struct generated_item far *item;
    struct creature_definition far *definition;
    struct item_property far *descriptor;

    definition = creature_definition_groups[creature->kind_index]
                     .definitions;
    definition += creature->variant;

    if ((definition->traits & 2) != 0) {
        add_creature_definition_effect(creature, special_definition, level);
        if (random_below(20) < 11) {
            if (random_below(100) < level / 5 + 1)
                item = create_generated_actor(2, 8, -1, level, -1, -1);
            else
                item = create_generated_actor(5, 8, -1, level, -1, -1);
            if (item == 0)
                return 0;
            creature->equipment_slots->primary = item;
            return 0;
        }
    }

    if (random_below(100) < 51) {
        if (random_below(100) < level / 5 + 1)
            item = create_generated_actor(2, -1, -1, level, -1, -1);
        else
            item = create_generated_actor(5, -1, -1, level, -1, -1);
        if (item != 0) {
            descriptor = item_class_groups[item->class_index][item->kind]
                             .variants;
            descriptor = descriptor + item->variant;
            creature->equipment_slots->primary = item;
            if ((descriptor->categories & 0x800) != 0)
                creature->equipment_slots->secondary = item;
        }
    }

    if ((definition->traits & 8) != 0) {
        item = generate_layered_party(1, level / 3 + 1);
        insert_inventory_chain(creature, item);
        creature->level = (unsigned char)level;
    }
    if ((definition->traits & 0x10) != 0) {
        item = generate_layered_party(2, level / 3 + 1);
        insert_inventory_chain(creature, item);
        creature->level = (unsigned char)level;
    }
    return 0;
}
