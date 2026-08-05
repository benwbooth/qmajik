#ifndef QMAJIK_RECORD_TYPES_H
#define QMAJIK_RECORD_TYPES_H

/* Common intrusive header carried by every pooled game record. */
typedef struct qmajik_link_node {
    struct qmajik_link_node far *next;
    struct qmajik_link_node far *previous;
} qmajik_link_node;

/* Turbo C stores a huge-model far pointer as offset then segment. Some
   allocators deliberately clear those words separately to preserve the
   original instruction sequence. */
typedef struct qmajik_far_pointer_words {
    unsigned int offset;
    unsigned int segment;
} qmajik_far_pointer_words;

#define QMAJIK_FAR_POINTER_WORDS(pointer_field) \
    (*(qmajik_far_pointer_words far *)&(pointer_field))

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

#endif
