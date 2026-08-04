/* Conditional action-chain dispatch recovered from MAJIK.EXE. */

struct action_owner {
    char unused_00[0x10];
    unsigned int kind;
};

struct action_record {
    struct action_record far *next;
    char unused_04[6];
    unsigned int callback;
    unsigned int flags;
    unsigned int action;
};

typedef void (far *action_callback)(struct action_owner far *owner,
                                    struct action_record far *record);

extern unsigned char type_data_tail;
#define action_callbacks \
    ((action_callback far *)(&type_data_tail + 1584U))
#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
#define finish_action_chain(owner, first)                               \
    detach_and_free_object_run((struct object_run_owner far *)(owner),  \
                               (struct object_run_node far *)(first))
#else
extern void finish_action_chain(struct action_owner far *owner,
                                struct action_record far *first);
#endif

int dispatch_action_chain(struct action_owner far *owner,
                          struct action_record far *record)
{
    struct action_record far *first;
    register int stop;

    if (owner == 0 || owner->kind == 0x80)
        goto return_one;
    if (record != 0)
        goto check_record;
    goto return_zero;

check_record:
    if (record->flags != 0x80)
        goto process_records;

return_one:
    return 1;

process_records:
    stop = 0;
    first = record;
    while (record != 0) {
        if ((record->flags & 1) == 0)
            stop = 1;
        if (record->action == 0x3ee)
            action_callbacks[record->callback](owner, record);
        if (stop)
            break;
        record = record->next;
    }
    finish_action_chain(owner, first);

return_zero:
    return 0;
}
