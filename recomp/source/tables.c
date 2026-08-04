/* Definition-table entry counts recovered from MAJIK.EXE. */
#ifndef QMAJIK_OMIT_TEXT_COUNT
/* Eleven-byte class-table kind entry (catalog 7, tables at 0x44C67);
   a zero lead byte ends the table. */
struct text_entry {
    char first;
    char rest[10];
};

struct text_entry far *class_tables[1];

/* Count the kind entries of one class table (image 0xE2AB; the
   factory's count_table_entries). */
int count_kind_entries(int group)
{
    int count;
    struct text_entry far *entry;

    entry = class_tables[group];
    count = 0;
    while (entry->first != 0) {
        ++entry;
        ++count;
    }
    return count;
}
#endif

#ifndef QMAJIK_OMIT_LINK_COUNT
/* Item-record view (recomp/NAMING.md, item family); the flag word's
   low bit chains a record to the one after it (same pile). */
struct flagged_link {
    struct flagged_link far *next;     /* +0x00 chain link */
    struct flagged_link far *previous; /* +0x04 backward link */
    unsigned int level;                /* +0x08 clamped item level */
    unsigned char quality;             /* +0x0a quality (0 = plain) */
    unsigned char appearance;          /* +0x0b copied from the descriptor */
    unsigned char grade;               /* +0x0c copied from the descriptor */
    unsigned char row;                 /* +0x0d the square it lies on */
    unsigned char column;              /* +0x0e */
    unsigned char variant;             /* +0x0f variant within the kind's table */
    unsigned flags;                    /* +0x10 item flag word */
};

/* Count the piles on an item chain: records whose flag word has the
   low bit set belong to the pile started by the record before them. */
int count_link_groups(struct flagged_link far *record)
{
    int count;

    count = 0;
    while (record != 0) {
        ++count;
        while (record != 0 && (record->flags & 1) != 0)
            record = record->next;
        if (record != 0)
            record = record->next;
    }
    return count;
}
#endif

#ifndef QMAJIK_OMIT_LEVEL_COUNTS
/* Fifty-byte creature template (catalog 5, entries behind the kind
   pointers at 0x48E94); the level byte at +0x15 gates stocking. */
struct level_item {
    char before_numbers[4];      /* +0x00 no reader recovered here */
    int numbers;                 /* +0x04 template numbers word */
    char after_numbers[2];       /* +0x06 no reader recovered here */
    int hit_count;               /* +0x08 hit dice count */
    int hit_faces;               /* +0x0a hit dice faces */
    int hit_base;                /* +0x0c hit dice base */
    long experience;             /* +0x0e experience award */
    unsigned char glyph;         /* +0x12 display code */
    unsigned char armour;        /* +0x13 armour byte */
    unsigned char shield;        /* +0x14 shield byte */
    unsigned char level;         /* +0x15 level the count gates on */
    unsigned char pace;          /* +0x16 pace byte */
    unsigned char stats[9];      /* +0x17 the nine template stats (odd order) */
    unsigned char stealth_base;  /* +0x20 stealth byte */
    unsigned char modes;         /* +0x21 second-flags template byte */
    char grants[12];             /* +0x22 grant-table words */
    unsigned int traits;         /* +0x2e trait bits (1 levelled, 4 equipped) */
    unsigned int flags;          /* +0x30 flag word (extras/rank masks) */
};

/* Twelve-byte creature-kind descriptor (catalog 7, table at 0x48E94):
   the kind's variant templates and how many there are. */
struct level_group {
    struct level_item far *templates;  /* +0x00 the kind's templates */
    int count;                         /* +0x04 how many templates */
    char detail[6];                    /* +0x06 no reader recovered here */
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define creature_kind_table (*(struct level_group near (*)[1])((unsigned char near *)&nd004 + 12612))
#else
struct level_group creature_kind_table[1];
#endif

/* Count a kind's leading templates whose level passes the gate. */
int count_templates_within_level(int group, int level)
{
    int count;
    struct level_item far *item;

    count = 0;
    item = creature_kind_table[group].templates;
    while (item->level <= level && count < creature_kind_table[group].count) {
        ++item;
        ++count;
    }
    return count;
}

/* A record carrying a zero-terminated descriptor-id list at +0x04. */
struct id_container {
    char before_ids[4];   /* +0x00 no reader recovered here */
    int far *ids;         /* +0x04 descriptor ids; zero ends the list */
};

/* Five-byte short descriptor (catalog 7, table at nd004 base 0x45D50);
   the rank byte comes last. */
struct id_kind {
    char detail[4];       /* +0x00 no reader recovered here */
    unsigned char rank;   /* +0x04 rank the count gates on */
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define short_descriptors (*(struct id_kind near (*)[1])((unsigned char near *)&nd004))
#else
struct id_kind short_descriptors[1];
#endif

/* Count the container's leading descriptor ids whose short-descriptor
   rank passes the gate. */
int count_level_ids(struct id_container far *container, int level)
{
    int count;
    int far *id;

    count = 0;
    id = container->ids;
    if (id == 0)
        return 0;
    while (*id != 0 && short_descriptors[*id].rank <= level) {
        ++id;
        ++count;
    }
    return count;
}
#endif
