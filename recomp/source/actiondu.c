#include "gstate.h"
/* Uppercase-D trap-disarming action recovered from MAJIK.EXE. */

struct disarm_record {
    struct disarm_record far *next;
    struct disarm_record far *linked;
    int kind;
    char unused_000a[2];
    unsigned int flags;
    char unused_000e[4];
    int amount;
};

struct disarm_item {
    struct disarm_item far *next;
    struct disarm_item far *previous;
    int kind;
    char unused_000a[6];
    unsigned int flags;
    unsigned char type;
    unsigned char category;
    struct disarm_record far *records;
};

struct disarm_stats {
    char unused_0000[7];
    unsigned char resistance;
};

struct disarm_actor {
    char unused_0000[8];
    struct disarm_record far *effects;
    char unused_000c[8];
    struct disarm_stats far *stats;
    char unused_0018[0x0c];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    unsigned char actor_flags;
    char unused_002e[2];
    unsigned char state_flags;
};

struct disarm_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct disarm_map_cell disarm_map_row[50];

struct disarm_shared_state {
    char unused_0000[0x10];
    int direction_columns[10];
    int direction_rows[10];
    char unused_0038[0xd0];
    disarm_map_row far *map;
    char unused_010c[0x37];
    struct disarm_actor far *current_actor;
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
#define disarm_column_delta ((int far *)(&nd000a - 20))
#define disarm_row_delta ((int far *)(&nd000a))
#define disarm_map \
    (*(disarm_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define disarm_current_actor \
    (*(struct disarm_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define special_object_lists \
    (*(struct disarm_item far * far * far *)&actor_detach_error)
extern char far *action_blocked_message;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))

extern int write_message_line(char far *message);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
extern int choose_actor_direction(struct disarm_actor far *actor);
#endif
extern int clear_screen_entries(void);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
extern int play_sound_effect(int effect);
extern int random_below(int upper);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int total_actor_effect(void far *actor, int kind, int value);
#endif
extern int detach_and_free_object_run(void far *owner, void far *record);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int visit_action_nodes(void far *records, int kind, void far *owner);
extern int actor_minimum_value(void far *actor);
#endif

#ifdef QMAJIK_NATIVE_DATA_C172
#define disarm_flying ((char near *)&nd006 + 1880)
#define disarm_confused ((char near *)&nd006 + 1913)
#define disarm_nothing_available ((char near *)&nd006 + 1937)
#define disarm_prompt ((char near *)&nd006 + 1955)
#define disarm_nothing_chosen ((char near *)&nd006 + 1973)
#define disarm_attempt ((char near *)&nd006 + 1988)
#define disarm_success ((char near *)&nd006 + 2014)
#else
static char disarm_flying[] = "can't disarm traps while flying!";
static char disarm_confused[] = "too confused to disarm!";
static char disarm_nothing_available[] = "nothing to disarm";
static char disarm_prompt[] = "disarm what trap?";
static char disarm_nothing_chosen[] = "disarm nothing";
static char disarm_attempt[] = "you attempt to disarm it!";
static char disarm_success[] = "you disarm it!";
#endif

int action_d_upper(struct disarm_actor far *actor)
{
    int target_column;
    struct disarm_item far *selected;
    struct disarm_item far *item;
    struct disarm_record far *record;
    register int direction;
    register int target_row;

    if (disarm_current_actor == actor &&
        (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
    } else if ((actor->state_flags & 0x10) != 0) {
        write_message_line(disarm_flying);
    } else if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        write_message_line(disarm_confused);
    } else {
        direction = choose_actor_direction(actor);
        if (direction != 0) {
            target_row = actor->row +
                         disarm_row_delta[direction];
            target_column = actor->column +
                            disarm_column_delta[direction];
            direction = 0;
            item = special_object_lists[
                disarm_map[target_row][target_column].object_list];
            clear_screen_entries();
            while (item != 0) {
                if ((record = find_record_by_key_8(
                         item->records, 0x56)) != 0) {
                    if ((record = find_record_by_key_8(
                             item->records, 0x55)) == 0) {
                        ++direction;
                        add_text_list_entry(item, 0);
                    }
                }
                item = item->next;
            }
            if (direction == 0) {
                write_message_line(disarm_nothing_available);
            } else {
                selected = select_menu_list_record(disarm_prompt, 0);
                if (selected == 0) {
                    write_message_line(disarm_nothing_chosen);
                    goto failed;
                }
                goto selected_trap;
            }
        }
    }
failed:
    return 0;

selected_trap:
    play_sound_effect(0);
    write_message_line(disarm_attempt);
    if (random_below(100) <
        total_actor_effect(actor, 0x41e,
                           actor->stats->resistance) * 2) {
        play_sound_effect(9);
        write_message_line(disarm_success);
        record = find_record_by_key_8(selected->records, 0x56);
        while (record->linked != 0 &&
               (record->linked->flags & 1) != 0)
            record = record->linked;
        detach_and_free_object_run(selected, record);
    } else {
        visit_action_nodes(selected->records, 0x45e, actor);
        if ((actor->actor_flags & 0x80) == 0)
            visit_action_nodes(selected->records, 0x45f, actor);
    }
    if ((actor->actor_flags & 0x80) == 0)
        actor->action_count += actor_minimum_value(actor) * 2;
    return 1;
}

#undef action_blocked_message
#undef special_object_lists
#undef disarm_current_actor
#undef disarm_map
#undef disarm_row_delta
#undef disarm_column_delta
