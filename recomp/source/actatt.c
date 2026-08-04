/* Actor attachment creation recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x28];
    unsigned char attachment_kind;
    char unused_29[4];
    unsigned char flags;
};

#ifndef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
extern void attach_record_to_actor(struct actor_record far *actor,
                                   void far *record);
#endif

int create_actor_attachment(struct actor_record far *actor, int selector)
{
    void far *record;

    if (actor->flags & 0x80)
        return 1;

    record = create_word_record(selector, 0,
                                actor->attachment_kind, 0, 0);
    attach_record_to_actor(actor, record);
    recycle_node_chain(record);
    return 0;
}
