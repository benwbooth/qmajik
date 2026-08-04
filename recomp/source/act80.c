/* Kind-0x80 action gate recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x10];
    int kind;
};

struct value_record {
    char unused_00[0x12];
    int value;
};

#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * add_actor_record();
#else
extern void far * add_actor_record();
#endif
extern int create_event_record();

int apply_kind_80_action(struct actor_record far *actor,
                         struct value_record far *value)
{
    void far *effect;

    if (actor->kind == 0x80)
        return 1;
    effect = add_actor_record(actor, 0x8014, 0, value->value, 0, 0);
    create_event_record(10, 0, 0, actor, effect, 1, 0x2c, 0);
    return 0;
}
