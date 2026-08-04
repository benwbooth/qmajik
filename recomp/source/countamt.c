/* Actor and equipment effect-total calculation recovered from MAJIK.EXE. */

struct effect_record {
    struct effect_record far *next;
    char unused_04[0x0e];
    int amount;
};

struct item_record {
    struct item_record far *next;
    char unused_04[0x10];
    struct effect_record far *effects;
};

struct actor_record {
    char unused_00[8];
    struct effect_record far *effects;
    char unused_0c[0x10];
    struct item_record far * far *equipment;
};

#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * find_record_by_key_8();
#else
extern void far * find_record_by_key_8();
#endif

int count_effect_amount(struct actor_record far *actor, int kind)
{
    struct item_record far *item;
    struct item_record far * far *slot;
    struct effect_record far *effect;
    int index;
    register int total;
    register int wanted_kind;

    wanted_kind = kind;
    total = 0;
    effect = find_record_by_key_8(actor->effects, wanted_kind);
    while (effect != 0) {
        total += effect->amount;
        effect = effect->next;
        effect = find_record_by_key_8(effect, wanted_kind);
    }

    if (actor->equipment != 0) {
        slot = actor->equipment;
        for (index = 0; index < 16; ++index) {
            item = *slot;
            while (item != 0) {
                effect = find_record_by_key_8(item->effects, wanted_kind);
                while (effect != 0) {
                    total += effect->amount;
                    effect = effect->next;
                    effect = find_record_by_key_8(effect, wanted_kind);
                }
                item = item->next;
            }
            ++slot;
        }
    }
    total = total > 100 ? 100 : total;
    return total;
}
