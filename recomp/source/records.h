#ifndef QMAJIK_RECORD_TYPES_H
#define QMAJIK_RECORD_TYPES_H

/* Common intrusive header carried by every pooled game record. */
typedef struct qmajik_link_node {
    struct qmajik_link_node far *next;
    struct qmajik_link_node far *previous;
} qmajik_link_node;

/* The common 20-byte effect/action record allocated by get_attrib. */
typedef struct qmajik_effect_record {
    struct qmajik_effect_record far *next;
    struct qmajik_effect_record far *previous;
    unsigned int kind;
    int handler;
    unsigned int flags;
    int tag;
    int strength;
    int magnitude;
} qmajik_effect_record;

/* Extended 24-byte owner record whose last far pointer holds contents. */
typedef struct qmajik_pool_record {
    struct qmajik_pool_record far *next;
    struct qmajik_pool_record far *previous;
    unsigned int kind;
    int handler;
    unsigned int flags;
    int tag;
    int strength;
    int magnitude;
    struct qmajik_pool_record far *contents;
} qmajik_pool_record;

/* Event-queue holder record.  The three far-pointer slots are selected by
   record family; using the full layout avoids separate prefix structures for
   record, item, and creature sweeps. */
typedef struct qmajik_holder_record {
    struct qmajik_holder_record far *next;
    struct qmajik_holder_record far *previous;
    unsigned int kind;
    unsigned int handler;
    unsigned int event_kind;
    void far *held_record;
    void far *held_item;
    void far *held_creature;
} qmajik_holder_record;

#endif
