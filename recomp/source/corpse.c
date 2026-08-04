/* Corpse-name formatting helper recovered from MAJIK.EXE. */

/* Fifty-byte creature template (catalog section 5); only the name list
   at +0x00 is read here. */
struct name_variant {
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
    int traits;                         /* +0x2e */
    int flags;                          /* +0x30 */
};

/* Twelve-byte bestiary kind entry (nd004+0x3144). */
struct name_group {
    struct name_variant far *variants;  /* +0x00: the kind's templates */
    int template_count;                 /* +0x04 */
    unsigned char undecoded_a[6];       /* +0x06: not yet decoded */
};

/* Pool-record view of the kind-0x8d corpse record destroy_actor leaves:
   the dead creature's kind fills the strength slot and its variant the
   magnitude slot. */
struct corpse_record {
    void far *next;                     /* +0x00 */
    void far *previous;                 /* +0x04 */
    unsigned int kind;                  /* +0x08: 0x8d for a corpse */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    int kind_index;                     /* +0x10: dead creature's kind index */
    int variant;                        /* +0x12: dead creature's variant */
};

/* The bestiary block (nd004): kind entries begin at +0x3144. */
struct corpse_name_tables {
    char bestiary_front[0x3144];        /* message strings and tables before the kind entries */
    struct name_group groups[1];
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define corpse_name_tables (*(struct corpse_name_tables near *)((unsigned char near *)&nd004))
#define corpse_suffix ((char near *)&nd004 + 16858)
#else
struct corpse_name_tables corpse_name_tables;
#define corpse_suffix " corpse"
#endif

extern char far *strcpy(char far *destination, char far *source);
extern char far *strcat(char far *destination, char far *source);

/* Pool-record view of a granted effect (recomp/NAMING.md header). */
struct linked_entry {
    struct linked_entry far *next;      /* +0x00 */
    struct linked_entry far *previous;  /* +0x04 */
    unsigned kind;                      /* +0x08: effect kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: attach flags */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12 */
};

/* Partial creature-record view: the effect chain head and the level. */
struct linked_entry_owner {
    struct linked_entry_owner far *next; /* +0x00 */
    struct linked_entry_owner far *previous; /* +0x04 */
    struct linked_entry far *effects;   /* +0x08: effects prepend here */
    void far *leader;                   /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
};

/* Six-byte effect template: the three words a grant stamps into a new
   effect record (kind, handler, tag). */
struct entry_descriptor {
    unsigned kind;                      /* +0x00: bit 15 = look the rest up in the master table */
    int handler;                        /* +0x02: handler, or 0 to use the master table's */
    int tag;                            /* +0x04: second identifier */
};

/* Thirty-three-byte master variant-table entry (0x4CA50, stride 33);
   only the strength at +0x0b and handler at +0x0d are read here. */
struct kind_property {
    char far *name;                     /* +0x00: name list [RE] */
    unsigned char glyph_and_expiry[7];  /* +0x04: glyph word at +0x04, expiry flags at +0x09 */
    int strength;                       /* +0x0b: master strength */
    int handler;                        /* +0x0d: master handler */
    char expiry_fields[18];             /* +0x0f: on-lying/on-creature/always/expiry data */
};

extern unsigned char master_variant_table_end;
/* The master variant table (0x4CA50), reached through the tail anchor. */
#define kind_properties \
    ((struct kind_property far *) \
         ((unsigned char far *)&master_variant_table_end - 4257U))
/* Strength and handler for the default 0x8092 entry below; the macro
   names are pinned by the fragment manifests. */
#define default_entry_value_10 \
    (*(int far *)(&master_variant_table_end + 572U))
#define default_entry_value_0a \
    (*(int far *)(&master_variant_table_end + 574U))
extern struct linked_entry far *allocate_pool_record(void);
extern int set_record_state();

/* Formats "<template name> corpse" from the kind-0x8d record's stored
   creature coordinates.  The name is built in a stack buffer whose
   address is returned, as the original binary does.  The first two
   arguments are ignored. */
char far *format_corpse_name(int unused_1, int unused_2,
                             struct corpse_record far *record)
{
    char text[40];
    struct name_variant far *variants;
    char far *name;

    variants = corpse_name_tables.groups[record->kind_index].variants;
    name = variants[record->variant].name;
    strcpy(text, name);
    strcat(text, corpse_suffix);
    return text;
}

/* Attaches one granted effect to the creature from a six-byte template:
   kind and tag come from the template, magnitude from the caller.  When
   the kind's top bit is set the low fifteen bits index the master
   variant table, which supplies the strength and (when the template
   leaves it zero) the handler. */
int add_described_entry(struct linked_entry_owner far *owner,
                        struct entry_descriptor far *descriptor,
                        int value)
{
    struct linked_entry far *entry;

    entry = allocate_pool_record();
    entry->kind = descriptor->kind;
    entry->magnitude = value;
    entry->tag = descriptor->tag;
    if (descriptor->handler != 0)
        entry->handler = descriptor->handler;
    else if ((descriptor->kind & 0x8000) != 0)
        entry->handler =
            kind_properties[descriptor->kind & 0x7fff].handler;
    if ((descriptor->kind & 0x8000) != 0)
        entry->strength =
            kind_properties[descriptor->kind & 0x7fff].strength;
    else
        entry->strength = 0;
    entry->flags = 0;
    entry->next = owner->effects;
    entry->previous = 0;
    if (owner->effects != 0)
        entry->next->previous = entry;
    owner->effects = entry;
    return 0;
}

/* Attaches the stock effect kind 0x8092 (master variant 0x92, tag 0x3f3)
   at the creature's own level, then arms the record with mode 1. */
int add_default_entry(struct linked_entry_owner far *owner)
{
    struct linked_entry far *entry;

    entry = allocate_pool_record();
    entry->kind = 0x8092;
    entry->magnitude = owner->level;
    entry->tag = 0x3f3;
    entry->handler = default_entry_value_0a;
    entry->strength = default_entry_value_10;
    entry->flags = 0;
    entry->next = owner->effects;
    entry->previous = 0;
    if (owner->effects != 0)
        entry->next->previous = entry;
    owner->effects = entry;
    set_record_state(owner, 1);
    return 0;
}
