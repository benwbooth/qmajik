#include "gstate.h"
/* Positioned-object vitality action recovered from MAJIK.EXE. */

struct actor_status {
    char unused_00[0x10];
    int vitality;
};

struct actor_record {
    char unused_00[0x14];
    struct actor_status far *status;
    char unused_18[0x10];
    unsigned char resistance;
};

struct position_record {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct source_effect {
    char unused_00[0x12];
    int amount;
};

struct map_cell {
    char unused_00[2];
    int actor_index;
    char unused_04[4];
};

typedef struct map_cell map_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
    char unused_010c[0x37];
    struct actor_record far *current_actor;
};

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
#define actor_table \
    (*(struct actor_record far * far * far *)(&actor_detach_error + 4U))
extern int write_message_line();
extern int add_random_rolls(int first, int second, int limit);
extern void far *destroy_actor();
extern int apply_poison_damage();

#ifndef QMAJIK_NATIVE_DATA_STAT
char object_missing_message[] = "sd1";
char object_self_message[] = "you ate the spoiled food!";
char object_other_message[] = "it ate the spoiled food!";
#endif

int drain_positioned_actor(struct position_record far *position,
                           struct source_effect far *source)
{
    struct actor_record far *actor;

    actor = actor_table[
        shared_map_state.map_cells[position->row][position->column]
            .actor_index];
    if (actor == 0) {
        write_message_line(object_missing_message);
        return 0;
    }
    if (shared_map_state.current_actor == actor)
        write_message_line(object_self_message);
    else
        write_message_line(object_other_message);

    actor->status->vitality -= add_random_rolls(1, 1, 10);
    if (actor->status->vitality < 0) {
        destroy_actor(actor);
        return 1;
    }
    if (source->amount > actor->resistance)
        apply_poison_damage(actor, source);
    return 0;
}
