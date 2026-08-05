#include "qapi.h"
#include "gstate.h"
/* Adjacent-object operation command. Recovered from MAJIK.EXE. */
/* Lowercase-O open/close-adjacent-object action recovered from MAJIK.EXE. */

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define operate_column_delta ((int far *)(&movement_and_startup_data - 20))
#define operate_row_delta ((int far *)(&movement_and_startup_data))
#define operate_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define glyph_actor_lists \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + 4U))
#define message_buffer shared_message_buffer

#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int choose_actor_direction(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int pace_after_effects(void far *actor);
#endif
#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern char far *format_item_display_name(void far *item);
#endif
#ifndef __clang__
extern int getch(void);
#endif
#ifdef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int close_special_object();
#endif
#ifndef __clang__
extern int open_locked_object();
#endif
#else
#ifndef __clang__
extern int close_special_object(qmajik_actor far *actor,
                                qmajik_item far *item);
#endif
#ifndef __clang__
extern int open_locked_object(qmajik_actor far *actor,
                              qmajik_item far *item);
#endif
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define operate_flying ((char near *)&command_message_data + 520)
#define operate_monster ((char near *)&command_message_data + 555)
#define operate_bounds ((char near *)&command_message_data + 582)
#define operate_nothing_chosen ((char near *)&command_message_data + 596)
#define operate_close ((char near *)&command_message_data + 611)
#define operate_bad_key ((char near *)&command_message_data + 621)
#define operate_question ((char near *)&command_message_data + 204)
#define operate_open ((char near *)&command_message_data + 641)
#define operate_nothing ((char near *)&command_message_data + 650)
#else
static char operate_flying[] = "can't operate things while flying!";
static char operate_monster[] = "the monster is in the way!";
static char operate_bounds[] = "out of bounds";
static char operate_nothing_chosen[] = "nothing chosen";
static char operate_close[] = "close the";
static char operate_bad_key[] = "please enter y or n";
static char operate_question[] = "?";
static char operate_open[] = "open the";
static char operate_nothing[] = "nothing to operate";
#endif

/* The 'o' command: pick a direction, then walk the items on the chosen
   square offering to close whatever stands open (kind 0x53) or open
   whatever stands closed (kind 0x54); hidden items (kind 0x55) are
   passed over. With a single candidate no confirmation is asked. */
int operate_adjacent_object(qmajik_actor far *actor)
{
    int target_row;
    int target_column;
    qmajik_item far *item;
    register int key;               /* the direction, then the y/n answer */
    register int single_item;

    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(operate_flying);
        goto failed;
    }

    single_item = 0;
    key = choose_actor_direction(actor);
    if (key == 0)
        goto failed;

    target_row = actor->row + operate_row_delta[key];
    target_column = actor->column +
                    operate_column_delta[key];

    if (glyph_actor_lists[
            operate_map[target_row][target_column].creature] != 0) {
        write_message_line(operate_monster);
        actor->stored_moves += pace_after_effects(actor);
        goto succeeded;
    }
    if (position_in_bounds(target_row, target_column) != 0) {
        item = special_object_lists[
            operate_map[target_row][target_column].floor_list];
        if (item == 0) {
            write_message_line(operate_nothing_chosen);
            goto failed;
        }
    } else {
        write_message_line(operate_bounds);
        goto failed;
    }
    if (item->next == 0)
        single_item = 1;
    goto item_condition;

item_loop:
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_CONCEALED_ITEM) != 0)
        goto next_item;
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_CONTAINER) != 0) {
        if (single_item == 0) {
            strcpy(message_buffer, operate_close);
            strcat(message_buffer, format_item_display_name(item));
            strcat(message_buffer, operate_question);
            write_message_line(message_buffer);
            while ((key = getch()) != 'y' && key != 'n')
                write_message_line(operate_bad_key);
        }
        if (key == 'y' || single_item != 0) {
            close_special_object(actor, item);
            goto succeeded;
        }
        goto next_item;
    }

    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_CLOSED_CONTAINER) == 0)
        goto next_item;
    if (single_item == 0) {
        strcpy(message_buffer, operate_open);
        strcat(message_buffer, format_item_display_name(item));
        strcat(message_buffer, operate_question);
        write_message_line(message_buffer);
        while ((key = getch()) != 'y' && key != 'n')
            write_message_line(operate_bad_key);
    }
    if (key == 'y' || single_item != 0) {
        open_locked_object(actor, item);
        goto succeeded;
    } else
        goto next_item;

succeeded:
    return 1;

next_item:
    item = item->next;
item_condition:
    if (item != 0)
        goto item_loop;
    write_message_line(operate_nothing);
failed:
    return 0;
}

#undef message_buffer
#undef glyph_actor_lists
#undef special_object_lists
#undef operate_map
#undef operate_row_delta
#undef operate_column_delta
