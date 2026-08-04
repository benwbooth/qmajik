/* Removal of effect kind 0x95 from an actor and carried records. */

/* Pool-record view of the kind-0x95 name-slot effect: its magnitude
   (+0x12) indexes the forty-byte name slots. */
struct effect_record {
    void far *next;                     /* +0x00 */
    void far *previous;                 /* +0x04 */
    unsigned int kind;                  /* +0x08: 0x95 here */
    unsigned int handler;               /* +0x0a: handler-table index */
    unsigned int flags;                 /* +0x0c: attach flags */
    unsigned int tag;                   /* +0x0e: second identifier */
    unsigned int strength;              /* +0x10 */
    int name_slot;                      /* +0x12: magnitude; which name slot it owns */
};

/* Item-record view of something the actor carries. */
struct carried_record {
    struct carried_record far *next;    /* +0x00 */
    void far *previous;                 /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10 */
    unsigned char kind;                 /* +0x12 */
    unsigned char class_index;          /* +0x13 */
    void far *effects;                  /* +0x14: the item's effect chain */
};

/* Partial creature-record view (recomp/NAMING.md). */
struct actor_record {
    struct actor_record far *next;      /* +0x00 */
    struct actor_record far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    void far *leader;                   /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    struct carried_record far *inventory; /* +0x18: pack chain */
    struct carried_record far * far *equipment_slots; /* +0x1c: sixteen slot pointers */
};

extern unsigned char nd003a;
/* The forty-byte name slots (catalog: KIND_NAME_SLOTS). */
#define effect_buffers \
    ((unsigned char far * far *)(&nd003a + 16944U))
extern void far *find_record_by_key_8();
extern int clear_bytes(void far *target, unsigned int count);
extern int remove_actor_effect_chain();
extern int detach_and_free_object_run();

/* Releases every name slot the actor holds: its own kind-0x95 effect,
   then one per item in each of its sixteen equipment slots and in its
   pack.  Each slot's forty bytes are cleared and the effect freed. */
int purge_actor_effect_95(struct actor_record far *actor)
{
    struct carried_record far *record;
    struct carried_record far * far *group;
    struct effect_record far *effect;
    register int index;

    if ((effect = find_record_by_key_8(actor->effects, 0x95)) != 0) {
        clear_bytes(effect_buffers[effect->name_slot], 0x28);
        remove_actor_effect_chain(actor, effect);
    }

    if (actor->equipment_slots != 0) {
        group = actor->equipment_slots;
        for (index = 0; index < 16; ++index) {
            record = *group;
            while (record != 0) {
                if ((effect = find_record_by_key_8(record->effects,
                                                   0x95)) != 0) {
                    clear_bytes(effect_buffers[effect->name_slot], 0x28);
                    detach_and_free_object_run(record, effect);
                }
                record = record->next;
            }
            ++group;
        }
    }

    if (actor->inventory != 0) {
        record = actor->inventory;
        while (record != 0) {
            if ((effect = find_record_by_key_8(record->effects,
                                               0x95)) != 0) {
                clear_bytes(effect_buffers[effect->name_slot], 0x28);
                detach_and_free_object_run(record, effect);
            }
            record = record->next;
        }
    }
    return 0;
}
