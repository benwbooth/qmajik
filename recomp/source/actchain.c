#include "qconst.h"
/* Leaving-record effect dispatch recovered from MAJIK.EXE (MAJIK+0x6FBA). */

/*
 * Partial view of the shared pool-record header (recomp/NAMING.md): the
 * record a departing effect chain hangs from. Only the qualities word is
 * read here: 0x80 marks a record that has already been freed.
 */
struct chain_owner {
    struct chain_owner far *next;
    struct chain_owner far *previous;
    unsigned int kind;
    unsigned int handler;
    unsigned int flags;
    unsigned int tag;
    unsigned int qualities;        /* +0x10: 0x80 = freed record */
};

/* Effect record view: handler number at +0x0a indexes the handler table,
   flags at +0x0c (bit 1 chains a run on, 0x80 = freed), tag at +0x0e. */
struct leaving_effect {
    struct leaving_effect far *next;
    struct leaving_effect far *previous;
    unsigned int kind;
    unsigned int handler;
    unsigned int flags;
    unsigned int tag;              /* 0x3ee is the leaving tag */
};

typedef void (far *action_callback)(struct chain_owner far *owner,
                                    struct leaving_effect far *record);

extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define action_callbacks \
    ((action_callback far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
#define finish_action_chain(owner, chain_head)                          \
    detach_and_free_object_run((struct object_run_owner far *)(owner),  \
                               (struct object_run_node far *)(chain_head))
#else
extern void finish_action_chain(struct chain_owner far *owner,
                                struct leaving_effect far *chain_head);
#endif

/* Runs the tag-0x3ee (leaving) handler of every record in a departing
   chain -- the counterpart of the tag 0x3f0 an arrival runs -- then
   detaches and frees the run. Returns 1 when the owner or the chain is
   already freed, 0 otherwise. */
int run_leaving_handlers(struct chain_owner far *owner,
                          struct leaving_effect far *record)
{
    struct leaving_effect far *chain_head;
    register int stop;

    if (owner == 0 || owner->qualities == QMAJIK_RECORD_FREED)
        goto return_one;
    if (record != 0)
        goto check_record;
    goto return_zero;

check_record:
    if (record->flags != QMAJIK_RECORD_FREED)
        goto process_records;

return_one:
    return 1;

process_records:
    stop = 0;
    chain_head = record;
    while (record != 0) {
        if ((record->flags & 1) == 0)
            stop = 1;
        if (record->tag == QMAJIK_TAG_DEPARTURE)
            action_callbacks[record->handler](owner, record);
        if (stop)
            break;
        record = record->next;
    }
    finish_action_chain(owner, chain_head);

return_zero:
    return 0;
}
