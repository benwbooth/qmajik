#include "gstate.h"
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

extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
#define spawn_shared \
    (*(struct spawn_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define spawn_terrain_definitions \
    (*(void far * far * far *)(&actor_detach_error + 4U))
extern int pick_map_target();
extern int write_message_line();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern struct spawn_actor far *create_spawn_actor(
    void far *kind, int variant, int strength);
#endif
extern int random_below(int limit);
extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();
extern int play_sound_effect();
extern int select_record_mode();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void prepare_spawn_coordinates(int far *column, int far *row);
#endif
extern int place_cell_payload();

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

#define timed_effect_shared \
    (*(struct timed_effect_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define timed_effect_text_buffer shared_message_buffer
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern struct class_object far *create_class_object();
#endif
extern int find_open_position();
extern int place_cell_payload();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
static char timed_effect_failed[] = "nothing arrives, WHEW!";
static char timed_effect_appears[] = "you feel the air displace";

int spawn_timed_context_effect(void)
{
    struct timed_effect_record far *record;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;

    record = create_class_object(7, -1, -1, random_below(10) + 0x14);
    if (record == 0) {
        strcpy(timed_effect_text_buffer, timed_effect_failed);
        write_message_line(timed_effect_text_buffer);
        goto finished;
    }

    if (path_reaches_coordinate(
            timed_effect_shared.focus,
            timed_effect_shared.context->row,
            timed_effect_shared.context->column) != 0)
        write_message_line(timed_effect_appears);

    row_pointer = &row;
    column_pointer = &column;
    *row_pointer = timed_effect_shared.context->row;
    *column_pointer = timed_effect_shared.context->column;
    find_open_position(row_pointer, column_pointer);

    select_record_mode(record, 1);
    record->turn_counter =
        actor_minimum_value(record) + timed_effect_shared.current_turn;
    if (timed_effect_shared.context != timed_effect_shared.focus)
        timed_effect_shared.context->turn_counter +=
            actor_minimum_value(timed_effect_shared.context);

    place_cell_payload(*row_pointer, *column_pointer, record);
    record->next = timed_effect_shared.effect_head;
    if (timed_effect_shared.effect_head != 0)
        record->next->previous = record;
    timed_effect_shared.effect_head = record;

finished:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x0f48
#ifdef QMAJIK_NATIVE_DATA_C0F48
#define missing_spawn_terrain_message ((char near *)&nd004 + 17381)
#else
static char missing_spawn_terrain_message[] = "missing spawn terrain";
#endif

int populate_actors(kind, strength, requested, column_argument, row_argument)
void far *kind;
int strength;
int requested;
int column_argument;
int row_argument;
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
            pick_map_target(spawn_shared.focus_actor,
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
                write_message_line(missing_spawn_terrain_message);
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
            if (random_below(100) < 51) {
                if ((related = find_record_by_key_8(
                         created->related_records, 0x8095)) != 0)
                    remove_actor_effect_chain(created, related);
            }
            play_sound_effect(13);
            select_record_mode(created, 1);
            created->scheduled_turn = spawn_shared.current_turn + 2;
            created->terrain = spawn_shared.active_actor->terrain;
            prepare_spawn_coordinates(column_address, row_address);
            created->next = spawn_shared.actor_head;
            if (spawn_shared.actor_head != 0)
                created->next->previous = created;
            spawn_shared.actor_head = created;
            place_cell_payload(*column_address, *row_address, created);
        }
        index++;
    }
    return 1;
}
#endif
