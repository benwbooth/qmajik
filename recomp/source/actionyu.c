#include "gstate.h"
/* Ctrl-Y tamed-monster command action recovered from MAJIK.EXE. */

/* The kind-0x58 standing order attached by tame.c: rewriting its
   handler retasks the monster (0x94 attack/follow, 0x95 go to a
   square) and its magnitude carries the standoff distance or the
   packed column<<8|row destination. */
struct yell_order {
    struct yell_order far *next;
    struct yell_order far *previous;
    int kind;                       /* +0x08 record kind (0x58 = standing order) */
    int handler;                    /* +0x0a order: 0x94 attack/follow, 0x95 go to */
    int flags;                      /* +0x0c */
    int tag;                        /* +0x0e */
    int strength;                   /* +0x10 */
    int magnitude;                  /* +0x12 standoff distance, or column<<8|row */
};

/* Item record (catalog 6). */
struct yell_item {
    struct yell_item far *next;
    struct yell_item far *previous;
    int level;                      /* +0x08 the clamped level the factory fills */
    unsigned char quality;          /* +0x0a */
    unsigned char appearance;       /* +0x0b */
    unsigned char grade;            /* +0x0c */
    unsigned char row;              /* +0x0d the square it lies on */
    unsigned char column;           /* +0x0e */
    unsigned char variant;          /* +0x0f variant within the kind's descriptors */
    unsigned int flags;             /* +0x10 0x100 blessed, 0x200 cursed ... */
    unsigned char kind;             /* +0x12 kind within the class table */
    unsigned char class;            /* +0x13 which class table */
    struct yell_order far *effects; /* +0x14 the item's effect chain */
};

/* Creature record (catalog 3). */
struct yell_actor {
    struct yell_actor far *next;
    struct yell_actor far *previous;
    struct yell_order far *effects; /* +0x08 the creature's effect chain */
    struct yell_actor far *owner;   /* +0x0c the creature it is tamed to */
    struct yell_actor far *quarry;  /* +0x10 what it will attack */
    void far *stats;                /* +0x14 */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                /* +0x1c */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 action cost accumulator */
    unsigned char variant;          /* +0x26 */
    unsigned char kind_index;       /* +0x27 */
    unsigned char level;            /* +0x28 */
    unsigned char armour;           /* +0x29 */
    unsigned char shield;           /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
    unsigned char state_flags;      /* +0x2d bit 2 = asleep */
};

/* Grid entry (catalog 9): word indexes into the list tables. */
struct yell_cell {
    unsigned int floor_list;        /* +0x00 indexes the floor lists (0x4_0ACA) */
    unsigned int creature;          /* +0x02 indexes the creature lists (0x4_0ACE) */
    unsigned int record_list;       /* +0x04 indexes the record lists (0x4_0AD2) */
    unsigned int terrain;           /* +0x06 the position's kind word */
};

typedef struct yell_cell yell_map_row[50];

/* Game-state view (catalog 11). */
struct yell_shared_state {
    char game_state_head[0x108];
    yell_map_row far *map;              /* +0x108 grid pointer (0x4_0678) */
    char view_and_event_state[0x33];    /* +0x10c view corner, clock, events ... */
    struct yell_actor far *creature_list;  /* +0x13f live-creature chain head */
    struct yell_actor far *hero;        /* +0x143 the hero pointer (0x4_06B3) */
};

/* Item variant descriptor, 33 bytes (catalog 7). */
struct yell_descriptor {
    char descriptor_head[4];        /* leading fields the catalog leaves unnamed */
    int armour_count;               /* +0x04 armour dice count */
    int armour_faces;               /* +0x06 */
    int armour_base;                /* +0x08 */
    char detail_fields[8];          /* +0x0a fields between the dice and the rank */
    unsigned char rank;             /* +0x12 entry rank */
    unsigned char grade;            /* +0x13 */
    unsigned char appearance;       /* +0x14 */
    void far *enchantments;         /* +0x15 enchantment list, or null */
    void far *properties;           /* +0x19 property list; a zero word ends it */
    unsigned int categories;        /* +0x1d category bits; 0x4000 marks a gift a
                                       tamed monster eats (in-file evidence) */
    unsigned int descriptor_flags;  /* +0x1f 0x200 armour dice, 0x800 quantity dice */
};

/* Item kind entry, 11 bytes (catalog 7). */
struct yell_definition {
    char kind_head[5];                          /* leading kind-entry fields */
    struct yell_descriptor far *descriptors;    /* +0x05 the kind's variant descriptors */
    unsigned int rank_flags;                    /* +0x09 kind rank flags */
};

#define special_shared (*(struct yell_shared_state *)QMAJIK_GAME_DATA_BASE)
typedef struct yell_actor far * far *yell_actor_table;
typedef struct yell_order far * far *yell_field_table;
extern unsigned char actor_detach_error;
#define special_actor_lists \
    (*(yell_actor_table *)(&actor_detach_error + 4U))
#define special_field_lists \
    (*(yell_field_table *)(&actor_detach_error + 8U))
extern unsigned char nd003a;
#define definition_groups \
    ((struct yell_definition far * far *)(&nd003a + 16765U))
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

extern int create_actor_position_record(struct yell_actor far *actor);
extern unsigned int read_key_code(void);
extern struct yell_item far *exchange_object(
    struct yell_actor far *source, struct yell_actor far *destination);
extern int unlink_actor_node(struct yell_actor far *actor,
                             struct yell_item far *item);
extern int visit_action_nodes(struct yell_order far *records,
                              int wanted_kind,
                              struct yell_item far *context);
extern char far *format_item_display_name(struct yell_item far *item);
extern int place_map_object(int row, int column,
                            struct yell_item far *item);
extern void far *remove_actor_record(struct yell_item far *item,
                                     void far *announce_source);
extern int actor_minimum_value(struct yell_actor far *actor);
extern int getch(void);
extern int read_and_echo_key(void);
extern int action_c(struct yell_actor far *actor);
extern int action_g(struct yell_actor far *actor);
extern int action_w_for_actor(struct yell_actor far *actor);
extern int action_t_for_actor(struct yell_actor far *actor);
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

/* The Ctrl-Y yell command: shout at a monster tamed to you to exchange
   goods, relay a cast/get/wear/takeoff order, retarget it (rewriting
   its kind-0x58 standing order), or set its standoff distance; yelling
   at yourself retargets every tamed monster at once. Blocked by
   confusion (kind 0x89) and by silence fields (kind 0x98, catalog 8)
   on either square. */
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
    struct yell_order far *order;
    struct yell_item far *item;
    struct yell_descriptor far *descriptor;
    struct yell_definition far *kind_entry;
    register int key;
    register int exchange_key;

    if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        write_message_line(yell_confused);
        return 0;
    }

    row_pointer = &row;
    column_pointer = &column;
    write_message_line(yell_who);
    if (pick_map_target(actor, row_pointer, column_pointer) == 0)
        return 0;

    slave = special_actor_lists[
        special_shared.map[*row_pointer][*column_pointer].creature];
    if (slave == 0) {
        write_message_line(yell_no_monster);
        return 0;
    }

    if (find_record_by_key_8(
            special_field_lists[
                special_shared.map[slave->row][slave->column].record_list],
            0x98) != 0 ||
        find_record_by_key_8(
            special_field_lists[
                special_shared.map[actor->row][actor->column].record_list],
            0x98) != 0) {
        write_message_line(yell_silence);
        return 0;
    }

    create_actor_position_record(special_shared.hero);
    if (slave->owner != actor && slave != special_shared.hero) {
        write_message_line(yell_not_tamed);
        if ((slave->state_flags & 2) == 0)
            return 0;
        write_message_line(yell_wakes_exclaim);
        select_record_mode(slave, 1);
        return 0;
    }

    if ((slave->state_flags & 2) != 0 &&
        slave != special_shared.hero) {
        write_message_line(yell_wakes);
        select_record_mode(slave, 1);
    }

    if (find_record_by_key_8(slave->effects, 0x89) != 0) {
        write_message_line(yell_slave_confused);
        return 0;
    }

    if (slave == special_shared.hero) {
        write_message_line(yell_all_target);
        pick_map_target(actor, row_pointer, column_pointer);
        target = special_actor_lists[
            special_shared.map[*row_pointer][*column_pointer].creature];
        if (target == special_shared.hero)
            target = 0;

        if (target == 0) {
            write_message_line(yell_clear_targets);
            key = 0;
            if ((key = read_key_code()) != 'y')
                return 0;
        }

        slave = special_shared.creature_list;
        while (slave != 0) {
            if (slave->owner == special_shared.hero &&
                slave != target) {
                slave->quarry = target;
                order = find_record_by_key_8(slave->effects, 0x58);
                if (order != 0) {
                    order->handler = 0x94;
                    order->magnitude = 2;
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
        special_shared.map[*row_pointer][*column_pointer].creature];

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
    key = getch();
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
        order = find_record_by_key_8(slave->effects, 0x58);
        if (order != 0) {
            order->handler = 0x94;
            order->magnitude = 2;
        }
        redraw_current_game_screen();
        return 0;
    }

    if ((item = exchange_object(exchange_source,
                                exchange_destination)) == 0) {
        write_message_line(yell_quit_exchange);
        if (getch() == 'n')
            goto exchange_cost;
        goto exchange_done;
    } else if (exchange_destination == slave) {
        /* Gifts of an eaten category vanish down the monster's gullet. */
        kind_entry = &definition_groups[item->class][item->kind];
        descriptor = &kind_entry->descriptors[item->variant];
        if ((descriptor->categories & 0x4000) != 0) {
            unlink_actor_node(exchange_destination, item);
            item->row = slave->row;
            item->column = slave->column;
            visit_action_nodes(item->effects, 0x3ff, item);
            strcpy(message_buffer, yell_eats_prefix);
            strcat(message_buffer, format_item_display_name(item));
            write_message_line(message_buffer);
            place_map_object(slave->row, slave->column, item);
            remove_actor_record(item, (void far *)1L);
        }
    }

exchange_cost:
    actor->stored_moves += actor_minimum_value(actor) / 6 + 1;
    write_message_line(yell_more_exchange);
    if ((exchange_key = getch()) == 0x1b) {
exchange_done:
        redraw_current_game_screen();
        order = find_record_by_key_8(slave->effects, 0x58);
        order->handler = 0x94;
        order->magnitude = 2;
        ++actor->stored_moves;
        return 1;
    }
    if (exchange_key != 'n')
        goto exchange_process_choice;
    goto exchange_heading;

order_target:
    order = find_record_by_key_8(slave->effects, 0x58);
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
        actor->stored_moves += actor_minimum_value(actor) / 6 + 1;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_get;
        return 1;

    case 'w':
command_wear:
        action_w_for_actor(slave);
        actor->stored_moves += actor_minimum_value(actor) / 6 + 1;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_wear;
        return 1;

    case 't':
command_take_off:
        action_t_for_actor(slave);
        actor->stored_moves += actor_minimum_value(actor) / 6 + 1;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_take_off;
        return 1;

    case 0x1b:
        ++actor->stored_moves;
        write_message_line(yell_aborted);
        return 0;

    default:
        write_message_line(yell_untargeted);
        slave->quarry = 0;
        actor->stored_moves += actor_minimum_value(actor) / 6 + 1;
        write_message_line(yell_follows);
        order->handler = 0x94;
        write_message_line(yell_standoff);
        read_text_input(message_buffer);
        key = atol(message_buffer);
        key = key <= 0 ? 2 : key;
        key = key > 10 ? 10 : key;
        order->magnitude = key;
        return 1;
    }

set_new_target:
    if (target == 0) {
        write_message_line(yell_moves_location);
        order->handler = 0x95;
        order->magnitude = (*column_pointer << 8) | *row_pointer;
    } else {
        write_message_line(yell_moves_attack);
        order->handler = 0x94;
        order->magnitude = 2;
        if (find_visible_actor(slave->row, slave->column,
                               target->row, target->column) == 0)
            write_message_line(yell_cannot_see);
        slave->quarry = target;
    }

action_finished:
    actor->stored_moves += actor_minimum_value(actor) / 6 + 1;
    return 1;
}
