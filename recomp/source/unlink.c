#include "items.h"
/* Intrusive actor-list range unlink recovered from MAJIK.EXE. */

/* Item-record view (recomp/NAMING.md, item family): the item being
   lifted out of the pack, with its descriptor coordinates. */
struct unlink_node {
    struct unlink_node far *next;      /* +0x00 chain link */
    struct unlink_node far *previous;  /* +0x04 backward link */
    unsigned int level;                /* +0x08 clamped item level */
    unsigned char quality;             /* +0x0a quality (0 = plain) */
    unsigned char appearance;          /* +0x0b copied from the descriptor */
    unsigned char grade;               /* +0x0c copied from the descriptor */
    unsigned char row;                 /* +0x0d the square it lies on */
    unsigned char column;              /* +0x0e */
    unsigned char variant;             /* +0x0f variant within the kind's table */
    unsigned int flags;                /* +0x10 item flag word; low bit chains to the
                                          next record, 0x10 = in a pile */
    unsigned char item_kind;           /* +0x12 kind within the class table */
    unsigned char item_class;          /* +0x13 which class table */
};

/* Creature-record view (catalog 3): the owner whose pack is unlinked. */
struct unlink_owner {
    struct unlink_owner far *next;     /* +0x00 chain link */
    struct unlink_owner far *previous; /* +0x04 backward link */
    void far *effects;                 /* +0x08 the creature's effect chain */
    void far *leader;                  /* +0x0c band leader, when following one */
    void far *quarry;                  /* +0x10 what it has fixed on */
    void far *stats;                   /* +0x14 28-byte stats/kind block */
    struct unlink_node far *inventory; /* +0x18 pack chain */
    void far *slots;                   /* +0x1c sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                  /* +0x24 turn credit banked instead of acting */
    unsigned char variant;             /* +0x26 variant template it was made from */
    unsigned char kind_index;          /* +0x27 creature-kind index */
    unsigned char level;               /* +0x28 level */
    unsigned char armour;              /* +0x29 armour byte */
    unsigned char shield;              /* +0x2a shield byte */
    unsigned char row;                 /* +0x2b the square it stands on */
    unsigned char column;              /* +0x2c */
};

/* Eleven-byte class-table kind entry (catalog 7, tables at 0x44C67). */
/* 33-byte variant descriptor (catalog 7); only the flag word is read. */
extern unsigned char item_definition_data;
#define unlink_definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern int run_tag_items();

/* Pool-record view: the record a run of chained records hangs under.
   OWNER_RELEASE writes 0x80 into the strength word when it is freed. */
struct object_run_owner {
    struct object_run_owner far *next;     /* +0x00 chain link */
    struct object_run_owner far *previous; /* +0x04 backward link */
    unsigned int kind;                     /* +0x08 record kind word */
    unsigned int handler;                  /* +0x0a handler-table index (0x4E121) */
    unsigned int flags;                    /* +0x0c flags word */
    unsigned int tag;                      /* +0x0e second identifier */
    int strength;                          /* +0x10 strength word; 0x80 = freed owner */
    int magnitude;                         /* +0x12 magnitude word */
    struct object_run_node far *head;      /* +0x14 the list hanging beneath (contents) */
};

/* Pool-record header view: one record of the chained run.  The flags
   word reads 0x80 once freed; its low bit chains it to the next. */
struct object_run_node {
    struct object_run_node far *next;     /* +0x00 chain link */
    struct object_run_node far *previous; /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 record kind word */
    unsigned int handler;                 /* +0x0a handler-table index */
    unsigned int flags;                   /* +0x0c flags word */
};

#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
extern void free_record_chain();
#define free_object_run free_record_chain
#else
extern void free_object_run(struct object_run_node far *node);
#endif

#ifndef QMAJIK_OMIT_OBJECT_RUN
/* Detach a low-bit-chained run of records from its owner's contents
   list and free the run; freed owners and freed runs are left alone. */
int detach_and_free_object_run(struct object_run_owner far *owner,
                               struct object_run_node far *node)
{
    struct object_run_node far *run_head;

    if (owner == 0 || owner->strength == QMAJIK_RECORD_FREED)
        return 1;

    if (node != 0) {
        if (node->flags == QMAJIK_RECORD_FREED)
            return 1;

        run_head = node;
        while (node != 0) {
            if ((node->flags & 1) == 0)
                break;
            node = node->next;
        }

        if (run_head->previous != 0)
            run_head->previous->next = node->next;
        if (node->next != 0)
            node->next->previous = run_head->previous;
        if (owner->head == run_head)
            owner->head = node->next;

        node->next = 0;
        run_head->previous = 0;
        free_object_run(run_head);
    }
    return 0;
}
#endif

#ifndef QMAJIK_OMIT_ACTOR_UNLINK
/* Unlink an item (and the pile chained under it) from a creature's
   pack: stamp each lifted record with the creature's square, run the
   item's kind-0x3f0 chained action, and follow the pile by the low
   chain bit -- or by the 0x10 in-pile bit when the item's descriptor
   sets flag 0x8000. */
int unlink_actor_node(struct unlink_owner far *owner,
                      struct unlink_node far *node)
{
    struct unlink_node far *current;
    qmajik_item_variant far *subdefinition;
    qmajik_item_kind far *definition;

    if (node != 0) {
        current = owner->inventory;
        while (current != 0 && current != node)
            current = current->next;

        if (current != 0) {
            current->row = owner->row;
            current->column = owner->column;
            run_tag_items(node, QMAJIK_TAG_ENTITY_ARRIVAL);

            definition =
                &unlink_definition_groups[node->item_class][node->item_kind];
            subdefinition = &definition->variants[node->variant];
            if ((subdefinition->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0) {
                while (current->next != 0) {
                    if ((current->next->flags & 0x10) == 0)
                        break;
                    do {
                        current = current->next;
                        current->row = owner->row;
                        current->column = owner->column;
                    } while ((current->flags & 1) != 0);
                }
            } else {
                while ((current->flags & 1) != 0) {
                    current = current->next;
                    current->row = owner->row;
                    current->column = owner->column;
                }
            }

            if (owner->inventory == node)
                owner->inventory = current->next;
            if (node->previous != 0)
                node->previous->next = current->next;
            if (current->next != 0)
                current->next->previous = node->previous;
            current->next = 0;
            node->previous = 0;
    return 0;
}

#undef unlink_definition_groups
    }
    return 1;
}
#endif
