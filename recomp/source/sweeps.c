#include "gstate.h"
#include "poolmem.h"
/* Unreferenced released-record reclamation recovered from MAJIK.EXE. */

/*
 * The three sweeps below are the same code with five numbers changed
 * (catalog 2): each walks one of the released-record lists, checks the
 * holder (event-queue) list for a record that still points at the
 * candidate, and moves unreferenced candidates onto the matching spare
 * list, ready for reallocation.  Only the links of the candidate are
 * touched.
 */
/* Holder-record views: an event-queue record keeps a far pointer to
   what it holds after the shared header — a plain record at +0x0e, a
   24-byte item/owner record at +0x12, a creature record at +0x16. */
struct holder_of_record {
    struct holder_of_record far *next;      /* +0x00 chain link */
    struct holder_of_record far *previous;  /* +0x04 backward link */
    unsigned int kind;                      /* +0x08 record kind */
    unsigned int handler;                   /* +0x0a handler-table index */
    unsigned int event_kind;                /* +0x0c what the event pump dispatches on */
    qmajik_effect_record far *held;          /* +0x0e the plain record it holds */
};

struct holder_of_item {
    struct holder_of_item far *next;        /* +0x00 chain link */
    struct holder_of_item far *previous;    /* +0x04 backward link */
    unsigned int kind;                      /* +0x08 record kind */
    unsigned int handler;                   /* +0x0a handler-table index */
    unsigned int event_kind;                /* +0x0c what the event pump dispatches on */
    void far *held_record;                  /* +0x0e slot used when a plain record is held */
    qmajik_item far *held;                   /* +0x12 the item/owner record it holds */
};

struct holder_of_creature {
    struct holder_of_creature far *next;    /* +0x00 chain link */
    struct holder_of_creature far *previous;/* +0x04 backward link */
    unsigned int kind;                      /* +0x08 record kind */
    unsigned int handler;                   /* +0x0a handler-table index */
    unsigned int event_kind;                /* +0x0c what the event pump dispatches on */
    void far *held_record;                  /* +0x0e slot used when a plain record is held */
    void far *held_item;                    /* +0x12 slot used when an item is held */
    qmajik_actor far *held;                  /* +0x16 the creature record it holds */
};

/* The event-queue / holder list head at DGROUP+0x131 (flat 0x4_06A1),
   typed per sweep for the held-record slot it inspects. */
#define record_holders \
    (*(struct holder_of_record far * far *)(QMAJIK_GAME_DATA_BASE + \
                                            QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
#define item_holders \
    (*(struct holder_of_item far * far *)(QMAJIK_GAME_DATA_BASE + \
                                          QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
#define creature_holders \
    (*(struct holder_of_creature far * far *)(QMAJIK_GAME_DATA_BASE + \
                                              QMAJIK_EVENT_QUEUE_HEAD_OFFSET))

/* Reclaim released creature records (0x5_1584): move each one no
   holder still points at (+0x16) onto the spare-creature list at
   0x5_1580. */
int reclaim_released_creatures(void)
{
    register int referenced;
    qmajik_actor far *node;
    qmajik_actor far *next;
    struct holder_of_creature far *holder;

    node = released_creature_head;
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
            if (node == released_creature_head) {
                released_creature_head = node->next;
                if (released_creature_head != 0)
                    released_creature_head->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --released_creature_count;
            node->next = spare_creature_head;
            if (spare_creature_head != 0)
                spare_creature_head->previous = node;
            spare_creature_head = node;
            ++spare_creature_count;
        }
        node = next;
    }
    return 0;
}

/* Reclaim released item/owner records (0x5_157C): move each one no
   holder still points at (+0x12) onto the spare-owner list at
   0x5_1572. */
int reclaim_released_items(void)
{
    register int referenced;
    qmajik_item far *node;
    qmajik_item far *next;
    struct holder_of_item far *holder;

    node = released_item_head;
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
            if (node == released_item_head) {
                released_item_head = node->next;
                if (released_item_head != 0)
                    released_item_head->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --released_item_count;
            node->next = spare_item_head;
            if (spare_item_head != 0)
                spare_item_head->previous = node;
            spare_item_head = node;
            ++spare_item_count;
        }
        node = next;
    }
    return 0;
}

/* Reclaim freed plain records (the free list at 0x5_1578): move each
   one no holder still points at (+0x0e) onto the spare-record list at
   0x5_156E. */
int reclaim_freed_records(void)
{
    register int referenced;
    qmajik_effect_record far *node;
    qmajik_effect_record far *next;
    struct holder_of_record far *holder;

    node = freed_record_head;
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
            if (node == freed_record_head) {
                freed_record_head = node->next;
                if (freed_record_head != 0)
                    freed_record_head->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --freed_record_count;
            node->next = spare_record_head;
            if (spare_record_head != 0)
                spare_record_head->previous = node;
            spare_record_head = node;
            ++spare_record_count;
        }
        node = next;
    }
    return 0;
}

struct reference_source;

struct reference_source_slot {
    struct reference_source far *source;
};

extern unsigned char parley_party_slots;
#define reference_source_table \
    ((struct reference_source_slot far *)&parley_party_slots)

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
    gather_square_records(&record_holders, &collected, source);
source_condition:
    source = reference_source_table[index].source;
    ++index;
    if (source != 0)
        goto source_body;

    cursor = record_holders;
    while (cursor != 0) {
        next = cursor->next;
        recycle_event(&record_holders, cursor);
        cursor = next;
    }
    record_holders = collected;

    reclaim_released_creatures();
    reclaim_released_items();
    reclaim_freed_records();
    return 0;
}
