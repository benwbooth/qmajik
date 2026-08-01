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

extern int effect406_actor_value(struct effect406_actor far *actor,
                                 int kind, int power);
extern int random_effect406_below(int limit);
extern void move_effect406_source(int row, int column,
                                  struct effect406_source far *source);
extern struct effect406_record far *create_effect406_record(
    struct effect406_source far *source, int kind, int first,
    int amount, int second, int third);
extern void far *create_effect406_marker(int kind, int first, int packed,
                                         int second, int third);
extern void attach_effect406_marker(struct effect406_record far *effect,
                                    void far *marker);
extern void apply_effect406_record(struct effect406_source far *source,
                                   struct effect406_record far *effect);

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
        move_effect406_source(source->row, source->column, source);
    } else {
        second_value = effect406_actor_value(actor, 0x41e,
                                             actor->status->second_power);
        if (random_effect406_below(100) > second_value * 3 + 4) {
            row = row + 2 - random_effect406_below(3);
            row = row < 1 ? 1 : row;
            row = row > 98 ? 98 : row;
            column = column + 2 - random_effect406_below(3);
            column = column < 1 ? 1 : column;
            column = column > 48 ? 48 : column;
        }

        effect = create_effect406_record(source, 0xb, 0, amount, 0, 0);
        effect->flags |= 1;
        marker = create_effect406_marker(0x3f, 0,
                                         row << 8 | column, 0, 0);
        attach_effect406_marker(effect, marker);
        apply_effect406_record(source, effect);
    }
    return 0;
}
