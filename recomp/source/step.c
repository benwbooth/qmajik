#include "qapi.h"
#include "gstate.h"
/* One-cell object movement, collision, and terrain handling. */

enum step_rule {
    STEP_OVERLOAD_EFFECT_MULTIPLIER = 10,
    STEP_OVERLOAD_ALLOWANCE = 50,
    STEP_WAKE_ROLL_FACES = 10,
    STEP_WAKE_ROLL_AT_LEAST = 7,
    STEP_MINIMUM_ACTION_COST = 1,
    STEP_DIGGING_TOOL_VARIANT = 3,
    STEP_EMPTY_MESSAGE_BYTES = 1
};

#define STEP_DIGGING_TOOL_OFFSET 16226U
#define STEP_CELL_TRANSITION_MODE 1L

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
/* Per-direction steps (0x4_0580/0x4_0594); direction 5 is "stay". */
#define step_column_delta (shared_game_state.column_steps)
#define step_row_delta (shared_game_state.row_steps)
#define step_world (shared_game_state.grid)
/* The hero pointer at DGROUP+0x143 (0x4_06B3). */
#define step_hero \
    (shared_game_state.hero)
/* The owner/floor list table (0x4_0ACA) and creature list table
   (0x4_0ACE), anchored on the public between them. */
#define step_floor_lists \
    (*(volatile unsigned long far * far *)&floor_list_table)
#define step_creature_lists \
    (*(volatile unsigned long far * far *) \
         (&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#define step_kind_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The digging tool's kind entry and the variant that can cut walls. */
#define digging_tool_kind \
    (*(qmajik_item_kind far *)(&item_definition_data + STEP_DIGGING_TOOL_OFFSET))

#ifndef __clang__
extern int move_actor_direction();
#endif
#ifndef __clang__
extern int actor_weight();
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern int scan_actor_cell_objects(qmajik_actor far *object);
#endif
#ifndef __clang__
extern int random_below(int maximum);
#endif
#ifndef __clang__
extern void set_record_state(qmajik_actor far *object, int state);
#endif
#ifndef __clang__
extern int resolve_actor_attack(qmajik_actor far *attacker,
                                qmajik_actor far *defender);
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern void melee_apply_hit_damage(qmajik_actor far *attacker,
                            qmajik_actor far *defender);
#endif
#ifndef __clang__
extern int attack_speed_tier(qmajik_actor far *object);
#endif
#ifndef __clang__
extern int cell_accepts_object(int row, int column);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_actor_from_cell();
#endif
#ifndef __clang__
extern int add_actor_to_cell();
#endif
#ifndef __clang__
extern int inspect_current_cell();
#endif
#ifndef __clang__
extern void trigger_cell_transition(long mode, int row, int column);
#endif
#ifndef __clang__
extern void show_wall_collision_message(qmajik_actor far *object, long mode);
#endif
#ifndef __clang__
extern int any_effect_handles();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define collapse_focus_message ((char near *)&menu_display_data + 5158)
#define collapse_seen_message ((char near *)&menu_display_data + 5187)
#define push_wall_focus_message ((char near *)&menu_display_data + 5216)
#define push_wall_seen_message ((char near *)&menu_display_data + 5247)
#define dangling_message ((char near *)&menu_display_data + 5277)
#define interrupted_message ((char near *)&menu_display_data + 5327)
#define dig_attempt_message ((char near *)&menu_display_data + 5357)
#define dig_success_message ((char near *)&menu_display_data + 5392)
#define dig_tired_message ((char near *)&menu_display_data + 5417)
#else
char collapse_focus_message[] = "you collapse under the load!";
char collapse_seen_message[] = "it collapses under the load!";
char push_wall_focus_message[] = "you push yourself off the wall";
char push_wall_seen_message[] = "it pushes itself off the wall";
char dangling_message[STEP_EMPTY_MESSAGE_BYTES];
char interrupted_message[] = "the spellcast was interrupted";
char dig_attempt_message[] = "you start digging through the wall";
char dig_success_message[] = "you dig through the wall";
char dig_tired_message[] = "digging is a tiring task, don't you think?";
#endif

/* Try to move a creature one square. In order: overload collapse (load
   above the scaled strength-effect total plus its fixed allowance);
   wall-clingers need an adjacent wall to push off; an occupied square
   means an attack for the hero -- a sleeping occupant may wake (3 in
   ten), losing the casting state as "the spellcast was interrupted"; a
   blocked square offers an on-operate handler on the floor record's contents
   or a dig with the digging tool in hand (kind entry item_definition_data+16226,
   digging variant), rolled against the strength-effect total; an open square
   moves the creature. Walled and wall terrain block; a wall-passage effect
   passes walled terrain. Answers 1 when the turn was spent. */
int object_attempt_step(qmajik_actor far *object,
                        unsigned char direction)
{
    int old_column;
    int old_row;
    int direction_or_speed;
    int terrain;
    unsigned long occupant_address;
    unsigned long feature_address;
    qmajik_item far *tool;
    register int row;
    register int column;

    if ((object->modes & QMAJIK_CREATURE_FLYING) != 0)
        return move_actor_direction(object, direction);

    if (object == step_hero || object->leader != 0) {
        if (actor_weight(object) >
            total_actor_effect(
                object, QMAJIK_TAG_STRENGTH,
                object->stats->base_stats[0]) *
                    STEP_OVERLOAD_EFFECT_MULTIPLIER +
                STEP_OVERLOAD_ALLOWANCE) {
            if (object == step_hero) {
                write_message_line(collapse_focus_message);
            } else {
                if (find_visible_actor(
                        step_hero->row,
                        step_hero->column,
                        object->row, object->column) != 0)
                    write_message_line(collapse_seen_message);
            }
            goto charged_success;
        }
    }

    if ((object->modes & QMAJIK_CREATURE_WALL_CLINGING) != 0) {
        column = object->column + step_column_delta[direction];
        row = object->row + step_row_delta[direction];
        if ((occupant_address = step_creature_lists[
                step_world[row][column].creature]) != 0 &&
            object == step_hero)
            goto attack;

        for (direction_or_speed = QMAJIK_DIRECTION_SOUTHWEST;
             direction_or_speed < QMAJIK_DIRECTION_TABLE_ENTRIES;
             ++direction_or_speed) {
            if (direction_or_speed != QMAJIK_DIRECTION_CENTER) {
                terrain = step_world[
                    object->row + step_row_delta[direction_or_speed]]
                    [object->column +
                     step_column_delta[direction_or_speed]].terrain;
                if (terrain == QMAJIK_TERRAIN_WALLED ||
                    terrain == QMAJIK_TERRAIN_WALL) {
                    if (object == step_hero) {
                        write_message_line(push_wall_focus_message);
                    } else if (find_visible_actor(
                                   step_hero->row,
                                   step_hero->column,
                                   object->row, object->column) != 0) {
                        write_message_line(push_wall_seen_message);
                    }
                    break;
                }
            }
        }

        if (direction_or_speed == QMAJIK_DIRECTION_TABLE_ENTRIES) {
            if (object == step_hero) {
                write_message_line(dangling_message);
                goto charge_and_fail;
            }
            return 0;
        }
    }

    old_column = object->column;
    old_row = object->row;
    column = old_column + step_column_delta[direction];
    row = old_row + step_row_delta[direction];

    if ((object->modes & QMAJIK_CREATURE_SCANS_FLOOR) != 0 &&
        scan_actor_cell_objects(object) == 0)
        return 1;

    if ((occupant_address = step_creature_lists[
            step_world[row][column].creature]) != 0) {
        if (object == step_hero)
            goto collision_gate;
        if ((qmajik_actor far *)occupant_address == step_hero)
            goto collision_gate;
        if (object->leader != 0 &&
            ((qmajik_actor far *)occupant_address)->leader != 0)
            goto collision_gate;

        if (random_below(STEP_WAKE_ROLL_FACES) >= STEP_WAKE_ROLL_AT_LEAST)
            return 0;
        row = ((qmajik_actor far *)occupant_address)->state_flags;
        set_record_state(
            (qmajik_actor far *)occupant_address, QMAJIK_CREATURE_HUNTING);
        if (((qmajik_actor far *)occupant_address)->leader == 0)
            return 0;
        if ((row & QMAJIK_CREATURE_CASTING) == 0)
            return 0;
        if (find_visible_actor(
                step_hero->row, step_hero->column,
                ((qmajik_actor far *)occupant_address)->row,
                ((qmajik_actor far *)occupant_address)->column) == 0)
            return 0;
        write_message_line(interrupted_message);
        return 0;
    }

    goto move_or_special;

collision_gate:
    if (object != step_hero)
        return 0;

attack:
    if (resolve_actor_attack(
            object, (qmajik_actor far *)occupant_address) != 0) {
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
        melee_apply_hit_damage(object, (qmajik_actor far *)occupant_address);
    }
    direction_or_speed = attack_speed_tier(object);
    object->stored_moves +=
        pace_after_effects(object) / direction_or_speed +
            STEP_MINIMUM_ACTION_COST;
    return 1;

move_or_special:
    if (cell_accepts_object(row, column) != 0)
        goto move_object;
    if (step_world[row][column].terrain == QMAJIK_TERRAIN_WALLED &&
        find_record_by_kind(object->effects, QMAJIK_EFFECT_WALL_PASSAGE) != 0)
        goto move_object;
    if (object != step_hero)
        goto charged_failure;

    if (step_world[row][column].terrain != QMAJIK_TERRAIN_WALLED &&
        step_world[row][column].terrain != QMAJIK_TERRAIN_WALL)
        goto dispatch_door;

    tool = object->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
    if (tool != 0 &&
        (step_kind_tables[tool->item_class] +
             tool->kind != &digging_tool_kind ||
         tool->variant != STEP_DIGGING_TOOL_VARIANT))
        tool = 0;
    if (tool == 0) {
        tool = object->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
        if (tool != 0 &&
            (step_kind_tables[tool->item_class] +
                 tool->kind != &digging_tool_kind ||
             tool->variant != STEP_DIGGING_TOOL_VARIANT))
            tool = 0;
    }

    if (tool != 0) {
        play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
        write_message_line(dig_attempt_message);
        if (random_below(QMAJIK_PERCENT_SCALE) <=
            total_actor_effect(
                object, QMAJIK_TAG_STRENGTH,
                object->stats->base_stats[0])) {
            write_message_line(dig_success_message);
            trigger_cell_transition(STEP_CELL_TRANSITION_MODE, row, column);
        } else {
            write_message_line(dig_tired_message);
        }
    } else {
        show_wall_collision_message(object, STEP_CELL_TRANSITION_MODE);
    }
    goto charged_failure;

dispatch_door:
    if ((feature_address = step_floor_lists[
             step_world[row][column].floor_list]) != 0)
        any_effect_handles(
            ((qmajik_pool_record far *)feature_address)->contents,
            QMAJIK_TAG_ON_OPERATE, object);

charged_failure:
    if (object != step_hero)
        return 0;

charge_and_fail:
    object->stored_moves += pace_after_effects(object);
    return 0;

move_object:
    detach_actor_from_cell(object);
    add_actor_to_cell(row, column, object);
    if (object == step_hero) {
        play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
        if ((feature_address = step_floor_lists[
                 step_world[row][column].floor_list]) != 0)
            inspect_current_cell(
                (qmajik_pool_record far *)feature_address,
                STEP_CELL_TRANSITION_MODE);
    }

charged_success:
    object->stored_moves += pace_after_effects(object);
    return 1;
}

#undef digging_tool_kind
#undef step_kind_tables
#undef step_creature_lists
#undef step_floor_lists
#undef step_hero
#undef step_world
#undef step_row_delta
#undef step_column_delta
