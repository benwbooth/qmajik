#ifndef QMAJIK_RECORD_TYPES_H
#define QMAJIK_RECORD_TYPES_H

/* Common intrusive header carried by every pooled game record. */
typedef struct qmajik_link_node {
    struct qmajik_link_node far *next;
    struct qmajik_link_node far *previous;
} qmajik_link_node;

/* Common prefix for any actor, item, or pool owner whose effect chain is
   stored immediately after the intrusive links.  Use this for algorithms
   that operate only on the owned effect chain and do not know the family. */
typedef struct qmajik_effect_owner {
    struct qmajik_effect_owner far *next;
    struct qmajik_effect_owner far *previous;
    struct qmajik_effect_record far *effects;
} qmajik_effect_owner;

/* Generic holder whose own effect chain is at +0x08 and whose contained
   record chain is at +0x14.  The intervening words belong to the concrete
   actor, item, or pool family and are intentionally opaque to list code. */
typedef struct qmajik_effect_container {
    struct qmajik_effect_container far *next;
    struct qmajik_effect_container far *previous;
    struct qmajik_effect_record far *effects;
    unsigned char family_fields[8];
    struct qmajik_effect_record far *contents;
} qmajik_effect_container;

/* Turbo C stores a huge-model far pointer as offset then segment. Some
   allocators deliberately clear those words separately to preserve the
   original instruction sequence. */
typedef struct qmajik_far_pointer_words {
    unsigned int offset;
    unsigned int segment;
} qmajik_far_pointer_words;

#define QMAJIK_FAR_POINTER_WORDS(pointer_field) \
    (*(qmajik_far_pointer_words far *)&(pointer_field))

/* Explicit offset views for intentionally untyped recovered records. */
#define QMAJIK_BYTE_AT(pointer, offset) \
    (*(unsigned char far *)((char far *)(pointer) + (offset)))
#define QMAJIK_WORD_AT(pointer, offset) \
    (*(int far *)((char far *)(pointer) + (offset)))
#define QMAJIK_FAR_AT(pointer, offset) \
    (*(char far * far *)((char far *)(pointer) + (offset)))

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

/* Some recovered operations deliberately treat the signed int magnitude word as
   an unsigned int accumulator or packed coordinate.  Keep one physical record
   definition and expose that alternate C89 lvalue view explicitly. */
#define QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(record) \
    (*(unsigned int far *)&(record)->magnitude)
#define QMAJIK_EFFECT_UNSIGNED_STRENGTH(record) \
    (*(unsigned int far *)&(record)->strength)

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
