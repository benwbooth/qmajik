/* Actor attachment creation recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x28];
    unsigned char attachment_kind;
    char unused_29[4];
    unsigned char flags;
};

extern void far *create_attachment_record(int selector, int zero,
                                          int kind, int zero2, int zero3);
extern void attach_record_to_actor(struct actor_record far *actor,
                                   void far *record);
extern void finish_attachment_record(void far *record);

int create_actor_attachment(struct actor_record far *actor, int selector)
{
    void far *record;

    if (actor->flags & 0x80)
        return 1;

    record = create_attachment_record(selector, 0,
                                      actor->attachment_kind, 0, 0);
    attach_record_to_actor(actor, record);
    finish_attachment_record(record);
    return 0;
}
