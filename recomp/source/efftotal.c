/* Aggregate actor and carried-item effects recovered from MAJIK.EXE. */

struct effect_record {
    struct effect_record far *next;
    char unused_04[6];
    int handler;
    char unused_0c[2];
    int kind;
    char unused_10[2];
    int amount;
};

struct carried_item {
    struct carried_item far *next;
    char unused_04[16];
    struct effect_record far *effects;
};

struct actor_record {
    char unused_00[8];
    struct effect_record far *effects;
    char unused_0c[16];
    struct carried_item far * far *carried_slots;
};

typedef int (far *effect_handler)(struct actor_record far *actor,
                                  struct effect_record far *effect,
                                  int value);

extern unsigned char type_data_tail;
#define effect_handlers \
    ((effect_handler far *)(&type_data_tail + 1584U))

int total_actor_effect(struct actor_record far *actor, int kind, int value)
{
    int slot_index;
    int duplicate_first_slot;
    struct carried_item far *item;
    struct carried_item far * far *slot;
    struct effect_record far *effect;
    register int result;
    register int selected_kind;

    result = value;
    selected_kind = kind;

    effect = actor->effects;
    while (effect != 0) {
        if (effect->kind == selected_kind) {
            if (effect->handler != 0)
                result = effect_handlers[effect->handler](actor, effect,
                                                          result);
            else
                result += effect->amount;
        }
        effect = effect->next;
    }

    if (actor->carried_slots != 0 && actor->carried_slots[0] != 0 &&
        actor->carried_slots[0] == actor->carried_slots[1] &&
        (selected_kind == 0x409 || selected_kind == 0x408))
        duplicate_first_slot = 1;
    else
        duplicate_first_slot = 0;

    if (actor->carried_slots != 0) {
        slot = actor->carried_slots;
        for (slot_index = 0; slot_index < 16; slot_index++) {
            if ((selected_kind != 0x40a || slot_index >= 2) &&
                (!duplicate_first_slot || slot_index != 1)) {
                item = *slot;
                while (item != 0) {
                    effect = item->effects;
                    while (effect != 0) {
                        if (effect->kind == selected_kind) {
                            if (effect->handler != 0)
                                result = effect_handlers[effect->handler](
                                    actor, effect, result);
                            else
                                result += effect->amount;
                        }
                        effect = effect->next;
                    }
                    item = item->next;
                }
            }
            slot++;
        }
    }

    if (result < 3 && selected_kind != 0x418 && selected_kind != 0x409)
        result = 3;
    return result;
}
