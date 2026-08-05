#include "qconst.h"
/* Spellbook selection from the pack chain, recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). */
struct linked_item {
    struct linked_item far *next;
    struct linked_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f: variant within the kind's table */
    unsigned int flags;         /* +0x10: bit 0 chains grouped followers */
    unsigned char kind;         /* +0x12: kind within the class table */
    unsigned char item_class;   /* +0x13: which class table */
};

/* Partial creature view: only the pack chain at +0x18 is read. */
struct item_holder {
    struct item_holder far *next;       /* +0x00 */
    struct item_holder far *previous;   /* +0x04 */
    void far *effects;                  /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    void far *stats;                    /* +0x14 */
    struct linked_item far *items;      /* +0x18: first item in the pack */
};

extern unsigned char item_definition_data;
#define definition_groups \
    ((char far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The spellbook kind's variant table (item_definition_data+10374); a kind entry whose
   variants pointer (+0x05, catalog 7) is this address is a spellbook. */
#define special_definition \
    (*(char far *)(&item_definition_data + 10374U))
extern int add_text_list_entry(void far *object, char far *suffix);

/* List every plain (variant 0) spellbook in the holder's pack: an item
   qualifies when its 11-byte kind entry carries the spellbook variant
   table. Grouped followers (flags bit 0) are skipped past. Returns the
   last spellbook listed, or null when the pack holds none. */
struct linked_item far *list_pack_spellbooks(struct item_holder far *holder)
{
    struct linked_item far *item = holder->items;
    struct linked_item far *listed_spellbook = 0;

    while (item != 0) {
        if (*(void far * far *)(definition_groups[item->item_class] +
                               (unsigned int)item->kind * 11 + 5) ==
                (void far *)&special_definition &&
            item->variant == 0) {
            add_text_list_entry(item, 0);
            listed_spellbook = item;
            while (item != 0) {
                if ((item->flags & 1) == 0)
                    break;
                item = item->next;
            }
        }
        item = item->next;
    }
    return listed_spellbook;
}

#undef special_definition
#undef definition_groups
