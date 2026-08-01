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

extern int collision_underflow(struct collision_actor far *actor,
                               struct collision_source far *source);
extern struct collision_effect far *create_collision_effect(
    struct collision_actor far *actor, int kind, int first, int amount,
    int second, int third);
extern int collision_origin_row;
extern int collision_origin_column;
extern int collision_position_index(int row, int column);
extern void select_collision_position(int row, int column,
                                      int far *selected_row,
                                      int far *selected_column,
                                      int distance, int direction);
extern void far *create_collision_marker(int kind, int first, int packed,
                                         int second, int third);
extern void link_collision_marker(struct collision_effect far *effect,
                                  void far *marker);
extern void detach_collision_actor(struct collision_actor far *actor);
extern void apply_collision_effect(struct collision_actor far *actor,
                                   struct collision_effect far *effect);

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
    effect = create_collision_effect(
        actor, 0xb, 0,
        scaled_amount <= 0 ? 1 : scaled_amount, 0, 0);
    effect->flags |= 1;

    row_address = &selected_row;
    column_address = &selected_column;
    direction = collision_position_index(
        actor->row - collision_origin_row,
        actor->column - collision_origin_column);
    select_collision_position(actor->row, actor->column,
                              row_address, column_address,
                              scaled_amount / 10, direction);
    marker = create_collision_marker(
        0x3f, 0, selected_row << 8 | selected_column, 0, 0);
    link_collision_marker(effect, marker);

    selected_row = actor->row;
    selected_column = actor->column;
    detach_collision_actor(actor);
    actor->row = selected_row;
    actor->column = selected_column;
    apply_collision_effect(actor, effect);
    return 0;
}
