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

extern struct effect_record far *find_kind_record(
    struct effect_record far *record, int kind);
extern int random_below(int limit);
extern int evaluate_target(struct actor_record far *actor,
                           int kind, int class_value);

int effect_resistance_succeeds(struct actor_record far *actor)
{
    struct effect_record far *effect;
    register int resistance;

    resistance = 0;
    effect = actor->effects;
    while (effect != 0) {
        effect = find_kind_record(effect, 0x412);
        if (effect != 0)
            resistance += effect->amount;
        if (effect != 0)
            effect = effect->next;
    }

    effect = actor->effects;
    while (effect != 0) {
        effect = find_kind_record(effect, 0x40e);
        if (effect != 0)
            resistance += effect->amount;
        if (effect != 0)
            effect = effect->next;
    }

    return random_below(100) <
           evaluate_target(actor, 0x41b,
                           actor->status->resistance_class) + resistance;
}
