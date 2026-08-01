/* Small record-effect routines recovered from MAJIK.EXE. */

extern void far * far active_record;
extern void show_text(char far *text);

char message_0432[] = "";
char message_048f[] = "";

struct charge_meter {
    char unused[0x12];
    unsigned char maximum;
    unsigned char current;
};

struct effect_owner {
    char unused[0x14];
    struct charge_meter far *meter;
};

struct effect_value {
    char unused[0x12];
    int value;
};

int add_scaled_charge(struct effect_owner far *owner,
                      struct effect_value far *effect)
{
    owner->meter->current += owner->meter->maximum * effect->value / 30;
    owner->meter->current =
        owner->meter->current > owner->meter->maximum
            ? owner->meter->maximum
            : owner->meter->current;
    if (active_record == owner)
        show_text(message_0432);
    return 0;
}

struct effect_node {
    struct effect_node far *next;
    char unused[4];
    unsigned flags;
    char unused_10[8];
    int value;
};

struct effect_list_owner {
    char unused[0x14];
    struct effect_node far *effects;
};

extern void apply_effect_node(struct effect_list_owner far *owner,
                              struct effect_node far *effect);

int consume_eligible_effect(struct effect_list_owner far *owner,
                            struct effect_value far *threshold)
{
    struct effect_node far *effect;

    effect = owner->effects;
    while (effect != 0) {
        if ((effect->flags & 0x8000) != 0 &&
            effect->value <= threshold->value) {
            apply_effect_node(owner, effect);
            show_text(message_048f);
            break;
        }
        effect = effect->next;
    }
    return 1;
}
