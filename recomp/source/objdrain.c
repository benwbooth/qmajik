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

extern struct shared_map_state_record shared_map_state;
extern struct actor_record far * far *actor_table;
extern void display_message(char far *message);
extern int random_actor_damage(int first, int second, int limit);
extern void remove_actor(struct actor_record far *actor);
extern void apply_followup_effect(struct actor_record far *actor,
                                  struct source_effect far *source);

char object_missing_message[] = "nothing is there";
char object_self_message[] = "you are struck";
char object_other_message[] = "the target is struck";

int drain_positioned_actor(struct position_record far *position,
                           struct source_effect far *source)
{
    struct actor_record far *actor;

    actor = actor_table[
        shared_map_state.map_cells[position->row][position->column]
            .actor_index];
    if (actor == 0) {
        display_message(object_missing_message);
        return 0;
    }
    if (shared_map_state.current_actor == actor)
        display_message(object_self_message);
    else
        display_message(object_other_message);

    actor->status->vitality -= random_actor_damage(1, 1, 10);
    if (actor->status->vitality < 0) {
        remove_actor(actor);
        return 1;
    }
    if (source->amount > actor->resistance)
        apply_followup_effect(actor, source);
    return 0;
}
