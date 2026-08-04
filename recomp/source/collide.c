/* Collision-scaled actor effect recovered from MAJIK.EXE. */

struct collision_actor {
    char unused_00[0x0a];
    unsigned char ward;
    char unused_0b;
    unsigned char defense;
    unsigned char row;
    unsigned char column;
    char unused_0f;
    int kind;
};

struct collision_source {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int amount;
};

struct collision_effect {
    char unused_00[0x0c];
    unsigned int flags;
};

#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int collision_underflow(struct collision_actor far *actor,
                               struct collision_source far *source);
#endif
extern void far * add_actor_record();
extern unsigned char type_data_tail;
#define collision_origin_row \
    (*(int far *)(&type_data_tail + 2368U))
#define collision_origin_column \
    (*(int far *)(&type_data_tail + 2370U))
extern int direction_from_delta();
extern int offset_position();
extern void far * create_word_record();
extern int insert_node_after();
extern int detach_object_chain();
extern int projectile_fly_to_target();

int process_collision_effect(struct collision_actor far *actor,
                             struct collision_source far *source)
{
    int far *row_address;
    int far *column_address;
    int selected_row;
    int selected_column;
    struct collision_effect far *effect;
    void far *marker;
    int damage;
    int direction;
    register int scaled_amount;
    register int divisor;

    if (actor->kind == 0x80 || source->kind == 0x80)
        return 1;

    damage = source->amount;
    actor->ward -= (unsigned char)damage;
    if (actor->ward < 0) {
        collision_underflow(actor, source);
        return 1;
    }

    divisor = actor->defense;
    if (divisor <= 0)
        divisor = 10;
    scaled_amount = source->amount * 10 / divisor;
    effect = add_actor_record(
        actor, 0xb, 0,
        scaled_amount <= 0 ? 1 : scaled_amount, 0, 0);
    effect->flags |= 1;

    row_address = &selected_row;
    column_address = &selected_column;
    direction = direction_from_delta(
        actor->row - collision_origin_row,
        actor->column - collision_origin_column);
    offset_position(actor->row, actor->column,
                              row_address, column_address,
                              scaled_amount / 10, direction);
    marker = create_word_record(
        0x3f, 0, selected_row << 8 | selected_column, 0, 0);
    insert_node_after(effect, marker);

    selected_row = actor->row;
    selected_column = actor->column;
    detach_object_chain(actor);
    actor->row = selected_row;
    actor->column = selected_column;
    projectile_fly_to_target(actor, effect);
    return 0;
}
