/* Damage and age-scaled displacement effect recovered from MAJIK.EXE. */

struct age_stats {
    char unused_00[0x10];
    int current_value;
};

struct age_actor {
    char unused_00[0x14];
    struct age_stats far *stats;
    char unused_18[0x12];
    unsigned char age;
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct age_source {
    char unused_00[0x12];
    int strength;
};

struct age_effect {
    char unused_00[0x0c];
    unsigned int flags;
};

struct age_shared_state {
    char unused_0000[0x143];
    struct age_actor far *focus_actor;
};

extern struct age_shared_state age_shared;
extern int age_origin_row;
extern int age_origin_column;
extern void show_age_message(char far *message);
extern int age_resistance(struct age_actor far *actor, int kind);
extern void initialize_age_actor(struct age_actor far *actor, int enabled);
extern void kill_age_actor(struct age_actor far *actor);
extern struct age_effect far *create_age_effect(
    struct age_actor far *actor, int kind, int first, int magnitude,
    int second, int third);
extern int age_direction(int row_difference, int column_difference);
extern void choose_age_displacement(unsigned int row, unsigned int column,
                                    unsigned int far *new_row,
                                    unsigned int far *new_column,
                                    int distance, int direction);
extern void far *create_age_position_record(
    int kind, int first, unsigned int position, int second, int third);
extern void link_age_position_record(struct age_effect far *effect,
                                     void far *position);
extern void finish_age_effect(struct age_actor far *actor,
                              struct age_effect far *effect);

static char focus_age_damage_message[] = "focus age damage";
static char initialized_age_actor_message[] = "age actor initialized";
static char displaced_age_actor_message[] = "age actor displaced";
static char stationary_age_actor_message[] = "age actor stationary";

int apply_age_displacement(struct age_actor far *actor,
                           struct age_source far *source)
{
    unsigned int far *row_address;
    unsigned int far *column_address;
    unsigned int row;
    unsigned int column;
    int base;
    struct age_effect far *effect;
    void far *position;
    int direction;
    int resistance;
    register int magnitude;
    register int damage;

    if (age_shared.focus_actor == actor)
        show_age_message(focus_age_damage_message);

    damage = source->strength;
    resistance = age_resistance(actor, 0x1d);
    if (age_shared.focus_actor != actor)
        resistance *= 3;
    resistance = resistance > 90 ? 90 : resistance;
    damage -= damage * resistance / 100;
    damage = damage < 0 ? 0 : damage;
    actor->stats->current_value -= damage;
    if ((actor->flags & 4) != 0) {
        initialize_age_actor(actor, 1);
        show_age_message(initialized_age_actor_message);
    }
    if (actor->stats->current_value < 0) {
        kill_age_actor(actor);
        return 1;
    }

    base = source->strength / 4;
    if (actor->age < 20)
        magnitude = base * 20 + 20;
    else if (actor->age < 50)
        magnitude = base * 20;
    else if (actor->age < 100)
        magnitude = base * 20 - 20;
    else if (actor->age < 175)
        magnitude = base * 20 - 40;
    else if (actor->age < 250)
        magnitude = base * 20 - 60;
    else
        magnitude = 0;

    if (magnitude > 0) {
        effect = create_age_effect(actor, 0x0b, 0, magnitude, 0, 0);
        effect->flags |= 1;
        row_address = &row;
        column_address = &column;
        direction = age_direction(actor->row - age_origin_row,
                                  actor->column - age_origin_column);
        choose_age_displacement(actor->row, actor->column,
                                row_address, column_address,
                                magnitude / 10, direction);
        position = create_age_position_record(
            0x3f, 0, (row << 8) | column, 0, 0);
        link_age_position_record(effect, position);
        row = actor->row;
        column = actor->column;
        if (age_shared.focus_actor == actor) {
            if (actor->row != row && actor->column != column)
                show_age_message(displaced_age_actor_message);
            else
                show_age_message(stationary_age_actor_message);
        }
        finish_age_effect(actor, effect);
    }
    return 0;
}
