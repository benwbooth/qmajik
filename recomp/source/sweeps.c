#include "gstate.h"
/* Unreferenced released-record reclamation recovered from MAJIK.EXE. */

/*
 * The three sweeps below are the same code with five numbers changed
 * (catalog 2): each walks one of the released-record lists, checks the
 * holder (event-queue) list for a record that still points at the
 * candidate, and moves unreferenced candidates onto the matching spare
 * list, ready for reallocation.  Only the links of the candidate are
 * touched.
 */
struct released_record {
    struct released_record far *next;
    struct released_record far *previous;
};

/* Holder-record views: an event-queue record keeps a far pointer to
   what it holds after the shared header — a plain record at +0x0e, a
   24-byte item/owner record at +0x12, a creature record at +0x16. */
struct holder_of_record {
    struct holder_of_record far *next;      /* +0x00 chain link */
    struct holder_of_record far *previous;  /* +0x04 backward link */
    unsigned int kind;                      /* +0x08 record kind */
    unsigned int handler;                   /* +0x0a handler-table index */
    unsigned int event_kind;                /* +0x0c what the event pump dispatches on */
    struct released_record far *held;       /* +0x0e the plain record it holds */
};

struct holder_of_item {
    struct holder_of_item far *next;        /* +0x00 chain link */
    struct holder_of_item far *previous;    /* +0x04 backward link */
    unsigned int kind;                      /* +0x08 record kind */
    unsigned int handler;                   /* +0x0a handler-table index */
    unsigned int event_kind;                /* +0x0c what the event pump dispatches on */
    void far *held_record;                  /* +0x0e slot used when a plain record is held */
    struct released_record far *held;       /* +0x12 the item/owner record it holds */
};

struct holder_of_creature {
    struct holder_of_creature far *next;    /* +0x00 chain link */
    struct holder_of_creature far *previous;/* +0x04 backward link */
    unsigned int kind;                      /* +0x08 record kind */
    unsigned int handler;                   /* +0x0a handler-table index */
    unsigned int event_kind;                /* +0x0c what the event pump dispatches on */
    void far *held_record;                  /* +0x0e slot used when a plain record is held */
    void far *held_item;                    /* +0x12 slot used when an item is held */
    struct released_record far *held;       /* +0x16 the creature record it holds */
};

/* The event-queue / holder list head at DGROUP+0x131 (flat 0x4_06A1),
   typed per sweep for the held-record slot it inspects. */
#define record_holders \
    (*(struct holder_of_record far * far *)(QMAJIK_GAME_DATA_BASE + 305U))
#define item_holders \
    (*(struct holder_of_item far * far *)(QMAJIK_GAME_DATA_BASE + 305U))
#define creature_holders \
    (*(struct holder_of_creature far * far *)(QMAJIK_GAME_DATA_BASE + 305U))

#ifndef QMAJIK_C337_STATE_DEFINED
struct released_record far *sweep_head_22;
int sweep_count_22;
struct released_record far *recycle_head_22;
int recycle_count_22;
struct released_record far *sweep_head_18;
int sweep_count_18;
struct released_record far *recycle_head_18;
int recycle_count_18;
struct released_record far *sweep_head_26;
int sweep_count_26;
struct released_record far *recycle_head_26;
int recycle_count_26;
#endif

/* Reclaim released creature records (0x5_1584): move each one no
   holder still points at (+0x16) onto the spare-creature list at
   0x5_1580. */
int sweep_unreferenced_ref22(void)
{
    register int referenced;
    struct released_record far *node;
    struct released_record far *next;
    struct holder_of_creature far *holder;

    node = sweep_head_26;
    while (node != 0) {
        next = node->next;
        holder = creature_holders;
        referenced = 0;
        while (holder != 0) {
            if (holder->held == node) {
                referenced = 1;
                break;
            }
            holder = holder->next;
        }
        if (!referenced) {
            if (node == sweep_head_26) {
                sweep_head_26 = node->next;
                if (sweep_head_26 != 0)
                    sweep_head_26->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --sweep_count_26;
            node->next = recycle_head_26;
            if (recycle_head_26 != 0)
                recycle_head_26->previous = node;
            recycle_head_26 = node;
            ++recycle_count_26;
        }
        node = next;
    }
    return 0;
}

/* Reclaim released item/owner records (0x5_157C): move each one no
   holder still points at (+0x12) onto the spare-owner list at
   0x5_1572. */
int sweep_unreferenced_ref18(void)
{
    register int referenced;
    struct released_record far *node;
    struct released_record far *next;
    struct holder_of_item far *holder;

    node = sweep_head_18;
    while (node != 0) {
        next = node->next;
        holder = item_holders;
        referenced = 0;
        while (holder != 0) {
            if (holder->held == node) {
                referenced = 1;
                break;
            }
            holder = holder->next;
        }
        if (!referenced) {
            if (node == sweep_head_18) {
                sweep_head_18 = node->next;
                if (sweep_head_18 != 0)
                    sweep_head_18->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --sweep_count_18;
            node->next = recycle_head_18;
            if (recycle_head_18 != 0)
                recycle_head_18->previous = node;
            recycle_head_18 = node;
            ++recycle_count_18;
        }
        node = next;
    }
    return 0;
}

/* Reclaim freed plain records (the free list at 0x5_1578): move each
   one no holder still points at (+0x0e) onto the spare-record list at
   0x5_156E. */
int sweep_unreferenced_ref14(void)
{
    register int referenced;
    struct released_record far *node;
    struct released_record far *next;
    struct holder_of_record far *holder;

    node = sweep_head_22;
    while (node != 0) {
        next = node->next;
        holder = record_holders;
        referenced = 0;
        while (holder != 0) {
            if (holder->held == node) {
                referenced = 1;
                break;
            }
            holder = holder->next;
        }
        if (!referenced) {
            if (node == sweep_head_22) {
                sweep_head_22 = node->next;
                if (sweep_head_22 != 0)
                    sweep_head_22->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --sweep_count_22;
            node->next = recycle_head_22;
            if (recycle_head_22 != 0)
                recycle_head_22->previous = node;
            recycle_head_22 = node;
            ++recycle_count_22;
        }
        node = next;
    }
    return 0;
}

struct reference_source;

struct reference_source_slot {
    struct reference_source far *source;
};

extern unsigned char m34_source_slots;
#define reference_source_table \
    ((struct reference_source_slot far *)&m34_source_slots)

/* Rebuild the holder list from the source-slot table: collect a fresh
   reference list from every non-null source, unlink and discard the
   old holder links, install the collected list as the new holder
   list, then run all three reclaim sweeps against it. */
int rebuild_related_references(void)
{
    register int index;
    struct reference_source far *source;
    struct holder_of_record far *cursor;
    struct holder_of_record far *next;
    struct holder_of_record far *collected;

    index = 0;
    collected = 0;
    goto source_condition;
source_body:
    link_source_record(&record_holders, &collected, source);
source_condition:
    source = reference_source_table[index].source;
    ++index;
    if (source != 0)
        goto source_body;

    cursor = record_holders;
    while (cursor != 0) {
        next = cursor->next;
        unlink_wide_link(&record_holders, cursor);
        cursor = next;
    }
    record_holders = collected;

    sweep_unreferenced_ref22();
    sweep_unreferenced_ref18();
    sweep_unreferenced_ref14();
    return 0;
}
