/* Mutating linked-effect callback walk recovered from MAJIK.EXE. */

struct owner_record;

struct effect_record {
    struct effect_record far *next;
    char unused_04[6];
    int handler;
    unsigned int flags;
};

struct owner_record {
    struct owner_record far *next;
    char unused_04[0x0c];
    unsigned int flags;
    char unused_12[2];
    struct effect_record far *effects;
};

typedef int (far *effect_handler)(struct owner_record far *owner,
                                  struct effect_record far *effect);

extern unsigned char type_data_tail;
#define effect_handlers \
    ((effect_handler far *)(&type_data_tail + 1584U))

int walk_mutating_effects(struct owner_record far *owner, int kind)
{
    struct effect_record far *effect;
    struct effect_record far *original_next;
    struct effect_record far *scan;

    while (owner != 0) {
        effect = find_record_by_key_14(owner->effects, kind);
        while (effect != 0) {
            original_next = effect->next;
            scan = original_next;
            while (scan != 0 && (scan->flags & 1) != 0)
                scan = scan->next;
            if (scan != 0)
                scan = scan->next;

            if (effect->handler != 0) {
                effect->flags |= 8;
                effect_handlers[effect->handler](owner, effect);
                effect->flags &= 0xfff7;
            }

            if (original_next != 0 && original_next->flags != 0x80)
                effect = original_next;
            else
                effect = scan;
            effect = find_record_by_key_14(effect, kind);
        }

        if ((owner->flags & 1) != 0)
            owner = owner->next;
        else
            owner = 0;
    }
    return 0;
}


#undef effect_handlers
