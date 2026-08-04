/* Range-gated actor effect construction recovered from MAJIK.EXE. */

struct amount_record {
    char unused_00[0x0c];
    int state;
    char unused_0e[4];
    int amount;
};

struct actor_record {
    char unused_00[0x10];
    int kind;
    char unused_12[2];
    void far *items;
};

struct source_effect {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int amount;
};

#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * find_record_by_key_8();
#else
extern void far * find_record_by_key_8();
#endif
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int effect_is_resisted(struct actor_record far *actor,
                              struct source_effect far *source);
#endif
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * add_actor_record();
#else
extern void far * add_actor_record();
#endif
extern int create_event_record();

int apply_range_gated_effect(struct actor_record far *actor,
                             struct source_effect far *source)
{
    struct amount_record far *record;
    register int resisted;

    if (actor->kind == 0x80 || source->kind == 0x80)
        return 1;

    if ((record = find_record_by_key_8(actor->items, 4)) != 0 &&
        record->amount >= 30 && record->amount <= 36) {
        resisted = effect_is_resisted(actor, source);
        if (resisted != 1) {
            record = add_actor_record(actor, -32750, 0,
                                         source->amount, 0, 0);
            record = add_actor_record(actor, -32750, 0,
                                         source->amount, 0x3f1, 0x68);
            record->state = 1;
            create_event_record(10, 0, 0, actor, record, 1, 0x6e, 0);
        }
    }
    return 0;
}
