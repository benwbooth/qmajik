/* Definition-scaled 0x406 effect creation recovered from MAJIK.EXE. */

struct effect406_status {
    char unused_00[6];
    unsigned char first_power;
    unsigned char second_power;
};

struct effect406_actor {
    char unused_00[0x14];
    struct effect406_status far *status;
};

struct effect406_source {
    char unused_00[0x0c];
    unsigned char divisor;
    unsigned char row;
    unsigned char column;
};

struct effect406_record {
    char unused_00[0x0c];
    unsigned int flags;
};

#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int effect406_actor_value(struct effect406_actor far *actor,
                                 int kind, int power);
#endif
extern int random_below();
extern int place_map_object();
extern void far * add_actor_record();
extern void far * create_word_record();
extern int insert_node_after();
extern int projectile_fly_to_target();

int create_effect406(struct effect406_actor far *actor,
                     struct effect406_source far *source,
                     register int row, register int column)
{
    struct effect406_record far *effect;
    void far *marker;
    int first_value;
    int amount;
    int divisor;
    int second_value;

    first_value = effect406_actor_value(actor, 0x406,
                                        actor->status->first_power);
    amount = first_value / 6 * 100;
    divisor = source->divisor;
    if (divisor == 0)
        divisor = 10;
    if (divisor > 10)
        amount = amount / divisor;

    if (amount <= 0) {
        place_map_object(source->row, source->column, source);
    } else {
        second_value = effect406_actor_value(actor, 0x41e,
                                             actor->status->second_power);
        if (random_below(100) > second_value * 3 + 4) {
            row = row + 2 - random_below(3);
            row = row < 1 ? 1 : row;
            row = row > 98 ? 98 : row;
            column = column + 2 - random_below(3);
            column = column < 1 ? 1 : column;
            column = column > 48 ? 48 : column;
        }

        effect = add_actor_record(source, 0xb, 0, amount, 0, 0);
        effect->flags |= 1;
        marker = create_word_record(0x3f, 0,
                                         row << 8 | column, 0, 0);
        insert_node_after(effect, marker);
        projectile_fly_to_target(source, effect);
    }
    return 0;
}
