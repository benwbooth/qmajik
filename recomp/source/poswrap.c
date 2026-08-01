/* Adjacent coordinate/effect wrappers recovered from MAJIK.EXE. */

struct compact_position {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct actor_position {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct effect_record {
    char unused_00[8];
    unsigned int kind;
    char unused_0a[8];
    int amount;
};

struct type_definition {
    char unused_00[3];
    unsigned char divisor;
    char unused_04[29];
};

extern struct type_definition type_table[];
extern void apply_positioned_amount(struct effect_record far *effect,
                                    int amount, int row, int column);
extern void apply_coordinate_pair(int first, int second,
                                  int row, int column);

int apply_effect_at_compact_position(struct compact_position far *position,
                                     struct effect_record far *effect)
{
    apply_positioned_amount(
        effect,
        effect->amount /
                ((struct type_definition near *)type_table)
                    [effect->kind & 0x7fff].divisor +
            1,
        position->row, position->column);
    return 0;
}

int apply_pair_at_actor_position(struct actor_position far *actor,
                                 int first, int second)
{
    apply_coordinate_pair(first, second, actor->row, actor->column);
    return 1;
}

int apply_effect_at_actor_position(struct actor_position far *actor,
                                   struct effect_record far *effect)
{
    apply_positioned_amount(
        effect,
        effect->amount /
                ((struct type_definition near *)type_table)
                    [effect->kind & 0x7fff].divisor +
            1,
        actor->row, actor->column);
    return 1;
}

int apply_pair_at_compact_position(struct compact_position far *position,
                                   int first, int second)
{
    apply_coordinate_pair(first, second, position->row, position->column);
    return 0;
}
