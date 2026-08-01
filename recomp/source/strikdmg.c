/* Definition-driven strike damage and actor cleanup recovered from MAJIK.EXE. */

struct strike_record {
    struct strike_record far *next;
};

struct strike_statistics {
    char unused_00[0x10];
    int health;
};

struct strike_item {
    struct strike_item far *next;
    struct strike_item far *previous;
    char unused_08[0x0a];
    unsigned char type;
    unsigned char group;
};

struct strike_actor {
    struct strike_actor far *next;
    struct strike_actor far *previous;
    struct strike_record far *records;
    struct strike_actor far *owner;
    struct strike_actor far *target;
    struct strike_statistics far *statistics;
    struct strike_item far *inventory;
    char unused_1c[0x0f];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct strike_source {
    char unused_00[8];
    unsigned int definition;
    char unused_0a[8];
    int amount;
};

struct strike_definition {
    char unused_00[5];
    char far *name;
    char unused_09[0x0c];
    int resistance_kind;
    char unused_17[2];
    int roll_bonus;
    char unused_1b[6];
};

struct strike_item_definition {
    char unused_00[5];
    char far *name;
    char unused_09[2];
};

struct strike_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct strike_display_cell strike_display_row[50];

struct strike_shared_state {
    char unused_0000[0x135];
    struct strike_actor far *current_actor;
    char unused_0139[2];
    strike_display_row far *display_map;
    char unused_013f[4];
    struct strike_actor far *player_actor;
};

extern struct strike_shared_state strike_shared;
extern struct strike_definition far strike_definitions[];
extern struct strike_item_definition far *strike_item_groups[];
extern char far strike_message_buffer[];
extern char far burned_item_marker[];
extern char far burst_item_marker[];

extern void set_strike_message_delay(int delay);
extern void copy_strike_message(char far *destination, char far *source);
extern void append_strike_message(char far *destination, char far *source);
extern void display_strike_message(char far *message);
extern void display_player_strike_message(char far *message);
extern void far *strike_position_visible(int first_row, int first_column,
                                         int second_row, int second_column);
extern char far *describe_struck_actor(struct strike_actor far *actor);
extern int calculate_strike_resistance(struct strike_actor far *actor,
                                       int kind);
extern int roll_strike_damage(int base, int count, int bonus);
extern void refresh_struck_actor(struct strike_actor far *actor);
extern int random_strike_value(int limit);
extern int unlink_strike_item(struct strike_actor far *actor,
                              struct strike_item far *item,
                              char far *status_text);
extern void destroy_struck_actor(struct strike_actor far *actor);
extern void set_struck_actor_state(struct strike_actor far *actor,
                                   int state);
extern void finish_struck_actor(struct strike_actor far *actor);
extern struct strike_record far *find_strike_record(
    struct strike_record far *records, int kind);
extern void remove_strike_record(struct strike_actor far *actor,
                                 struct strike_record far *record);

static char strike_message_prefix[] = "a";
static char strike_player_suffix[] = " hits you!";
static char strike_observer_separator[] = " hits the ";
static char strike_message_suffix[] = "!";
static char strike_observer_prefix[] = "the ";
static char strike_player_resisted[] = "you resist the effect!";
static char strike_observer_resisted[] = " resists the effect!";
static char burned_item_status[] = "burned";
static char burst_item_status[] = "burst";
static char strike_wake_message[] = "it wakes up....";

int resolve_strike_damage(struct strike_actor far *actor,
                          struct strike_source far *source)
{
    struct strike_record far *record;
    struct strike_item far *item;
    int resistance;
    register unsigned int definition;
    register int damage;

    definition = source->definition & 0x7fff;
    strike_shared.display_map[actor->row][actor->column].flags |= 1;

    if (strike_shared.player_actor == actor) {
        set_strike_message_delay(15);
        copy_strike_message(strike_message_buffer, strike_message_prefix);
        append_strike_message(strike_message_buffer,
                              strike_definitions[definition].name);
        append_strike_message(strike_message_buffer, strike_player_suffix);
        display_player_strike_message(strike_message_buffer);
        goto strike_message_done;
    }
    if (strike_position_visible(
                   strike_shared.player_actor->row,
                   strike_shared.player_actor->column,
                   actor->row, actor->column) != 0) {
        set_strike_message_delay(15);
        copy_strike_message(strike_message_buffer, strike_message_prefix);
        append_strike_message(strike_message_buffer,
                              strike_definitions[definition].name);
        append_strike_message(strike_message_buffer,
                              strike_observer_separator);
        append_strike_message(strike_message_buffer,
                              describe_struck_actor(actor));
        append_strike_message(strike_message_buffer, strike_message_suffix);
        display_strike_message(strike_message_buffer);
    }

    if (strike_shared.current_actor != actor && actor->owner == 0 &&
        strike_shared.current_actor == strike_shared.player_actor)
        actor->target = strike_shared.current_actor;

strike_message_done:
    resistance = calculate_strike_resistance(
        actor, strike_definitions[definition].resistance_kind);
    if (strike_shared.player_actor != actor)
        resistance = resistance * 3;
    resistance = resistance > 90 ? 90 : resistance;

    damage = roll_strike_damage(
        1, source->amount / 7 + 1,
        strike_definitions[definition].roll_bonus);
    damage += 2;
    damage -= (damage * resistance) / 100;
    damage = damage < 0 ? 0 : damage;

    if (damage == 0) {
        if (strike_shared.player_actor == actor) {
            display_strike_message(strike_player_resisted);
        } else if (strike_position_visible(
                       strike_shared.player_actor->row,
                       strike_shared.player_actor->column,
                       actor->row, actor->column) != 0) {
            copy_strike_message(strike_message_buffer,
                                strike_observer_prefix);
            append_strike_message(strike_message_buffer,
                                  describe_struck_actor(actor));
            append_strike_message(strike_message_buffer,
                                  strike_observer_resisted);
            display_strike_message(strike_message_buffer);
        }
    }

    actor->statistics->health -= damage;
    if (strike_shared.player_actor == actor)
        refresh_struck_actor(actor);

    if (strike_shared.player_actor == actor) {
        if ((definition == 0x26 || definition == 0x4f ||
             definition == 0x12 || definition == 0x38 ||
             definition == 0x3e) &&
            random_strike_value(100) < source->amount) {
            item = actor->inventory;
            while (item != 0) {
                if (strike_item_groups[item->group][item->type].name ==
                        burned_item_marker &&
                    random_strike_value(100) < 34) {
                    unlink_strike_item(actor, item, burned_item_status);
                    break;
                }
                item = item->next;
            }
        }

        if ((definition == 0x51 || definition == 0x14 ||
             definition == 0x37 || definition == 0x3d) &&
            random_strike_value(100) < source->amount) {
            item = actor->inventory;
            while (item != 0) {
                if (strike_item_groups[item->group][item->type].name ==
                        burst_item_marker &&
                    random_strike_value(100) < 34) {
                    unlink_strike_item(actor, item, burst_item_status);
                    break;
                }
                item = item->next;
            }
        }
    }

    if (actor->statistics->health < 0) {
        destroy_struck_actor(actor);
        return 1;
    }

    if ((actor->flags & 2) != 0) {
        set_struck_actor_state(actor, 1);
        if (strike_position_visible(
                strike_shared.player_actor->row,
                strike_shared.player_actor->column,
                actor->row, actor->column) != 0)
            display_strike_message(strike_wake_message);
    }

    finish_struck_actor(actor);
    if ((record = find_strike_record(actor->records, 0x1a)) != 0)
        remove_strike_record(actor, record);
    return 0;
}
