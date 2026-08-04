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
    int spare_words[2];                /* +0x20 cleared on reuse; no reader recovered */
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
struct unlink_definition {
    char before_variants[5];                       /* +0x00 no reader recovered here */
    struct unlink_subdefinition far *variants;     /* +0x05 the kind's variant table */
    unsigned int rank_flags;                       /* +0x09 rank flag word */
};

/* 33-byte variant descriptor (catalog 7); only the flag word is read. */
struct unlink_subdefinition {
    char before_armour_dice[4];  /* +0x00 no reader recovered here */
    int armour_count;            /* +0x04 armour dice count */
    int armour_faces;            /* +0x06 armour dice faces */
    int armour_base;             /* +0x08 armour dice base */
    char before_rank[8];         /* +0x0a no reader recovered here */
    unsigned char rank;          /* +0x12 rank gate */
    unsigned char grade;         /* +0x13 copied onto made items */
    unsigned char appearance;    /* +0x14 copied onto made items */
    void far *enchantments;      /* +0x15 enchantment list, or null */
    void far *properties;        /* +0x19 property list; zero word ends it */
    unsigned int categories;     /* +0x1d category bits */
    unsigned int flags;          /* +0x1f descriptor flag word; 0x8000 read here */
};

extern unsigned char nd003a;
#define unlink_definition_groups \
    ((struct unlink_definition far * far *)(&nd003a + 16765U))
extern int visit_chained_owner_actions();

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
extern void recycle_node_chain();
#define free_object_run recycle_node_chain
#else
extern void free_object_run(struct object_run_node far *node);
#endif

#ifndef QMAJIK_OMIT_OBJECT_RUN
/* Detach a low-bit-chained run of records from its owner's contents
   list and free the run; freed owners and freed runs are left alone. */
int detach_and_free_object_run(struct object_run_owner far *owner,
                               struct object_run_node far *node)
{
    struct object_run_node far *first;

    if (owner == 0 || owner->strength == 0x80)
        return 1;

    if (node != 0) {
        if (node->flags == 0x80)
            return 1;

        first = node;
        while (node != 0) {
            if ((node->flags & 1) == 0)
                break;
            node = node->next;
        }

        if (first->previous != 0)
            first->previous->next = node->next;
        if (node->next != 0)
            node->next->previous = first->previous;
        if (owner->head == first)
            owner->head = node->next;

        node->next = 0;
        first->previous = 0;
        free_object_run(first);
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
    struct unlink_subdefinition far *subdefinition;
    struct unlink_definition far *definition;

    if (node != 0) {
        current = owner->inventory;
        while (current != 0 && current != node)
            current = current->next;

        if (current != 0) {
            current->row = owner->row;
            current->column = owner->column;
            visit_chained_owner_actions(node, 0x3f0);

            definition =
                &unlink_definition_groups[node->item_class][node->item_kind];
            subdefinition = &definition->variants[node->variant];
            if ((subdefinition->flags & 0x8000) != 0) {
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
