/* Accumulated effect-resistance check recovered from MAJIK.EXE. */

struct effect_record {
    struct effect_record far *next;
    char unused_04[0x0e];
    int amount;
};

struct status_record {
    char unused_00[9];
    unsigned char resistance_class;
};

struct actor_record {
    char unused_00[8];
    struct effect_record far *effects;
    char unused_0c[8];
    struct status_record far *status;
};

extern struct effect_record far *find_record_by_key_14(
    struct effect_record far *record, int kind);
extern int random_below();
extern int total_actor_effect();

int effect_resistance_succeeds(struct actor_record far *actor)
{
    struct effect_record far *effect;
    register int resistance;

    resistance = 0;
    effect = actor->effects;
    while (effect != 0) {
        effect = find_record_by_key_14(effect, 0x412);
        if (effect != 0)
            resistance += effect->amount;
        if (effect != 0)
            effect = effect->next;
    }

    effect = actor->effects;
    while (effect != 0) {
        effect = find_record_by_key_14(effect, 0x40e);
        if (effect != 0)
            resistance += effect->amount;
        if (effect != 0)
            effect = effect->next;
    }

    return random_below(100) <
           total_actor_effect(actor, 0x41b,
                           actor->status->resistance_class) + resistance;
}
