/* Removal of effect kind 0x95 from an actor and carried records. */

struct effect_record {
    char unused_00[0x12];
    int buffer_index;
};

struct carried_record {
    struct carried_record far *next;
    char unused_04[0x10];
    void far *effects;
};

struct actor_record {
    char unused_00[8];
    void far *effects;
    char unused_0c[0x0c];
    struct carried_record far *loose_records;
    struct carried_record far * far *record_groups;
};

extern unsigned char nd003a;
#define effect_buffers \
    ((unsigned char far * far *)(&nd003a + 16944U))
extern void far *find_record_by_key_8();
extern int clear_bytes(void far *target, unsigned int count);
extern int remove_actor_effect_chain();
extern int detach_and_free_object_run();

int purge_actor_effect_95(struct actor_record far *actor)
{
    struct carried_record far *record;
    struct carried_record far * far *group;
    struct effect_record far *effect;
    register int index;

    if ((effect = find_record_by_key_8(actor->effects, 0x95)) != 0) {
        clear_bytes(effect_buffers[effect->buffer_index], 0x28);
        remove_actor_effect_chain(actor, effect);
    }

    if (actor->record_groups != 0) {
        group = actor->record_groups;
        for (index = 0; index < 16; ++index) {
            record = *group;
            while (record != 0) {
                if ((effect = find_record_by_key_8(record->effects,
                                                   0x95)) != 0) {
                    clear_bytes(effect_buffers[effect->buffer_index], 0x28);
                    detach_and_free_object_run(record, effect);
                }
                record = record->next;
            }
            ++group;
        }
    }

    if (actor->loose_records != 0) {
        record = actor->loose_records;
        while (record != 0) {
            if ((effect = find_record_by_key_8(record->effects,
                                               0x95)) != 0) {
                clear_bytes(effect_buffers[effect->buffer_index], 0x28);
                detach_and_free_object_run(record, effect);
            }
            record = record->next;
        }
    }
    return 0;
}
