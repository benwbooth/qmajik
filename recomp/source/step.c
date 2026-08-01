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

extern struct step_runtime step_runtime;
extern volatile unsigned long far * far step_object_addresses;
extern volatile unsigned long far * far step_feature_addresses;
extern struct step_descriptor far * far step_descriptor_groups[];
extern struct step_descriptor far digging_tool_descriptor;

extern int delegate_step(struct step_object far *object,
                         int direction);
extern int object_weight(struct step_object far *object);
extern int object_attribute_seed(struct step_object far *object,
                                 int key, int seed);
extern void display_step_message(char far *message);
extern long step_line_of_sight(int first_row, int first_column,
                               int second_row, int second_column);
extern int object_turn_attribute(struct step_object far *object);
extern int object_web_feature_underfoot(struct step_object far *object);
extern int random_step_value(int maximum);
extern void set_step_object_state(struct step_object far *object, int state);
extern int resolve_melee_attack(struct step_object far *attacker,
                                struct step_object far *defender);
extern void play_step_sound(int sound);
extern void apply_melee_hit(struct step_object far *attacker,
                            struct step_object far *defender);
extern int object_speed_divisor(struct step_object far *object);
extern int step_cell_is_open(int row, int column);
extern void far *find_step_record(void far *records, int key);
extern void vacate_step_cell(struct step_object far *object);
extern void place_step_object(int row, int column,
                              struct step_object far *object);
extern void dispatch_cell_feature(struct step_feature far *feature,
                                  long mode);
extern void reveal_hidden_step_cell(long mode, int row, int column);
extern void default_step_bump(struct step_object far *object, long mode);
extern void dispatch_step_chain(void far *records, int key,
                                struct step_object far *object);

char collapse_focus_message[1];
char collapse_seen_message[1];
char push_wall_focus_message[1];
char push_wall_seen_message[1];
char dangling_message[1];
char interrupted_message[1];
char dig_attempt_message[1];
char dig_success_message[1];
char dig_tired_message[1];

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
        return delegate_step(object, direction);

    if (object == step_runtime.focus || object->active_state != 0) {
        if (object_weight(object) >
            object_attribute_seed(
                object, 0x406, object->stats->seed) * 10 + 50) {
            if (object == step_runtime.focus) {
                display_step_message(collapse_focus_message);
            } else {
                if (step_line_of_sight(
                        step_runtime.focus->row,
                        step_runtime.focus->column,
                        object->row, object->column) != 0)
                    display_step_message(collapse_seen_message);
            }
            goto charged_success;
        }
    }

    if ((object->action_flags & 0x20) != 0) {
        column = object->column + step_runtime.column_delta[direction];
        row = object->row + step_runtime.row_delta[direction];
        if ((occupant_address = step_object_addresses[
                step_runtime.world[row].cells[column].object_group]) != 0 &&
            object == step_runtime.focus)
            goto attack;

        for (temporary = 1; temporary < 10; ++temporary) {
            if (temporary != 5) {
                terrain = step_runtime.world[
                    object->row + step_runtime.row_delta[temporary]]
                    .cells[object->column +
                           step_runtime.column_delta[temporary]].terrain;
                if (terrain == 3 || terrain == 8) {
                    if (object == step_runtime.focus) {
                        display_step_message(push_wall_focus_message);
                    } else if (step_line_of_sight(
                                   step_runtime.focus->row,
                                   step_runtime.focus->column,
                                   object->row, object->column) != 0) {
                        display_step_message(push_wall_seen_message);
                    }
                    break;
                }
            }
        }

        if (temporary == 10) {
            if (object == step_runtime.focus) {
                display_step_message(dangling_message);
                goto charge_and_fail;
            }
            return 0;
        }
    }

    old_column = object->column;
    old_row = object->row;
    column = old_column + step_runtime.column_delta[direction];
    row = old_row + step_runtime.row_delta[direction];

    if ((object->action_flags & 0x40) != 0 &&
        object_web_feature_underfoot(object) == 0)
        return 1;

    if ((occupant_address = step_object_addresses[
            step_runtime.world[row].cells[column].object_group]) != 0) {
        if (object == step_runtime.focus)
            goto collision_gate;
        if ((struct step_object far *)occupant_address == step_runtime.focus)
            goto collision_gate;
        if (object->active_state != 0 &&
            ((struct step_object far *)occupant_address)->active_state != 0)
            goto collision_gate;

        if (random_step_value(10) >= 7)
            return 0;
        row = ((struct step_object far *)occupant_address)->flags;
        set_step_object_state(
            (struct step_object far *)occupant_address, 1);
        if (((struct step_object far *)occupant_address)->active_state == 0)
            return 0;
        if ((row & 4) == 0)
            return 0;
        if (step_line_of_sight(
                step_runtime.focus->row, step_runtime.focus->column,
                ((struct step_object far *)occupant_address)->row,
                ((struct step_object far *)occupant_address)->column) == 0)
            return 0;
        display_step_message(interrupted_message);
        return 0;
    }

    goto move_or_special;

collision_gate:
    if (object != step_runtime.focus)
        return 0;

attack:
    if (resolve_melee_attack(
            object, (struct step_object far *)occupant_address) != 0) {
        play_step_sound(1);
        apply_melee_hit(object, (struct step_object far *)occupant_address);
    }
    temporary = object_speed_divisor(object);
    object->turn_tally += object_turn_attribute(object) / temporary + 1;
    return 1;

move_or_special:
    if (step_cell_is_open(row, column) != 0)
        goto move_object;
    if (step_runtime.world[row].cells[column].terrain == 3 &&
        find_step_record(object->records, 0x87) != 0)
        goto move_object;
    if (object != step_runtime.focus)
        goto charged_failure;

    if (step_runtime.world[row].cells[column].terrain != 3 &&
        step_runtime.world[row].cells[column].terrain != 8)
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
        play_step_sound(4);
        display_step_message(dig_attempt_message);
        if (random_step_value(100) <=
            object_attribute_seed(
                object, 0x406, object->stats->seed)) {
            display_step_message(dig_success_message);
            reveal_hidden_step_cell(1L, row, column);
        } else {
            display_step_message(dig_tired_message);
        }
    } else {
        default_step_bump(object, 1L);
    }
    goto charged_failure;

dispatch_door:
    if ((feature_address = step_feature_addresses[
             step_runtime.world[row].cells[column].feature_group]) != 0)
        dispatch_step_chain(
            ((struct step_feature far *)feature_address)->records,
            0x3ed, object);

charged_failure:
    if (object != step_runtime.focus)
        return 0;

charge_and_fail:
    object->turn_tally += object_turn_attribute(object);
    return 0;

move_object:
    vacate_step_cell(object);
    place_step_object(row, column, object);
    if (object == step_runtime.focus) {
        play_step_sound(0);
        if ((feature_address = step_feature_addresses[
                 step_runtime.world[row].cells[column].feature_group]) != 0)
            dispatch_cell_feature(
                (struct step_feature far *)feature_address, 1L);
    }

charged_success:
    object->turn_tally += object_turn_attribute(object);
    return 1;
}
