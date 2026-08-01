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

extern combat_row far * far combat_map;
extern struct combat_definition far * far * far combat_definitions;
extern struct combat_actor far * far current_actor;
extern struct combat_actor far * far combat_actor_head;
extern int far combat_turn;

extern int combat_random(void);
extern int calculate_combat_resistance(struct combat_actor far *actor,
                                       int kind, int value);
extern void display_combat_message(char far *message);
extern void select_combat_mode(int mode);
extern void create_combat_status(int first,
                                 struct combat_actor far *actor,
                                 int second, int third, int fourth,
                                 int fifth, int amount, int kind,
                                 int flags);
extern void kill_combat_actor(struct combat_actor far *actor);
extern struct combat_record far *create_combat_record(
    int kind, int first, int amount, int third, int fourth);
extern void apply_combat_record(struct combat_actor far *actor,
                                struct combat_record far *record);
extern void release_combat_record(struct combat_record far *record);
extern void apply_combat_followup(struct combat_actor far *actor,
                                  struct combat_source far *source);
extern int random_below(int upper);
extern struct combat_actor far *create_combat_actor(
    int kind, int first, int second, int level);
extern void repair_combat_display(struct combat_actor far *actor,
                                  int enabled);
extern void choose_combat_position(int far *row, int far *column);
extern void place_combat_actor(int row, int column,
                               struct combat_actor far *actor);

char combat_resisted_message[1] = {0};
char combat_initial_message[1] = {0};
char combat_second_message[1] = {0};
char combat_record_message[1] = {0};
char combat_followup_message[1] = {0};
char combat_heavy_message[1] = {0};
char combat_reinforcement_message[1] = {0};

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

    if (combat_random() % 100 + source->amount <
        calculate_combat_resistance(actor, 0x41e,
                                    actor->stats->resistance)) {
        display_combat_message(combat_resisted_message);
        return 0;
    }

    definition = combat_definitions[
        combat_map[actor->row][actor->column].definition];
    damage = definition->damage;
    select_combat_mode(6);
    display_combat_message(combat_initial_message);
    actor->stats->health -= damage;

    if (actor->stats->health < 0) {
        kill_combat_actor(actor);
        return 0;
    }

    actor->state_flags |= 0x40;
    create_combat_status(0, actor, 0, 0, 0, 0,
                         damage * 30, 0x96, 0x40);

    if (damage < 5)
        return 1;
    if (damage > 5) {
        display_combat_message(combat_second_message);
        actor->stats->health -= damage;
        if (actor->stats->health < 0) {
            kill_combat_actor(actor);
            return 1;
        }
    }

    if (damage > 10) {
        display_combat_message(combat_record_message);
        record = create_combat_record(0x801f, 0, damage, 0, 0);
        apply_combat_record(actor, record);
        release_combat_record(record);
    }

    if (damage > 15) {
        display_combat_message(combat_followup_message);
        apply_combat_followup(actor, source);
    }

    if (damage > 20) {
        display_combat_message(combat_heavy_message);
        actor->stats->health -= damage;
        if (actor->stats->health < 0) {
            kill_combat_actor(actor);
            return 0;
        }
    }

    if (damage <= 25)
        return 0;

    display_combat_message(combat_reinforcement_message);
    row_pointer = &row;
    column_pointer = &column;
    *row_pointer = actor->row;
    *column_pointer = actor->column;

    new_actor = 0;
    while (new_actor == 0) {
        new_actor = create_combat_actor(random_below(22) - 1,
                                        -1, -1, damage);
    }

    new_actor->target = current_actor;
    repair_combat_display(new_actor, 1);
    new_actor->turn = combat_turn + 1;
    choose_combat_position(row_pointer, column_pointer);
    place_combat_actor(*row_pointer, *column_pointer, new_actor);

    cursor = new_actor;
    while (cursor->next != 0)
        cursor = cursor->next;
    cursor->next = combat_actor_head;
    if (combat_actor_head != 0)
        cursor->next->previous = cursor;
    combat_actor_head = new_actor;
    return 0;
}
