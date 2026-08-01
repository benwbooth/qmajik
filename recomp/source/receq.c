/* Record and effect-chain equality test recovered from MAJIK.EXE. */

struct effect_record {
    struct effect_record far *next;
    char unused_04[4];
    int kind;
    int first_value;
    int second_value;
    int third_value;
    int fourth_value;
    int amount;
};

struct comparable_record {
    char unused_00[0x0b];
    unsigned char group;
    char unused_0c[3];
    unsigned char first_byte;
    int word_value;
    unsigned char second_byte;
    unsigned char type;
    struct effect_record far *effects;
};

extern struct effect_record far *find_record(
    struct effect_record far *record, int kind);

int records_are_different(struct comparable_record far *first,
                          struct comparable_record far *second)
{
    struct effect_record far *effect;
    struct effect_record far *matching;

    if (first->group == second->group &&
        first->type == second->type &&
        first->first_byte == second->first_byte &&
        first->word_value == second->word_value &&
        first->second_byte == second->second_byte) {
        effect = first->effects;
        while (effect != 0) {
            if (effect->kind != 10) {
                matching = find_record(second->effects, effect->kind);
                if (matching == 0 ||
                    effect->first_value != matching->first_value ||
                    effect->second_value != matching->second_value ||
                    effect->third_value != matching->third_value ||
                    effect->fourth_value != matching->fourth_value ||
                    (effect->kind == 4 && effect->amount != matching->amount))
                    return 1;
            }
            if (effect != 0)
                effect = effect->next;
        }
        return 0;
    }
    return 1;
}
