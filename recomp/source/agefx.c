#include "gstate.h"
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

#define age_shared \
    (*(struct age_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char type_data_tail;
#define age_origin_row \
    (*(int far *)(&type_data_tail + 2368U))
#define age_origin_column \
    (*(int far *)(&type_data_tail + 2370U))
extern int write_message_line();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int age_resistance(struct age_actor far *actor, int kind);
#endif
extern int select_record_mode();
extern void far * destroy_actor();
extern void far * create_at_head_8();
extern int direction_from_delta();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void choose_age_displacement(unsigned int row, unsigned int column,
                                    unsigned int far *new_row,
                                    unsigned int far *new_column,
                                    int distance, int direction);
#endif
extern void far * create_word_record();
extern int insert_node_after();
extern int move_actor_along_line();

static char focus_age_damage_message[] = "you are seized tightly!";
#define initialized_age_actor_message focus_age_damage_message
static char displaced_age_actor_message[] =
    "an unseen hand throws you across the room!";
static char stationary_age_actor_message[] =
    "an unseen hand shakes you around";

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
        write_message_line(focus_age_damage_message);

    damage = source->strength;
    resistance = age_resistance(actor, 0x1d);
    if (age_shared.focus_actor != actor)
        resistance *= 3;
    resistance = resistance > 90 ? 90 : resistance;
    damage -= damage * resistance / 100;
    damage = damage < 0 ? 0 : damage;
    actor->stats->current_value -= damage;
    if ((actor->flags & 4) != 0) {
        select_record_mode(actor, 1);
        write_message_line(spellcast_interrupted);
    }
    if (actor->stats->current_value < 0) {
        destroy_actor(actor);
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
        effect = create_at_head_8(actor, 0x0b, 0, magnitude, 0, 0);
        effect->flags |= 1;
        row_address = &row;
        column_address = &column;
        direction = direction_from_delta(actor->row - age_origin_row,
                                  actor->column - age_origin_column);
        choose_age_displacement(actor->row, actor->column,
                                row_address, column_address,
                                magnitude / 10, direction);
        position = create_word_record(
            0x3f, 0, (row << 8) | column, 0, 0);
        insert_node_after(effect, position);
        row = actor->row;
        column = actor->column;
        if (age_shared.focus_actor == actor) {
            if (actor->row != row && actor->column != column)
                write_message_line(displaced_age_actor_message);
            else
                write_message_line(stationary_age_actor_message);
        }
        move_actor_along_line(actor, effect);
    }
    return 0;
}
