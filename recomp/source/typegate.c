/* Type-gated actor effect dispatch recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x26];
    unsigned char subtype;
    unsigned char type;
    char unused_28[8];
    unsigned char flags;
};

struct effect_record {
    char unused_00[8];
    unsigned int kind;
};

struct type_definition {
    char unused_00[0x17];
    unsigned int actor_type;
    int actor_subtype;
    char unused_1b[6];
};

extern struct type_definition far type_table[];
extern void apply_type_matched_effect(struct actor_record far *actor,
                                      struct effect_record far *effect);

int apply_effect_if_type_matches(struct actor_record far *actor,
                                 struct effect_record far *effect)
{
    register unsigned int type;

    type = effect->kind & 0x7fff;
    if ((unsigned int)actor->type == type_table[type].actor_type &&
        ((type_table[type].actor_subtype >= 0 &&
          (unsigned int)actor->subtype == type_table[type].actor_subtype) ||
         type_table[type].actor_subtype < 0)) {
        actor->flags &= 0xfd;
        apply_type_matched_effect(actor, effect);
    }
    return 1;
}
