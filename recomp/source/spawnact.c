/* Actor population and placement recovered from MAJIK.EXE. */

struct spawn_actor {
    struct spawn_actor far *next;
    struct spawn_actor far *previous;
    void far *related_records;
    char unused_0c[4];
    void far *terrain;
    char unused_14[0x10];
    int scheduled_turn;
};

struct spawn_cell {
    char unused_00[2];
    unsigned int terrain_index;
    char unused_04[4];
};

typedef struct spawn_cell spawn_row[50];

struct spawn_shared_state {
    char unused_0000[0x108];
    spawn_row far *map;
    char unused_010c[0x12];
    int current_turn;
    char unused_0120[0x15];
    struct spawn_actor far *active_actor;
    char unused_0139[6];
    struct spawn_actor far *actor_head;
    struct spawn_actor far *focus_actor;
};

extern struct spawn_shared_state spawn_shared;
extern void far * far *spawn_terrain_definitions;
extern void choose_spawn_coordinates(struct spawn_actor far *actor,
                                     int far *column, int far *row);
extern void show_spawn_message(char far *message);
extern struct spawn_actor far *create_spawn_actor(
    void far *kind, int variant, int strength);
extern int spawn_random(int limit);
extern void far *find_spawn_related(void far *records, unsigned int kind);
extern void apply_spawn_related(struct spawn_actor far *actor,
                                void far *record);
extern void set_spawn_mode(int mode);
extern void initialize_spawn_actor(struct spawn_actor far *actor, int enabled);
extern void prepare_spawn_coordinates(int far *column, int far *row);
extern void place_spawn_actor(int column, int row,
                              struct spawn_actor far *actor);

struct timed_effect_record {
    struct timed_effect_record far *next;
    struct timed_effect_record far *previous;
    char unused_08[0x1c];
    int turn_counter;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct timed_effect_shared_state {
    char unused_0000[0x11e];
    int current_turn;
    char unused_0120[0x15];
    struct timed_effect_record far *context;
    char unused_0139[6];
    struct timed_effect_record far *effect_head;
    struct timed_effect_record far *focus;
};

extern struct timed_effect_shared_state timed_effect_shared;
extern char far timed_effect_text_buffer[];
extern struct timed_effect_record far *allocate_timed_effect(
    int kind, int row, int column, int lifetime);
extern void copy_timed_effect_text(char far *destination, char far *source);
extern int timed_effect_line_of_sight(
    struct timed_effect_record far *focus, int row, int column);
extern void clamp_timed_effect_position(int far *row, int far *column);
extern void set_timed_effect_state(struct timed_effect_record far *record,
                                   int state);
extern int timed_effect_attribute(struct timed_effect_record far *record);
extern void place_timed_effect(int row, int column,
                               struct timed_effect_record far *record);

static char timed_effect_failed[] = "nothing happens";
static char timed_effect_appears[] = "an effect appears";

int spawn_timed_context_effect(void)
{
    struct timed_effect_record far *record;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;

    record = allocate_timed_effect(7, -1, -1, spawn_random(10) + 0x14);
    if (record == 0) {
        copy_timed_effect_text(timed_effect_text_buffer, timed_effect_failed);
        show_spawn_message(timed_effect_text_buffer);
        goto finished;
    }

    if (timed_effect_line_of_sight(
            timed_effect_shared.focus,
            timed_effect_shared.context->row,
            timed_effect_shared.context->column) != 0)
        show_spawn_message(timed_effect_appears);

    row_pointer = &row;
    column_pointer = &column;
    *row_pointer = timed_effect_shared.context->row;
    *column_pointer = timed_effect_shared.context->column;
    clamp_timed_effect_position(row_pointer, column_pointer);

    set_timed_effect_state(record, 1);
    record->turn_counter =
        timed_effect_attribute(record) + timed_effect_shared.current_turn;
    if (timed_effect_shared.context != timed_effect_shared.focus)
        timed_effect_shared.context->turn_counter +=
            timed_effect_attribute(timed_effect_shared.context);

    place_timed_effect(*row_pointer, *column_pointer, record);
    record->next = timed_effect_shared.effect_head;
    if (timed_effect_shared.effect_head != 0)
        record->next->previous = record;
    timed_effect_shared.effect_head = record;

finished:
    return 1;
}

static char missing_spawn_terrain_message[] = "missing spawn terrain";

int populate_actors(void far *kind, int strength, int requested,
                    int column_argument, int row_argument)
{
    int far *column_address;
    int far *row_address;
    int column;
    int row;
    struct spawn_actor far *created;
    struct spawn_actor far *scan;
    void far *related;
    register int count;
    register int index;

    count = requested;
    column_address = &column;
    row_address = &row;
    column = column_argument;
    row = row_argument;

    if (count < 0) {
        count = 0;
        scan = spawn_shared.actor_head;
        while (scan != 0) {
            count++;
            scan = scan->next;
        }
        count = 50 - count;
        count = strength / 6 < count ? strength / 6 : count;
        if (count <= 0)
            return 0;

        if (spawn_shared.active_actor == spawn_shared.focus_actor) {
            choose_spawn_coordinates(spawn_shared.focus_actor,
                                     column_address, row_address);
            if (spawn_terrain_definitions
                    [spawn_shared.map[*column_address]
                         [*row_address].terrain_index] != 0) {
                spawn_shared.focus_actor->terrain =
                    spawn_terrain_definitions
                        [spawn_shared.map[*column_address]
                             [*row_address].terrain_index];
            }
            else {
                show_spawn_message(missing_spawn_terrain_message);
                return 0;
            }
        }
    }
    else {
        column = column_argument;
        row = row_argument;
    }

    index = 0;
    while (index < count) {
        created = create_spawn_actor(kind, -1, strength);
        if (created != 0) {
            if (spawn_random(100) < 51) {
                if ((related = find_spawn_related(
                         created->related_records, 0x8095)) != 0)
                    apply_spawn_related(created, related);
            }
            set_spawn_mode(13);
            initialize_spawn_actor(created, 1);
            created->scheduled_turn = spawn_shared.current_turn + 2;
            created->terrain = spawn_shared.active_actor->terrain;
            prepare_spawn_coordinates(column_address, row_address);
            created->next = spawn_shared.actor_head;
            if (spawn_shared.actor_head != 0)
                created->next->previous = created;
            spawn_shared.actor_head = created;
            place_spawn_actor(*column_address, *row_address, created);
        }
        index++;
    }
    return 1;
}
