#include "items.h"
#include "gstate.h"
/* Tamed-monster command. Recovered from MAJIK.EXE. */

enum yell_layout {
    YELL_SHARED_VIEW_EVENT_BYTES = 51,
    YELL_DESCRIPTOR_DETAIL_BYTES = 8
};

enum yell_order_handler {
    YELL_ATTACK_OR_FOLLOW_HANDLER = 148,
    YELL_MOVE_TO_POSITION_HANDLER = 149
};

enum yell_rule {
    YELL_DEFAULT_STANDOFF_DISTANCE = 2,
    YELL_ADJACENT_DISTANCE = 1,
    YELL_COMMAND_MOVE_DIVISOR = 6,
    YELL_COMMAND_MOVE_BONUS = 1,
    YELL_ESCAPE_KEY = 27,
    YELL_STANDOFF_MINIMUM = 2,
    YELL_STANDOFF_MAXIMUM = 10,
    YELL_TARGET_COLUMN_SHIFT = 8
};

#define YELL_MONSTER_EATS_CATEGORY 0x4000
#define YELL_REMOVE_ITEM_ANNOUNCED ((void far *)1L)

/* The standing order attached by tame.c: rewriting its
   handler retasks the monster (attack/follow or go to a
   square) and its magnitude carries the standoff distance or the
   packed column<<8|row destination. */
struct yell_order {
    struct yell_order far *next;
    struct yell_order far *previous;
    int kind;                       /* +0x08 standing-order kind */
    int handler;                    /* +0x0a order handler */
    int flags;                      /* +0x0c */
    int tag;                        /* +0x0e */
    int strength;                   /* +0x10 */
    int magnitude;                  /* +0x12 standoff distance, or column<<8|row */
};

/* Item record (catalog 6). */
/* Creature record (catalog 3). */
struct yell_actor {
    struct yell_actor far *next;
    struct yell_actor far *previous;
    struct yell_order far *effects; /* +0x08 the creature's effect chain */
    struct yell_actor far *owner;   /* +0x0c the creature it is tamed to */
    struct yell_actor far *quarry;  /* +0x10 what it will attack */
    void far *stats;                /* +0x14 */
    void far *inventory;      /* +0x18 carried-item chain */
    void far *slots;                /* +0x1c */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];
                                    /* +0x20 allocator-cleared words */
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
typedef qmajik_index_cell yell_map_row[QMAJIK_MAP_COLUMNS];

/* Game-state view (catalog 11). */
struct yell_shared_state {
    char game_state_head[QMAJIK_GRID_POINTER_OFFSET];
    yell_map_row far *map;              /* +0x108 grid pointer (0x4_0678) */
    char view_and_event_state[YELL_SHARED_VIEW_EVENT_BYTES];
                                    /* +0x10c view corner, clock, events */
    struct yell_actor far *creature_list;  /* +0x13f live-creature chain head */
    struct yell_actor far *hero;        /* +0x143 the hero pointer (0x4_06B3) */
};

/* Item variant descriptor, 33 bytes (catalog 7). */
/* Item kind entry, 11 bytes (catalog 7). */
#define special_shared (*(struct yell_shared_state *)QMAJIK_GAME_DATA_BASE)
typedef struct yell_actor far * far *yell_actor_table;
typedef struct yell_order far * far *yell_field_table;
extern unsigned char floor_list_table;
#define special_actor_lists \
    (*(yell_actor_table *)(&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#define special_field_lists \
    (*(yell_field_table *) \
         (&floor_list_table + 2 * QMAJIK_FAR_POINTER_BYTES))
extern unsigned char item_definition_data;
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

extern int create_actor_position_record(struct yell_actor far *actor);
extern unsigned int read_key_code(void);
extern qmajik_item far *exchange_object(
    struct yell_actor far *source, struct yell_actor far *destination);
extern int unlink_actor_node(struct yell_actor far *actor,
                             qmajik_item far *item);
extern int any_effect_handles(struct yell_order far *records,
                              int wanted_kind,
                              qmajik_item far *context);
extern char far *format_item_display_name(qmajik_item far *item);
extern int place_on_map(int row, int column,
                            qmajik_item far *item);
extern void far *remove_actor_record(qmajik_item far *item,
                                     void far *announce_source);
extern int pace_after_effects(struct yell_actor far *actor);
extern int getch(void);
extern int read_and_echo_key(void);
extern int cast_spell(struct yell_actor far *actor);
extern int get_item_from_pack(struct yell_actor far *actor);
extern int action_w_for_actor(struct yell_actor far *actor);
extern int action_t_for_actor(struct yell_actor far *actor);
extern int __abs__(int operand);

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
   its standing order), or set its standoff distance; yelling
   at yourself retargets every tamed monster at once. Blocked by
   confusion and by silence fields
   on either square. */
int yell_at_tamed_monster(struct yell_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    struct yell_actor far *tamed_monster;
    struct yell_actor far *target_actor;
    struct yell_actor far *exchange_destination;
    struct yell_actor far *exchange_source;
    struct yell_order far *standing_order;
    qmajik_item far *transferred_item;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int key;
    register int exchange_key;

    if (find_record_by_kind(actor->effects,
                            QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(yell_confused);
        return 0;
    }

    row_pointer = &row;
    column_pointer = &column;
    write_message_line(yell_who);
    if (pick_map_target(actor, row_pointer, column_pointer) == 0)
        return 0;

    tamed_monster = special_actor_lists[
        special_shared.map[*row_pointer][*column_pointer].creature];
    if (tamed_monster == 0) {
        write_message_line(yell_no_monster);
        return 0;
    }

    if (find_record_by_kind(
            special_field_lists[
                special_shared.map[tamed_monster->row]
                                  [tamed_monster->column].record_list],
            QMAJIK_EFFECT_SILENCING_FIELD) != 0 ||
        find_record_by_kind(
            special_field_lists[
                special_shared.map[actor->row][actor->column].record_list],
            QMAJIK_EFFECT_SILENCING_FIELD) != 0) {
        write_message_line(yell_silence);
        return 0;
    }

    create_actor_position_record(special_shared.hero);
    if (tamed_monster->owner != actor &&
        tamed_monster != special_shared.hero) {
        write_message_line(yell_not_tamed);
        if ((tamed_monster->state_flags & QMAJIK_CREATURE_ASLEEP) == 0)
            return 0;
        write_message_line(yell_wakes_exclaim);
        set_record_state(tamed_monster, QMAJIK_CREATURE_HUNTING);
        return 0;
    }

    if ((tamed_monster->state_flags & QMAJIK_CREATURE_ASLEEP) != 0 &&
        tamed_monster != special_shared.hero) {
        write_message_line(yell_wakes);
        set_record_state(tamed_monster, QMAJIK_CREATURE_HUNTING);
    }

    if (find_record_by_kind(tamed_monster->effects,
                            QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(yell_slave_confused);
        return 0;
    }

    if (tamed_monster == special_shared.hero) {
        write_message_line(yell_all_target);
        pick_map_target(actor, row_pointer, column_pointer);
        target_actor = special_actor_lists[
            special_shared.map[*row_pointer][*column_pointer].creature];
        if (target_actor == special_shared.hero)
            target_actor = 0;

        if (target_actor == 0) {
            write_message_line(yell_clear_targets);
            key = 0;
            if ((key = read_key_code()) != 'y')
                return 0;
        }

        tamed_monster = special_shared.creature_list;
        while (tamed_monster != 0) {
            if (tamed_monster->owner == special_shared.hero &&
                tamed_monster != target_actor) {
                tamed_monster->quarry = target_actor;
                standing_order = find_record_by_kind(
                    tamed_monster->effects, QMAJIK_EFFECT_TAMED_ORDER);
                if (standing_order != 0) {
                    standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
                    standing_order->magnitude =
                        YELL_DEFAULT_STANDOFF_DISTANCE;
                }
            }
            tamed_monster = tamed_monster->next;
        }
        if (key != 'y')
            write_message_line(yell_all_attack);
        goto action_finished;
    }

    write_message_line(yell_select_target);
    pick_map_target(actor, row_pointer, column_pointer);
    target_actor = special_actor_lists[
        special_shared.map[*row_pointer][*column_pointer].creature];

    if (tamed_monster->owner != target_actor)
        goto order_target;

    if (__abs__((int)actor->row - tamed_monster->row) >
            YELL_ADJACENT_DISTANCE ||
        __abs__((int)actor->column - tamed_monster->column) >
            YELL_ADJACENT_DISTANCE) {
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
        exchange_destination = tamed_monster;
        exchange_source = actor;
        break;
    case 't':
        exchange_destination = actor;
        exchange_source = tamed_monster;
        break;
    default:
        write_message_line(yell_exchange_nothing);
        standing_order = find_record_by_kind(
            tamed_monster->effects, QMAJIK_EFFECT_TAMED_ORDER);
        if (standing_order != 0) {
            standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
            standing_order->magnitude = YELL_DEFAULT_STANDOFF_DISTANCE;
        }
        redraw_current_game_screen();
        return 0;
    }

    if ((transferred_item = exchange_object(
             exchange_source, exchange_destination)) == 0) {
        write_message_line(yell_quit_exchange);
        if (getch() == 'n')
            goto exchange_cost;
        goto exchange_done;
    } else if (exchange_destination == tamed_monster) {
        /* Gifts of an eaten category vanish down the monster's gullet. */
        kind_entry = &definition_groups[transferred_item->item_class]
                                       [transferred_item->kind];
        descriptor = &kind_entry->variants[transferred_item->variant];
        if ((descriptor->categories & YELL_MONSTER_EATS_CATEGORY) != 0) {
            unlink_actor_node(exchange_destination, transferred_item);
            transferred_item->row = tamed_monster->row;
            transferred_item->column = tamed_monster->column;
            any_effect_handles(transferred_item->effects,
                               QMAJIK_TAG_ITEM_USE, transferred_item);
            strcpy(message_buffer, yell_eats_prefix);
            strcat(message_buffer,
                   format_item_display_name(transferred_item));
            write_message_line(message_buffer);
            place_on_map(tamed_monster->row, tamed_monster->column,
                         transferred_item);
            remove_actor_record(transferred_item,
                                YELL_REMOVE_ITEM_ANNOUNCED);
        }
    }

exchange_cost:
    actor->stored_moves += pace_after_effects(actor) /
                               YELL_COMMAND_MOVE_DIVISOR +
                           YELL_COMMAND_MOVE_BONUS;
    write_message_line(yell_more_exchange);
    if ((exchange_key = getch()) == YELL_ESCAPE_KEY) {
exchange_done:
        redraw_current_game_screen();
        standing_order = find_record_by_kind(
            tamed_monster->effects, QMAJIK_EFFECT_TAMED_ORDER);
        standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
        standing_order->magnitude = YELL_DEFAULT_STANDOFF_DISTANCE;
        ++actor->stored_moves;
        return 1;
    }
    if (exchange_key != 'n')
        goto exchange_process_choice;
    goto exchange_heading;

order_target:
    standing_order = find_record_by_kind(
        tamed_monster->effects, QMAJIK_EFFECT_TAMED_ORDER);
    if (tamed_monster != target_actor)
        goto set_new_target;

command_prompt:
    write_message_line(yell_command_choices);
    key = read_and_echo_key();
    switch (key) {
    case 'c':
        cast_spell(tamed_monster);
        goto action_finished;

    case 'g':
command_get:
        get_item_from_pack(tamed_monster);
        actor->stored_moves += pace_after_effects(actor) /
                                   YELL_COMMAND_MOVE_DIVISOR +
                               YELL_COMMAND_MOVE_BONUS;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_get;
        return 1;

    case 'w':
command_wear:
        action_w_for_actor(tamed_monster);
        actor->stored_moves += pace_after_effects(actor) /
                                   YELL_COMMAND_MOVE_DIVISOR +
                               YELL_COMMAND_MOVE_BONUS;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_wear;
        return 1;

    case 't':
command_take_off:
        action_t_for_actor(tamed_monster);
        actor->stored_moves += pace_after_effects(actor) /
                                   YELL_COMMAND_MOVE_DIVISOR +
                               YELL_COMMAND_MOVE_BONUS;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_take_off;
        return 1;

    case YELL_ESCAPE_KEY:
        ++actor->stored_moves;
        write_message_line(yell_aborted);
        return 0;

    default:
        write_message_line(yell_untargeted);
        tamed_monster->quarry = 0;
        actor->stored_moves += pace_after_effects(actor) /
                                   YELL_COMMAND_MOVE_DIVISOR +
                               YELL_COMMAND_MOVE_BONUS;
        write_message_line(yell_follows);
        standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
        write_message_line(yell_standoff);
        read_text_input(message_buffer);
        key = atol(message_buffer);
        key = key <= 0 ? YELL_STANDOFF_MINIMUM : key;
        key = key > YELL_STANDOFF_MAXIMUM
                  ? YELL_STANDOFF_MAXIMUM
                  : key;
        standing_order->magnitude = key;
        return 1;
    }

set_new_target:
    if (target_actor == 0) {
        write_message_line(yell_moves_location);
        standing_order->handler = YELL_MOVE_TO_POSITION_HANDLER;
        standing_order->magnitude =
            (*column_pointer << YELL_TARGET_COLUMN_SHIFT) | *row_pointer;
    } else {
        write_message_line(yell_moves_attack);
        standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
        standing_order->magnitude = YELL_DEFAULT_STANDOFF_DISTANCE;
        if (find_visible_actor(tamed_monster->row, tamed_monster->column,
                               target_actor->row,
                               target_actor->column) == 0)
            write_message_line(yell_cannot_see);
        tamed_monster->quarry = target_actor;
    }

action_finished:
    actor->stored_moves += pace_after_effects(actor) /
                               YELL_COMMAND_MOVE_DIVISOR +
                           YELL_COMMAND_MOVE_BONUS;
    return 1;
}
