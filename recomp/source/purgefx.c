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

extern unsigned char far * far effect_buffers[];
extern struct effect_record far *find_record_by_key_8(void far *records,
                                                       int kind);
extern int clear_bytes(void far *target, unsigned int count);
extern void remove_actor_effect(struct actor_record far *actor,
                                struct effect_record far *effect);
extern int remove_chain_record(struct carried_record far *owner,
                               struct effect_record far *effect);

int purge_actor_effect_95(struct actor_record far *actor)
{
    struct carried_record far *record;
    struct carried_record far * far *group;
    struct effect_record far *effect;
    register int index;

    if ((effect = find_record_by_key_8(actor->effects, 0x95)) != 0) {
        clear_bytes(effect_buffers[effect->buffer_index], 0x28);
        remove_actor_effect(actor, effect);
    }

    if (actor->record_groups != 0) {
        group = actor->record_groups;
        for (index = 0; index < 16; ++index) {
            record = *group;
            while (record != 0) {
                if ((effect = find_record_by_key_8(record->effects,
                                                   0x95)) != 0) {
                    clear_bytes(effect_buffers[effect->buffer_index], 0x28);
                    remove_chain_record(record, effect);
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
                remove_chain_record(record, effect);
            }
            record = record->next;
        }
    }
    return 0;
}
