/* Ctrl-Y tamed-monster command action recovered from MAJIK.EXE. */

struct yell_record {
    struct yell_record far *next;
    char unused_0004[6];
    int kind;
    char unused_000c[6];
    int amount;
};

struct yell_item {
    struct yell_item far *next;
    struct yell_item far *previous;
    char unused_0008[5];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int chain_flags;
    unsigned char type;
    unsigned char group;
    struct yell_record far *records;
};

struct yell_actor {
    struct yell_actor far *next;
    char unused_0004[4];
    struct yell_record far *records;
    struct yell_actor far *owner;
    struct yell_actor far *target;
    char unused_0014[0x10];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct yell_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct yell_cell yell_map_row[50];

struct yell_shared_state {
    char unused_0000[0x108];
    yell_map_row far *map;
    char unused_010c[0x33];
    struct yell_actor far *actor_list;
    struct yell_actor far *current_actor;
};

struct yell_descriptor {
    char unused_0000[0x1d];
    unsigned int flags;
    char unused_001f[2];
};

struct yell_definition {
    char unused_0000[5];
    struct yell_descriptor far *descriptors;
    char unused_0009[2];
};

extern struct yell_shared_state special_shared;
extern struct yell_actor far * far *special_actor_lists;
extern struct yell_record far * far *special_field_lists;
extern struct yell_definition far * far definition_groups[];
extern char far message_buffer[];

extern struct yell_record far *find_record_by_key_8(
    struct yell_record far *records, int kind);
extern int write_message_line(char far *message);
extern int pick_map_target(struct yell_actor far *actor,
                           int far *row, int far *column);
extern int create_actor_position_record(struct yell_actor far *actor);
extern void set_actor_state(struct yell_actor far *actor, int state);
extern int redraw_current_game_screen(void);
extern unsigned int read_key_code(void);
extern struct yell_item far *exchange_object(
    struct yell_actor far *source, struct yell_actor far *destination);
extern int unlink_actor_node(struct yell_actor far *actor,
                             struct yell_item far *item);
extern int visit_action_nodes(struct yell_record far *records,
                              int wanted_kind,
                              struct yell_item far *context);
extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern char far *format_item_display_name(struct yell_item far *item);
extern int place_map_object(int row, int column,
                            struct yell_item far *item);
extern void far *remove_actor_record(struct yell_item far *item,
                                     void far *announce_source);
extern int actor_minimum_value(struct yell_actor far *actor);
extern int prompt_item_action(void);
extern long coordinates_differ(int first_row, int first_column,
                               int second_row, int second_column);
extern int read_and_echo_key(void);
extern int action_c(struct yell_actor far *actor);
extern int action_g(struct yell_actor far *actor);
extern int action_w_for_actor(struct yell_actor far *actor);
extern int action_t_for_actor(struct yell_actor far *actor);
extern char far *read_text_input(char far *text);
extern int parse_text_value(char far *text);
extern int __abs__(int value);

static char yell_confused[] = "you are too confused!";
static char yell_who[] = "yell at who?";
static char yell_no_monster[] = "no monster here";
static char yell_silence[] = "he can't hear you above the silence!";
static char yell_not_tamed[] = "monster not tamed to you!";
static char yell_wakes_exclaim[] = "he wakes up!";
static char yell_wakes[] = "he wakes up";
static char yell_slave_confused[] = "he's too confused";
static char yell_all_target[] = "target all tamed to who?";
static char yell_clear_targets[] =
    "clear all tamed monsters' targets? (y/n)";
static char yell_all_attack[] = "they all move to attack";
static char yell_select_target[] = "select target";
static char yell_too_far[] = "slave too far for exchange of goods";
static char yell_exchange[] = "Exchange goods with slave";
static char yell_exchange_choices[] = "(g)ive, (t)ake <esc>";
static char yell_exchange_nothing[] = "exchange nothing";
static char yell_quit_exchange[] = "Quit (y/n/<esc>)?";
static char yell_eats_prefix[] = "it eats the";
static char yell_more_exchange[] = "More (y/n/<esc>)?";
static char yell_command_choices[] =
    "(c)ast (g)et (w)ear (t)akeoff (CR to untarget) <esc> ";
static char yell_more_command[] = "more? ";
static char yell_aborted[] = "aborted";
static char yell_untargeted[] = "monster is untargeted";
static char yell_follows[] = "monster moves to follow";
static char yell_standoff[] =
    "enter standoff distance  < 10 steps ";
static char yell_moves_location[] = "it moves to the location";
static char yell_moves_attack[] = "it moves to attack";
static char yell_cannot_see[] = "it can't seem to see the enemy!";

int action_y_upper(struct yell_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    struct yell_actor far *slave;
    struct yell_actor far *target;
    struct yell_actor far *exchange_destination;
    struct yell_actor far *exchange_source;
    struct yell_record far *position;
    struct yell_item far *item;
    struct yell_descriptor far *descriptor;
    struct yell_definition far *definition;
    register int key;
    register int exchange_key;

    if (find_record_by_key_8(actor->records, 0x89) != 0) {
        write_message_line(yell_confused);
        return 0;
    }

    row_pointer = &row;
    column_pointer = &column;
    write_message_line(yell_who);
    if (pick_map_target(actor, row_pointer, column_pointer) == 0)
        return 0;

    slave = special_actor_lists[
        special_shared.map[*row_pointer][*column_pointer].actors];
    if (slave == 0) {
        write_message_line(yell_no_monster);
        return 0;
    }

    if (find_record_by_key_8(
            special_field_lists[
                special_shared.map[slave->row][slave->column].fields],
            0x98) != 0 ||
        find_record_by_key_8(
            special_field_lists[
                special_shared.map[actor->row][actor->column].fields],
            0x98) != 0) {
        write_message_line(yell_silence);
        return 0;
    }

    create_actor_position_record(special_shared.current_actor);
    if (slave->owner != actor && slave != special_shared.current_actor) {
        write_message_line(yell_not_tamed);
        if ((slave->flags & 2) == 0)
            return 0;
        write_message_line(yell_wakes_exclaim);
        set_actor_state(slave, 1);
        return 0;
    }

    if ((slave->flags & 2) != 0 &&
        slave != special_shared.current_actor) {
        write_message_line(yell_wakes);
        set_actor_state(slave, 1);
    }

    if (find_record_by_key_8(slave->records, 0x89) != 0) {
        write_message_line(yell_slave_confused);
        return 0;
    }

    if (slave == special_shared.current_actor) {
        write_message_line(yell_all_target);
        pick_map_target(actor, row_pointer, column_pointer);
        target = special_actor_lists[
            special_shared.map[*row_pointer][*column_pointer].actors];
        if (target == special_shared.current_actor)
            target = 0;

        if (target == 0) {
            write_message_line(yell_clear_targets);
            key = 0;
            if ((key = read_key_code()) != 'y')
                return 0;
        }

        slave = special_shared.actor_list;
        while (slave != 0) {
            if (slave->owner == special_shared.current_actor &&
                slave != target) {
                slave->target = target;
                position = find_record_by_key_8(slave->records, 0x58);
                if (position != 0) {
                    position->kind = 0x94;
                    position->amount = 2;
                }
            }
            slave = slave->next;
        }
        if (key != 'y')
            write_message_line(yell_all_attack);
        goto action_finished;
    }

    write_message_line(yell_select_target);
    pick_map_target(actor, row_pointer, column_pointer);
    target = special_actor_lists[
        special_shared.map[*row_pointer][*column_pointer].actors];

    if (slave->owner != target)
        goto order_target;

    if (__abs__((int)actor->row - slave->row) > 1 ||
        __abs__((int)actor->column - slave->column) > 1) {
        write_message_line(yell_too_far);
        return 0;
    }

exchange_heading:
    write_message_line(yell_exchange);
    write_message_line(yell_exchange_choices);
exchange_choice:
    key = prompt_item_action();
exchange_process_choice:
    switch (key) {
    case 'g':
        exchange_destination = slave;
        exchange_source = actor;
        break;
    case 't':
        exchange_destination = actor;
        exchange_source = slave;
        break;
    default:
        write_message_line(yell_exchange_nothing);
        position = find_record_by_key_8(slave->records, 0x58);
        if (position != 0) {
            position->kind = 0x94;
            position->amount = 2;
        }
        redraw_current_game_screen();
        return 0;
    }

    if ((item = exchange_object(exchange_source,
                                exchange_destination)) == 0) {
        write_message_line(yell_quit_exchange);
        if (prompt_item_action() == 'n')
            goto exchange_cost;
        goto exchange_done;
    } else if (exchange_destination == slave) {
        definition = &definition_groups[item->group][item->type];
        descriptor = &definition->descriptors[item->variant];
        if ((descriptor->flags & 0x4000) != 0) {
            unlink_actor_node(exchange_destination, item);
            item->row = slave->row;
            item->column = slave->column;
            visit_action_nodes(item->records, 0x3ff, item);
            copy_text(message_buffer, yell_eats_prefix);
            append_text(message_buffer, format_item_display_name(item));
            write_message_line(message_buffer);
            place_map_object(slave->row, slave->column, item);
            remove_actor_record(item, (void far *)1L);
        }
    }

exchange_cost:
    actor->action_count += actor_minimum_value(actor) / 6 + 1;
    write_message_line(yell_more_exchange);
    if ((exchange_key = prompt_item_action()) == 0x1b) {
exchange_done:
        redraw_current_game_screen();
        position = find_record_by_key_8(slave->records, 0x58);
        position->kind = 0x94;
        position->amount = 2;
        ++actor->action_count;
        return 1;
    }
    if (exchange_key != 'n')
        goto exchange_process_choice;
    goto exchange_heading;

order_target:
    position = find_record_by_key_8(slave->records, 0x58);
    if (slave != target)
        goto set_new_target;

command_prompt:
    write_message_line(yell_command_choices);
    key = read_and_echo_key();
    switch (key) {
    case 'c':
        action_c(slave);
        goto action_finished;

    case 'g':
command_get:
        action_g(slave);
        actor->action_count += actor_minimum_value(actor) / 6 + 1;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_get;
        return 1;

    case 'w':
command_wear:
        action_w_for_actor(slave);
        actor->action_count += actor_minimum_value(actor) / 6 + 1;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_wear;
        return 1;

    case 't':
command_take_off:
        action_t_for_actor(slave);
        actor->action_count += actor_minimum_value(actor) / 6 + 1;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_take_off;
        return 1;

    case 0x1b:
        ++actor->action_count;
        write_message_line(yell_aborted);
        return 0;

    default:
        write_message_line(yell_untargeted);
        slave->target = 0;
        actor->action_count += actor_minimum_value(actor) / 6 + 1;
        write_message_line(yell_follows);
        position->kind = 0x94;
        write_message_line(yell_standoff);
        read_text_input(message_buffer);
        key = parse_text_value(message_buffer);
        key = key <= 0 ? 2 : key;
        key = key > 10 ? 10 : key;
        position->amount = key;
        return 1;
    }

set_new_target:
    if (target == 0) {
        write_message_line(yell_moves_location);
        position->kind = 0x95;
        position->amount = (*column_pointer << 8) | *row_pointer;
    } else {
        write_message_line(yell_moves_attack);
        position->kind = 0x94;
        position->amount = 2;
        if (coordinates_differ(slave->row, slave->column,
                               target->row, target->column) == 0)
            write_message_line(yell_cannot_see);
        slave->target = target;
    }

action_finished:
    actor->action_count += actor_minimum_value(actor) / 6 + 1;
    return 1;
}
