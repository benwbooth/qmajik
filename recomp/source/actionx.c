/* X examine-map-cell action recovered from MAJIK.EXE. */

struct examine_status_record {
    char unused_0000[0x12];
    int amount;
};

struct examine_object {
    struct examine_object far *next;
    struct examine_object far *previous;
    char unused_0008[7];
    unsigned char variant;
    unsigned int chain_flags;
    unsigned char type;
    unsigned char group;
    void far *records;
};

struct examine_equipment {
    struct examine_object far *right_hand;
    struct examine_object far *left_hand;
};

struct examine_actor {
    char unused_0000[8];
    void far *records;
    struct examine_actor far *owner;
    struct examine_actor far *target;
    char unused_0014[8];
    struct examine_equipment far *equipment;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    unsigned char condition_flags;
    unsigned char type;
    char unused_002f[1];
    unsigned char state_flags;
};

struct examine_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct examine_cell examine_map_row[50];

struct examine_shared_state {
    char unused_0000[0x108];
    examine_map_row far *map;
    char unused_010c[0x37];
    struct examine_actor far *current_actor;
};

struct examine_descriptor {
    char unused_0000[0x1f];
    unsigned int flags;
};

struct examine_definition {
    char unused_0000[5];
    struct examine_descriptor far *descriptors;
    char unused_0009[2];
};

struct examine_menu_entry {
    unsigned char key;
    char unused_0001[59];
    struct examine_object far *record;
};

struct examine_menu_screen {
    char unused_0000[0x971];
    int display_mode;
};

extern struct examine_shared_state special_shared;
extern struct examine_object far * far *special_object_lists;
extern struct examine_actor far * far *special_actor_lists;
extern struct examine_object far * far *special_field_lists;
extern struct examine_definition far * far definition_groups[];
extern struct examine_menu_entry menu_list_entries[];
extern struct examine_menu_screen far menu_list_screen;
extern int menu_list_count;
extern char far message_buffer[];

extern int pick_map_target(struct examine_actor far *actor,
                           int far *row, int far *column);
extern int calculate_cell_value(int row, int column);
extern int evaluate_record_target(struct examine_actor far *actor);
extern int path_reaches_coordinate(struct examine_actor far *actor,
                                   int row, int column);
extern int write_message_line(char far *message);
extern int random_below(int upper);
extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern char far *actor_name(struct examine_actor far *actor);
extern struct examine_status_record far *find_record_by_key_8(
    void far *records, int kind);
extern int blink_visible_target(struct examine_actor far *actor);
extern struct examine_actor far *find_visible_actor(
    int start_row, int start_column, int target_row, int target_column);
extern char far *format_item_display_name(
    struct examine_object far *item);
extern int clear_screen_entries(void);
extern int add_text_list_entry(struct examine_object far *record,
                               char far *suffix);
extern int read_and_echo_key(void);
extern struct examine_object far *select_menu_list_record(
    char far *prompt, int silent);
extern int format_message(char far *destination,
                          char far *format, ...);
extern unsigned int map_cell_glyph(int row, int column);

static char examine_darkness[] =
    "you peer into the darkness, to no avail!";
static char examine_cannot_see[] = "you can't see that spot very well";
static char examine_blind[] = "you are blind!";
static char examine_colors[] =
    "you gaze at the pretty colors for a while!";
static char examine_actor_prefix[] = "you see a ";
static char examine_tame[] = "tame ";
static char examine_looks[] = "it looks ";
static char examine_stunned[] = "stunned! ";
static char examine_blinded[] = "blinded! ";
static char examine_paralyzed[] = "paralyzed! ";
static char examine_confused[] = "confused! ";
static char examine_levitated[] = "levitated! ";
static char examine_alert[] = "alert!";
static char examine_flying[] = " it is flying!";
static char examine_after_you[] = "it is after you!";
static char examine_attacking[] = "it is attacking a ";
static char examine_wandering[] = "it is wandering";
static char examine_target_visible[] = "it can see its target!";
static char examine_target_hidden[] = "it can't see its target!";
static char examine_casting[] = "it is casting";
static char examine_sleepy[] = "it is sleepy";
static char examine_holding[] = "it has a";
static char examine_right_hand[] = " in its right hand";
static char examine_left_hand[] = " in its left hand";
static char examine_hungry[] = "it is hungry";
static char examine_items_key[] = "hit any key to see the items";
static char examine_items_prompt[] = "you see the following:";
static char examine_one_item[] = "you see a%s";
static char examine_cloud[] = "you see a cloud";
static char examine_pool[] = "you see a pool";
static char examine_floor[] = "you see the floor";
static char examine_wall[] = "you see a forbidding stone wall";

int action_x(struct examine_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    int target_type;
    struct examine_actor far *target;
    struct examine_status_record far *status;
    struct examine_object far *head;
    struct examine_object far *cursor;
    struct examine_descriptor far *descriptor;
    struct examine_definition far *definition;
    register int object_count;
    register int found_condition;

    row_pointer = &row;
    column_pointer = &column;
    if (pick_map_target(actor, row_pointer, column_pointer) == 0)
        goto failed;
    if (calculate_cell_value(*row_pointer, *column_pointer) <=
        100 - evaluate_record_target(actor)) {
        write_message_line(examine_darkness);
        goto failed;
    }
    if (path_reaches_coordinate(actor, *row_pointer,
                                *column_pointer) == 0) {
        write_message_line(examine_cannot_see);
        goto failed;
    }
    if ((actor->state_flags & 0x80) != 0) {
        write_message_line(examine_blind);
failed:
        return 0;
    }
    if ((actor->condition_flags & 0x10) != 0) {
        write_message_line(examine_colors);
        actor->action_count += random_below(15);
        goto succeeded;
    }

    ++actor->action_count;
    target = special_actor_lists[
        special_shared.map[*row_pointer][*column_pointer].actors];
    if (target != 0) {
        if ((object_count = target->condition_flags & 0x20) == 0 ||
            (object_count &&
             (actor->condition_flags & 0x40) != 0)) {
        copy_text(message_buffer, examine_actor_prefix);
        if (target->owner != 0)
            append_text(message_buffer, examine_tame);
        append_text(message_buffer, actor_name(target));
        write_message_line(message_buffer);
        target_type = target->type;

        if ((target->condition_flags & 1) != 0) {
            found_condition = 0;
            copy_text(message_buffer, examine_looks);
            if (find_record_by_key_8(target->records, 0x4a) != 0) {
                append_text(message_buffer, examine_stunned);
                found_condition = 1;
            }
            if ((target->state_flags & 0x80) != 0) {
                append_text(message_buffer, examine_blinded);
                found_condition = 1;
            }
            if (find_record_by_key_8(target->records, 0x4b) != 0) {
                append_text(message_buffer, examine_paralyzed);
                found_condition = 1;
            }
            if (find_record_by_key_8(target->records, 0x89) != 0) {
                append_text(message_buffer, examine_confused);
                found_condition = 1;
            }
            if ((target->state_flags & 0x20) != 0) {
                append_text(message_buffer, examine_levitated);
                found_condition = 1;
            }
            if (found_condition == 0)
                append_text(message_buffer, examine_alert);
            if ((target->state_flags & 0x10) != 0)
                append_text(message_buffer, examine_flying);
            write_message_line(message_buffer);

            if (target->target == special_shared.current_actor) {
                write_message_line(examine_after_you);
            } else if (target->target != 0) {
                copy_text(message_buffer, examine_attacking);
                append_text(message_buffer, actor_name(target->target));
                write_message_line(message_buffer);
                blink_visible_target(target);
            } else if (target != special_shared.current_actor) {
                write_message_line(examine_wandering);
            }
            if (target->target != 0) {
                if (find_visible_actor(target->row, target->column,
                                       target->target->row,
                                       target->target->column) != 0)
                    write_message_line(examine_target_visible);
                else
                    write_message_line(examine_target_hidden);
            }
        } else if ((target->condition_flags & 4) != 0) {
            write_message_line(examine_casting);
        } else {
            write_message_line(examine_sleepy);
        }

        if (target->equipment != 0) {
            if (target->equipment->right_hand != 0) {
                copy_text(message_buffer, examine_holding);
                append_text(message_buffer,
                            format_item_display_name(
                                target->equipment->right_hand));
                append_text(message_buffer, examine_right_hand);
                write_message_line(message_buffer);
            }
            if (target->equipment->left_hand != 0 &&
                target->equipment->left_hand !=
                    target->equipment->right_hand) {
                copy_text(message_buffer, examine_holding);
                append_text(message_buffer,
                            format_item_display_name(
                                target->equipment->left_hand));
                append_text(message_buffer, examine_left_hand);
                write_message_line(message_buffer);
            }
        }
        if ((status = find_record_by_key_8(
                 target->records, 0x59)) != 0 &&
            status->amount < 100)
            write_message_line(examine_hungry);
        }
    }

    head = special_object_lists[
        special_shared.map[*row_pointer][*column_pointer].objects];
    clear_screen_entries();
    object_count = 0;
    cursor = head;
    goto scan_condition;

scan_body:
    definition = &definition_groups[cursor->group][cursor->type];
    descriptor = &definition->descriptors[cursor->variant];
    if (find_record_by_key_8(cursor->records, 0x55) != 0) {
        if ((descriptor->flags & 0x8000) != 0) {
            while (cursor != 0) {
                if (cursor->next != 0 &&
                    (cursor->next->chain_flags & 0x10) == 0)
                    break;
                while (cursor != 0 &&
                       (cursor->chain_flags & 1) != 0)
                    cursor = cursor->next;
                if (cursor != 0)
                    cursor = cursor->next;
            }
        }
        while (cursor != 0 && (cursor->chain_flags & 1) != 0)
            cursor = cursor->next;
    } else {
        add_text_list_entry(cursor, 0);
        ++object_count;
        definition = &definition_groups[cursor->group][cursor->type];
        descriptor = &definition->descriptors[cursor->variant];
        if ((descriptor->flags & 0x8000) != 0 &&
            find_record_by_key_8(cursor->records, 0x54) != 0) {
            while (cursor != 0) {
                if (cursor->next != 0 &&
                    (cursor->next->chain_flags & 0x10) == 0)
                    break;
                while (cursor != 0 &&
                       (cursor->chain_flags & 1) != 0)
                    cursor = cursor->next;
                if (cursor != 0)
                    cursor = cursor->next;
            }
        }
        while (cursor != 0 && (cursor->chain_flags & 1) != 0)
            cursor = cursor->next;
    }
    if (cursor != 0)
        cursor = cursor->next;

scan_condition:
    if (cursor != 0)
        goto scan_body;

    if (target != 0 && menu_list_count != 0 &&
        menu_list_screen.display_mode == 2) {
        write_message_line(examine_items_key);
        read_and_echo_key();
    }
    if (menu_list_count > 1) {
        head = select_menu_list_record(examine_items_prompt, 1);
        goto succeeded;
    }
    if (menu_list_count == 1) {
        format_message(message_buffer, examine_one_item,
                       format_item_display_name(
                           menu_list_entries[0].record));
        write_message_line(message_buffer);
        goto succeeded;
    }
    if (find_record_by_key_8(
            special_field_lists[
                special_shared.map[*row_pointer][*column_pointer].fields],
            0x46) != 0) {
        write_message_line(examine_cloud);
        goto succeeded;
    }
    if (find_record_by_key_8(
            special_field_lists[
                special_shared.map[*row_pointer][*column_pointer].fields],
            0x429) != 0) {
        write_message_line(examine_pool);
        goto succeeded;
    }
    object_count = map_cell_glyph(*row_pointer, *column_pointer);
    if ((object_count &= 0xff) == 0xfa || object_count == 0xf2 ||
        object_count == 0xf3 || object_count == 0xf4 ||
        object_count == 0xf5)
        write_message_line(examine_floor);
    else if (object_count == 0xdb)
        write_message_line(examine_wall);

succeeded:
    return 1;
}
