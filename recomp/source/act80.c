/* Kind-0x80 action gate recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x10];
    int kind;
};

struct value_record {
    char unused_00[0x12];
    int value;
};

extern void far *create_actor_effect(struct actor_record far *actor,
                                     int kind, int zero,
                                     int value, int second_zero,
                                     int third_zero);
extern void queue_actor_effect(int delay, int first_zero, int second_zero,
                               struct actor_record far *actor,
                               void far *effect, int count,
                               int kind, int final_zero);

int apply_kind_80_action(struct actor_record far *actor,
                         struct value_record far *value)
{
    void far *effect;

    if (actor->kind == 0x80)
        return 1;
    effect = create_actor_effect(actor, 0x8014, 0, value->value, 0, 0);
    queue_actor_effect(10, 0, 0, actor, effect, 1, 0x2c, 0);
    return 0;
}
