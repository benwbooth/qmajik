#include "gstate.h"
/* Escalating combat effect and reinforcement recovered from MAJIK.EXE. */

struct combat_stats {
    char unused_00[7];
    unsigned char resistance;
    char unused_08[8];
    int health;
};

struct combat_actor {
    struct combat_actor far *next;
    struct combat_actor far *previous;
    void far *records;
    char unused_0c[4];
    struct combat_actor far *target;
    struct combat_stats far *stats;
    char unused_18[0x0c];
    int turn;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char state_flags;
};

struct combat_source {
    char unused_00[0x12];
    int amount;
};

struct combat_cell {
    unsigned int definition;
    char unused_02[6];
};

struct combat_definition {
    char unused_00[8];
    int damage;
};

struct combat_record {
    char unused_00[4];
};

typedef struct combat_cell combat_row[50];

extern unsigned char actor_detach_error;
#define combat_map \
    (*(combat_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define combat_turn (*(int far *)(QMAJIK_GAME_DATA_BASE + 286U))
#define combat_actor_head \
    (*(struct combat_actor far * far *)(QMAJIK_GAME_DATA_BASE + 319U))
#define current_actor \
    (*(struct combat_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define combat_definitions \
    (*(struct combat_definition far * far * far *)&actor_detach_error)

#ifndef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
extern void apply_combat_record(struct combat_actor far *actor,
                                struct combat_record far *record);
#endif
extern int random_below(int upper);

char combat_resisted_message[] = "you avoid a pit trap";
char combat_initial_message[] = "you fall into a pit!";
char combat_second_message[] = "you hit spikes at the bottom!";
char combat_record_message[] = "you are stunned";
char combat_followup_message[] = "the spikes were poisoned!";
char combat_heavy_message[] = "a boulder falls on your head!";
char combat_reinforcement_message[] = "the trapkeeper arrives!";

int apply_escalating_combat_effect(struct combat_actor far *actor,
                                   struct combat_source far *source)
{
    struct combat_actor far *cursor;
    struct combat_actor far *new_actor;
    struct combat_definition far *definition;
    struct combat_record far *record;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;
    register int damage;

    if (rand() % 100 + source->amount <
        total_actor_effect(actor, 0x41e, actor->stats->resistance)) {
        write_message_line(combat_resisted_message);
        return 0;
    }

    definition = combat_definitions[
        combat_map[actor->row][actor->column].definition];
    damage = definition->damage;
    play_sound_effect(6);
    write_message_line(combat_initial_message);
    actor->stats->health -= damage;

    if (actor->stats->health < 0) {
        destroy_actor(actor);
        return 0;
    }

    actor->state_flags |= 0x40;
    create_event_record(0, actor, 0, 0, 0, 0,
                        damage * 30, 0x96, 0x40);

    if (damage < 5)
        return 1;
    if (damage > 5) {
        write_message_line(combat_second_message);
        actor->stats->health -= damage;
        if (actor->stats->health < 0) {
            destroy_actor(actor);
            return 1;
        }
    }

    if (damage > 10) {
        write_message_line(combat_record_message);
        record = create_word_record(0x801f, 0, damage, 0, 0);
        apply_combat_record(actor, record);
        recycle_node_chain(record);
    }

    if (damage > 15) {
        write_message_line(combat_followup_message);
        apply_poison(actor, source);
    }

    if (damage > 20) {
        write_message_line(combat_heavy_message);
        actor->stats->health -= damage;
        if (actor->stats->health < 0) {
            destroy_actor(actor);
            return 0;
        }
    }

    if (damage <= 25)
        return 0;

    write_message_line(combat_reinforcement_message);
    row_pointer = &row;
    column_pointer = &column;
    *row_pointer = actor->row;
    *column_pointer = actor->column;

    new_actor = 0;
    while (new_actor == 0) {
        new_actor = create_class_object(random_below(22) - 1,
                                        -1, -1, damage);
    }

    new_actor->target = current_actor;
    select_record_mode(new_actor, 1);
    new_actor->turn = combat_turn + 1;
    find_open_position(row_pointer, column_pointer);
    place_cell_payload(*row_pointer, *column_pointer, new_actor);

    cursor = new_actor;
    while (cursor->next != 0)
        cursor = cursor->next;
    cursor->next = combat_actor_head;
    if (combat_actor_head != 0)
        cursor->next->previous = cursor;
    combat_actor_head = new_actor;
    return 0;
}

#undef combat_definitions
#undef current_actor
#undef combat_actor_head
#undef combat_turn
#undef combat_map
