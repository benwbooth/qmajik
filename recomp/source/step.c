#include "gstate.h"
/* One-cell object movement, collision, and terrain handling. */

struct step_item;

struct step_inventory {
    struct step_item far *first;
    struct step_item far *second;
};

struct step_stats {
    char unused_00[6];
    unsigned char seed;
};

struct step_object {
    struct step_object far *next;
    char unused_04[4];
    void far *records;
    void far *active_state;
    char unused_10[4];
    struct step_stats far *stats;
    char unused_18[4];
    struct step_inventory far *inventory;
    char unused_20[4];
    int turn_tally;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char action_flags;
};

struct step_item {
    struct step_item far *next;
    char unused_04[0x0b];
    unsigned char subtype;
    char unused_10[2];
    unsigned char descriptor_index;
    unsigned char descriptor_group;
};

struct step_descriptor {
    char bytes[11];
};

struct step_feature {
    char unused_00[0x14];
    void far *records;
};

struct step_cell {
    int feature_group;
    int object_group;
    char unused_04[2];
    int terrain;
};

struct step_row {
    struct step_cell cells[50];
};

struct step_runtime {
    char unused_000[0x10];
    int column_delta[10];
    int row_delta[10];
    char unused_038[0xd0];
    struct step_row far *world;
    char unused_10c[0x37];
    struct step_object far *focus;
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
extern unsigned char nd003a;
#define step_column_delta ((int far *)(&nd000a - 20))
#define step_row_delta ((int far *)(&nd000a))
#define step_world \
    (*(struct step_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define step_focus \
    (*(struct step_object far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define step_feature_addresses \
    (*(volatile unsigned long far * far *)&actor_detach_error)
#define step_object_addresses \
    (*(volatile unsigned long far * far *) \
         (&actor_detach_error + 4U))
#define step_descriptor_groups \
    ((struct step_descriptor far * far *)(&nd003a + 16765U))
#define digging_tool_descriptor \
    (*(struct step_descriptor far *)(&nd003a + 16226U))

extern int move_actor_direction();
extern int total_actor_inventory_value();
extern int total_actor_effect();
extern int write_message_line(char far *message);
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern int actor_minimum_value();
extern int scan_actor_cell_objects(struct step_object far *object);
extern int random_below(int maximum);
extern void select_record_mode(struct step_object far *object, int state);
extern int resolve_actor_attack(struct step_object far *attacker,
                                struct step_object far *defender);
extern int play_sound_effect();
extern void melee_apply_hit_damage(struct step_object far *attacker,
                            struct step_object far *defender);
extern int compute_actor_link_tier(struct step_object far *object);
extern int cell_accepts_object(int row, int column);
extern void far *find_record_by_key_8();
extern int detach_actor_from_cell();
extern int add_actor_to_cell();
extern int inspect_current_cell();
extern void trigger_cell_transition(long mode, int row, int column);
extern void show_fatal_message_one(struct step_object far *object, long mode);
extern int visit_action_nodes();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define collapse_focus_message ((char near *)&nd005 + 5158)
#define collapse_seen_message ((char near *)&nd005 + 5187)
#define push_wall_focus_message ((char near *)&nd005 + 5216)
#define push_wall_seen_message ((char near *)&nd005 + 5247)
#define dangling_message ((char near *)&nd005 + 5277)
#define interrupted_message ((char near *)&nd005 + 5327)
#define dig_attempt_message ((char near *)&nd005 + 5357)
#define dig_success_message ((char near *)&nd005 + 5392)
#define dig_tired_message ((char near *)&nd005 + 5417)
#else
char collapse_focus_message[] = "you collapse under the load!";
char collapse_seen_message[] = "it collapses under the load!";
char push_wall_focus_message[] = "you push yourself off the wall";
char push_wall_seen_message[] = "it pushes itself off the wall";
char dangling_message[1];
char interrupted_message[] = "the spellcast was interrupted";
char dig_attempt_message[] = "you start digging through the wall";
char dig_success_message[] = "you dig through the wall";
char dig_tired_message[] = "digging is a tiring task, don't you think?";
#endif

int object_attempt_step(struct step_object far *object,
                        unsigned char direction)
{
    int old_column;
    int old_row;
    int temporary;
    int terrain;
    unsigned long occupant_address;
    unsigned long feature_address;
    struct step_item far *tool;
    register int row;
    register int column;

    if ((object->action_flags & 0x10) != 0)
        return move_actor_direction(object, direction);

    if (object == step_focus || object->active_state != 0) {
        if (total_actor_inventory_value(object) >
            total_actor_effect(
                object, 0x406, object->stats->seed) * 10 + 50) {
            if (object == step_focus) {
                write_message_line(collapse_focus_message);
            } else {
                if (find_visible_actor(
                        step_focus->row,
                        step_focus->column,
                        object->row, object->column) != 0)
                    write_message_line(collapse_seen_message);
            }
            goto charged_success;
        }
    }

    if ((object->action_flags & 0x20) != 0) {
        column = object->column + step_column_delta[direction];
        row = object->row + step_row_delta[direction];
        if ((occupant_address = step_object_addresses[
                step_world[row].cells[column].object_group]) != 0 &&
            object == step_focus)
            goto attack;

        for (temporary = 1; temporary < 10; ++temporary) {
            if (temporary != 5) {
                terrain = step_world[
                    object->row + step_row_delta[temporary]]
                    .cells[object->column +
                           step_column_delta[temporary]].terrain;
                if (terrain == 3 || terrain == 8) {
                    if (object == step_focus) {
                        write_message_line(push_wall_focus_message);
                    } else if (find_visible_actor(
                                   step_focus->row,
                                   step_focus->column,
                                   object->row, object->column) != 0) {
                        write_message_line(push_wall_seen_message);
                    }
                    break;
                }
            }
        }

        if (temporary == 10) {
            if (object == step_focus) {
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

    if ((object->action_flags & 0x40) != 0 &&
        scan_actor_cell_objects(object) == 0)
        return 1;

    if ((occupant_address = step_object_addresses[
            step_world[row].cells[column].object_group]) != 0) {
        if (object == step_focus)
            goto collision_gate;
        if ((struct step_object far *)occupant_address == step_focus)
            goto collision_gate;
        if (object->active_state != 0 &&
            ((struct step_object far *)occupant_address)->active_state != 0)
            goto collision_gate;

        if (random_below(10) >= 7)
            return 0;
        row = ((struct step_object far *)occupant_address)->flags;
        select_record_mode(
            (struct step_object far *)occupant_address, 1);
        if (((struct step_object far *)occupant_address)->active_state == 0)
            return 0;
        if ((row & 4) == 0)
            return 0;
        if (find_visible_actor(
                step_focus->row, step_focus->column,
                ((struct step_object far *)occupant_address)->row,
                ((struct step_object far *)occupant_address)->column) == 0)
            return 0;
        write_message_line(interrupted_message);
        return 0;
    }

    goto move_or_special;

collision_gate:
    if (object != step_focus)
        return 0;

attack:
    if (resolve_actor_attack(
            object, (struct step_object far *)occupant_address) != 0) {
        play_sound_effect(1);
        melee_apply_hit_damage(object, (struct step_object far *)occupant_address);
    }
    temporary = compute_actor_link_tier(object);
    object->turn_tally += actor_minimum_value(object) / temporary + 1;
    return 1;

move_or_special:
    if (cell_accepts_object(row, column) != 0)
        goto move_object;
    if (step_world[row].cells[column].terrain == 3 &&
        find_record_by_key_8(object->records, 0x87) != 0)
        goto move_object;
    if (object != step_focus)
        goto charged_failure;

    if (step_world[row].cells[column].terrain != 3 &&
        step_world[row].cells[column].terrain != 8)
        goto dispatch_door;

    tool = object->inventory->second;
    if (tool != 0 &&
        (step_descriptor_groups[tool->descriptor_group] +
             tool->descriptor_index != &digging_tool_descriptor ||
         tool->subtype != 3))
        tool = 0;
    if (tool == 0) {
        tool = object->inventory->first;
        if (tool != 0 &&
            (step_descriptor_groups[tool->descriptor_group] +
                 tool->descriptor_index != &digging_tool_descriptor ||
             tool->subtype != 3))
            tool = 0;
    }

    if (tool != 0) {
        play_sound_effect(4);
        write_message_line(dig_attempt_message);
        if (random_below(100) <=
            total_actor_effect(
                object, 0x406, object->stats->seed)) {
            write_message_line(dig_success_message);
            trigger_cell_transition(1L, row, column);
        } else {
            write_message_line(dig_tired_message);
        }
    } else {
        show_fatal_message_one(object, 1L);
    }
    goto charged_failure;

dispatch_door:
    if ((feature_address = step_feature_addresses[
             step_world[row].cells[column].feature_group]) != 0)
        visit_action_nodes(
            ((struct step_feature far *)feature_address)->records,
            0x3ed, object);

charged_failure:
    if (object != step_focus)
        return 0;

charge_and_fail:
    object->turn_tally += actor_minimum_value(object);
    return 0;

move_object:
    detach_actor_from_cell(object);
    add_actor_to_cell(row, column, object);
    if (object == step_focus) {
        play_sound_effect(0);
        if ((feature_address = step_feature_addresses[
                 step_world[row].cells[column].feature_group]) != 0)
            inspect_current_cell(
                (struct step_feature far *)feature_address, 1L);
    }

charged_success:
    object->turn_tally += actor_minimum_value(object);
    return 1;
}

#undef digging_tool_descriptor
#undef step_descriptor_groups
#undef step_object_addresses
#undef step_feature_addresses
#undef step_focus
#undef step_world
#undef step_row_delta
#undef step_column_delta
