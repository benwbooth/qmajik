#include "qapi.h"
#include "gstate.h"
#include "menus.h"
/* Adjacent-trap disarming command. Recovered from MAJIK.EXE. */
/* Uppercase-D trap-disarming action recovered from MAJIK.EXE. */

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define disarm_column_delta ((int far *)(&movement_and_startup_data - 20))
#define disarm_row_delta ((int far *)(&movement_and_startup_data))
#define disarm_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define disarm_hero shared_game_state.hero
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define action_blocked_message QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)

#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#ifndef __clang__
extern int choose_actor_direction(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int total_actor_effect(void far *actor, int requested_tag,
                              int base_value);
#endif
#endif
#ifndef __clang__
extern int detach_and_free_object_run(void far *owner, void far *record);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int any_effect_handles(void far *records, int kind, void far *owner);
#endif
#ifndef __clang__
extern int pace_after_effects(void far *actor);
#endif
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define disarm_flying ((char near *)&command_message_data + 1880)
#define disarm_confused ((char near *)&command_message_data + 1913)
#define disarm_nothing_available ((char near *)&command_message_data + 1937)
#define disarm_prompt ((char near *)&command_message_data + 1955)
#define disarm_nothing_chosen ((char near *)&command_message_data + 1973)
#define disarm_attempt ((char near *)&command_message_data + 1988)
#define disarm_success ((char near *)&command_message_data + 2014)
#else
static char disarm_flying[] = "can't disarm traps while flying!";
static char disarm_confused[] = "too confused to disarm!";
static char disarm_nothing_available[] = "nothing to disarm";
static char disarm_prompt[] = "disarm what trap?";
static char disarm_nothing_chosen[] = "disarm nothing";
static char disarm_attempt[] = "you attempt to disarm it!";
static char disarm_success[] = "you disarm it!";
#endif

/* The 'D' command: disarm a visible trap on an adjacent square (an
   item carrying a kind-0x56 record and no hidden 0x55 marker). Twice
   the dexterity total (tag 0x41e) must beat d100: success removes the
   trap's grouped records; failure springs its 0x45e handlers, then its
   0x45f handlers if the actor still stands. Costs a double move unless
   the trap killed the actor. */
int disarm_trap(qmajik_actor far *actor)
{
    int target_column;
    qmajik_item far *selected;
    qmajik_item far *item;
    qmajik_pool_record far *record;
    register int direction;         /* the direction, then the candidate count */
    register int target_row;

    if (disarm_hero == actor &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
    } else if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(disarm_flying);
    } else if (find_record_by_kind(actor->effects,
                                   QMAJIK_EFFECT_CONFUSION) != 0) {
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
                disarm_map[target_row][target_column].floor_list];
            clear_screen_entries();
            while (item != 0) {
                if ((record = find_record_by_kind(
                         item->effects, QMAJIK_EFFECT_HAZARD)) != 0) {
                    if ((record = find_record_by_kind(
                             item->effects,
                             QMAJIK_EFFECT_CONCEALED_ITEM)) == 0) {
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
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    write_message_line(disarm_attempt);
    if (random_below(100) <
        total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                           actor->stats->base_stats[
                               QMAJIK_AGILITY_BASE_STAT_INDEX]) * 2) {
        play_sound_effect(QMAJIK_SOUND_PULSES_RANDOM);
        write_message_line(disarm_success);
        record = find_record_by_kind(selected->effects,
                                     QMAJIK_EFFECT_HAZARD);
        while (record->previous != 0 &&
               (record->previous->flags & 1) != 0)
            record = record->previous;
        detach_and_free_object_run(selected, record);
    } else {
        any_effect_handles(selected->effects, QMAJIK_TAG_MAP_FIELD, actor);
        if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0)
            any_effect_handles(selected->effects, QMAJIK_TAG_POST_TRIGGER, actor);
    }
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0)
        actor->stored_moves += pace_after_effects(actor) * 2;
    return 1;
}

#undef action_blocked_message
#undef special_object_lists
#undef disarm_hero
#undef disarm_map
#undef disarm_row_delta
#undef disarm_column_delta
