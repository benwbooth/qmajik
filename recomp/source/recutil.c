#include "qconst.h"
/* Health banding, descriptor-table counts, and item-mark sweeps
   recovered from MAJIK.EXE. */

/* Creature stats block (catalog 4); the hit-point pair. */
struct band_detail {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];   /* +0x00 working copies of the six stats */
    unsigned char stats_base[QMAJIK_BASE_STAT_COUNT];  /* +0x06 the six base stats */
    unsigned char seventh_stat;   /* +0x0c to-hit in the combat formulas */
    unsigned char eighth_stat;    /* +0x0d damage in the combat formulas */
    int maximum_hit_points;       /* +0x0e maximum of the hit-point pair */
    int hit_points;               /* +0x10 current hit points */
};

/* Creature-record view (catalog 3); the stats pointer at +0x14. */
struct band_record {
    struct band_record far *next;      /* +0x00 chain link */
    struct band_record far *previous;  /* +0x04 backward link */
    void far *effects;                 /* +0x08 the creature's effect chain */
    void far *leader;                  /* +0x0c band leader, when following one */
    void far *quarry;                  /* +0x10 what it has fixed on */
    struct band_detail far *stats;     /* +0x14 28-byte stats/kind block */
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Split the creature's maximum hit points into five equal bands and
   return which band (0 full .. 4 nearly dead) its current hits sit in. */
int value_band(struct band_record far *record)
{
    int step;
    int band;

    step = record->stats->maximum_hit_points / 5;
    for (band = 0; band < 5; ++band) {
        if (record->stats->hit_points <=
                record->stats->maximum_hit_points - step * band &&
            record->stats->maximum_hit_points - (band + 1) * step <=
                record->stats->hit_points)
            return band;
    }
    return 0;
}
#endif
#endif

/* 33-byte variant descriptor (catalog 7); the enchantment list. */
struct sequence_record {
    char before_armour_dice[4];  /* +0x00 no reader recovered here */
    int armour_count;            /* +0x04 armour dice count */
    int armour_faces;            /* +0x06 armour dice faces */
    int armour_base;             /* +0x08 armour dice base */
    char before_rank[8];         /* +0x0a no reader recovered here */
    unsigned char rank;          /* +0x12 rank gate */
    unsigned char grade;         /* +0x13 copied onto made items */
    unsigned char appearance;    /* +0x14 copied onto made items */
    int far *enchantments;       /* +0x15 enchantment-id list, or null */
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Count the descriptor's enchantment ids (image 0xE259; the factory's
   count_paired_entries): a zero word ends each group, a second zero
   word is skipped. */
int count_value_pairs(struct sequence_record far *record)
{
    int far *list_cursor;
    int count;

    if (record->enchantments == 0)
        return 0;
    list_cursor = record->enchantments;
    count = 0;
    while (*list_cursor != 0) {
        ++list_cursor;
        ++count;
        if (*list_cursor == 0)
            ++list_cursor;
    }
    return count;
}
#endif

/* 33-byte variant descriptor (catalog 7); the property list. */
struct grouped_sequence_record {
    char before_armour_dice[4];  /* +0x00 no reader recovered here */
    int armour_count;            /* +0x04 armour dice count */
    int armour_faces;            /* +0x06 armour dice faces */
    int armour_base;             /* +0x08 armour dice base */
    char before_rank[8];         /* +0x0a no reader recovered here */
    unsigned char rank;          /* +0x12 rank gate */
    unsigned char grade;         /* +0x13 copied onto made items */
    unsigned char appearance;    /* +0x14 copied onto made items */
    void far *enchantments;      /* +0x15 enchantment list, or null */
    int far *properties;         /* +0x19 property-id groups; zero words end them */
};

/* Ten-byte property entry (catalog 7, table at 0x41156). */
struct sequence_kind {
    int kind;          /* +0x00 property kind word */
    int into_handler;  /* +0x02 handler number the property writes */
    int into_tag;      /* +0x04 tag the property writes */
    int rank;          /* +0x06 rank gate; doubles as the property magnitude */
    int chain;         /* +0x08 follow-on property word */
};

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
struct sequence_kind property_table[1];
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Count the descriptor's property groups whose first property passes
   the rank gate (image 0xE2E3; the factory's count_groups_within_rank).
   Groups are zero-word separated runs of property ids. */
int count_rank_groups_within(struct grouped_sequence_record far *record,
                          int maximum_level)
{
    int far *list_cursor;
    struct sequence_kind far *kind;
    int count;

    if (record->properties == 0)
        return 0;
    list_cursor = record->properties;
    if (*list_cursor == 0)
        return 0;
    count = 0;
    while (*list_cursor != 0) {
        kind = (struct sequence_kind far *)property_table + *list_cursor;
        if (kind->rank > maximum_level)
            break;
        ++count;
        while (*list_cursor != 0)
            ++list_cursor;
        ++list_cursor;
    }
    return count;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Word offset of the wanted property group inside the descriptor's
   property list (image 0xE35D; the factory's position_of_group). */
int rank_group_offset(struct grouped_sequence_record far *record,
                          int wanted_group)
{
    int far *list_cursor;
    int offset;
    int group;

    if (record->properties != 0) {
        list_cursor = record->properties;
        if (*list_cursor != 0) {
            offset = 0;
            group = 1;
            while (*list_cursor != 0) {
                if (group == wanted_group)
                    return offset;
                while (*list_cursor != 0) {
                    ++offset;
                    ++list_cursor;
                }
                ++offset;
                ++group;
                ++list_cursor;
            }
        }
    }
    return 0;
}
#endif
#endif

/* Item-record view (recomp/NAMING.md, item family); the flag word. */
struct marked_node {
    struct marked_node far *next;     /* +0x00 chain link */
    struct marked_node far *previous; /* +0x04 backward link */
    unsigned int level;               /* +0x08 clamped item level */
    unsigned char quality;            /* +0x0a quality (0 = plain) */
    unsigned char appearance;         /* +0x0b copied from the descriptor */
    unsigned char grade;              /* +0x0c copied from the descriptor */
    unsigned char row;                /* +0x0d the square it lies on */
    unsigned char column;             /* +0x0e */
    unsigned char variant;            /* +0x0f variant within the kind's table */
    unsigned flags;                   /* +0x10 item flag word */
};

/* Creature-record view (catalog 3); the pack and slot pointers. */
struct node_groups {
    struct node_groups far *next;      /* +0x00 chain link */
    struct node_groups far *previous;  /* +0x04 backward link */
    void far *effects;                 /* +0x08 the creature's effect chain */
    void far *leader;                  /* +0x0c band leader, when following one */
    void far *quarry;                  /* +0x10 what it has fixed on */
    void far *stats;                   /* +0x14 28-byte stats/kind block */
    struct marked_node far *inventory; /* +0x18 pack chain */
    struct marked_node far * far *slots; /* +0x1c sixteen equipment-slot pointers */
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Clear bit 0x4 of the flag word on every item the creature carries:
   the whole pack chain, then each of the sixteen slot chains. */
int clear_node_marks(struct node_groups far *record)
{
    struct marked_node far *node;
    struct marked_node far * far *group;
    int index;

    for (node = record->inventory; node != 0; node = node->next)
        node->flags &= QMAJIK_CLEAR_WORD_BIT_2_MASK;
    if (record->slots != 0) {
        group = record->slots;
        for (index = 0; index < 16; ++index) {
            for (node = *group; node != 0; node = node->next)
                node->flags &= QMAJIK_CLEAR_WORD_BIT_2_MASK;
            ++group;
        }
    }
    return 0;
}
#endif

/* Pool-record header view (catalog 1): the kind word's 0x8000 bit marks
   the record eligible, the strength word doubles as a quality mask. */
struct filter_node {
    struct filter_node far *next;     /* +0x00 chain link */
    struct filter_node far *previous; /* +0x04 backward link */
    unsigned kind;                    /* +0x08 kind word; 0x8000 = eligible */
    int handler;                      /* +0x0a handler-table index (0x4E121) */
    int flags;                        /* +0x0c flags word */
    int tag;                          /* +0x0e second identifier */
    unsigned qualities;               /* +0x10 strength word, read as quality bits */
};

/* Record whose +0x08 pointer heads the chain being filtered. */
struct filter_record {
    struct filter_record far *next;     /* +0x00 chain link */
    struct filter_record far *previous; /* +0x04 backward link */
    struct filter_node far *effects;    /* +0x08 the chain being filtered */
};

/* One slot of the collected table: the record found and a mark word. */
struct filter_result {
    struct filter_node far *node;
    int mark;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define collected_list (*(struct filter_result near (*)[21])((unsigned char near *)&bestiary_data + 13764))
#else
struct filter_result collected_list[21];
#endif

/* Collect up to twenty eligible records (kind bit 0x8000 set) whose
   quality bits cover the requested mask, zero-terminating the table.
   The visit counter is kept but never read -- a recovered artifact. */
int collect_filter_nodes(struct filter_record far *record, unsigned mask)
{
    struct filter_node far *node;
    int visited;
    int count;

    node = record->effects;
    visited = 0;
    count = visited;
    while (node != 0 && count < 20) {
        if ((node->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 && (node->qualities & mask) == mask) {
            collected_list[count].node = node;
            collected_list[count].mark = 0;
            ++count;
        }
        node = node->next;
        ++visited;
    }
    collected_list[count].node = 0;
    collected_list[count].mark = 0;
    return count;
}
#endif
#endif
