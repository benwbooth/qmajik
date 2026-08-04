#include "gstate.h"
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

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#define strike_shared \
    (*(struct strike_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define strike_definitions \
    ((struct strike_definition far *)(&type_data_tail - 4257U))
#define strike_item_groups \
    ((struct strike_item_definition far * far *)(&nd003a + 16765U))
#define burned_item_marker ((char far *)(&nd003a + 9846U))
#define burst_item_marker ((char far *)(&nd003a + 10869U))
#else
extern struct strike_shared_state strike_shared;
extern struct strike_definition far strike_definitions[];
extern struct strike_item_definition far *strike_item_groups[];
extern char far burned_item_marker[];
extern char far burst_item_marker[];
#endif
#ifndef strike_message_buffer
extern char far strike_message_buffer[];
#endif
extern int count_effect_amount();
extern int add_random_rolls();
extern int draw_hit_points();
#ifdef QMAJIK_STRIKE_ITEM_TRANSLATION_UNIT
#define unlink_strike_item(actor, item, status)                         \
    unlink_inventory_node((struct inventory_owner far *)(actor),        \
                          (struct inventory_node far *)(item), (status))
#else
extern int unlink_strike_item(struct strike_actor far *actor,
                              struct strike_item far *item,
                              char far *status_text);
#endif
extern int visible_actor_reaction();

static char strike_message_prefix[] = "a";
static char strike_player_suffix[] = " hits you!";
static char strike_observer_separator[] = " hits the ";
#ifndef strike_message_suffix
static char strike_message_suffix[] = "!";
#endif
#ifndef strike_observer_prefix
static char strike_observer_prefix[] = "the ";
#endif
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
        play_sound_effect(15);
        strcpy(strike_message_buffer, strike_message_prefix);
        strcat(strike_message_buffer,
               strike_definitions[definition].name);
        strcat(strike_message_buffer, strike_player_suffix);
        write_message_line(strike_message_buffer);
        goto strike_message_done;
    }
    if (find_visible_actor(
                   strike_shared.player_actor->row,
                   strike_shared.player_actor->column,
                   actor->row, actor->column) != 0) {
        play_sound_effect(15);
        strcpy(strike_message_buffer, strike_message_prefix);
        strcat(strike_message_buffer,
               strike_definitions[definition].name);
        strcat(strike_message_buffer, strike_observer_separator);
        strcat(strike_message_buffer, describe_related_owner(actor));
        strcat(strike_message_buffer, strike_message_suffix);
        write_message_line(strike_message_buffer);
    }

    if (strike_shared.current_actor != actor && actor->owner == 0 &&
        strike_shared.current_actor == strike_shared.player_actor)
        actor->target = strike_shared.current_actor;

strike_message_done:
    resistance = count_effect_amount(
        actor, strike_definitions[definition].resistance_kind);
    if (strike_shared.player_actor != actor)
        resistance = resistance * 3;
    resistance = resistance > 90 ? 90 : resistance;

    damage = add_random_rolls(
        1, source->amount / 7 + 1,
        strike_definitions[definition].roll_bonus);
    damage += 2;
    damage -= (damage * resistance) / 100;
    damage = damage < 0 ? 0 : damage;

    if (damage == 0) {
        if (strike_shared.player_actor == actor) {
            write_message_line(strike_player_resisted);
        } else if (find_visible_actor(
                       strike_shared.player_actor->row,
                       strike_shared.player_actor->column,
                       actor->row, actor->column) != 0) {
            strcpy(strike_message_buffer, strike_observer_prefix);
            strcat(strike_message_buffer, describe_related_owner(actor));
            strcat(strike_message_buffer, strike_observer_resisted);
            write_message_line(strike_message_buffer);
        }
    }

    actor->statistics->health -= damage;
    if (strike_shared.player_actor == actor)
        draw_hit_points(actor);

    if (strike_shared.player_actor == actor) {
        if ((definition == 0x26 || definition == 0x4f ||
             definition == 0x12 || definition == 0x38 ||
             definition == 0x3e) &&
            random_below(100) < source->amount) {
            item = actor->inventory;
            while (item != 0) {
                if (strike_item_groups[item->group][item->type].name ==
                        burned_item_marker &&
                    random_below(100) < 34) {
                    unlink_strike_item(actor, item, burned_item_status);
                    break;
                }
                item = item->next;
            }
        }

        if ((definition == 0x51 || definition == 0x14 ||
             definition == 0x37 || definition == 0x3d) &&
            random_below(100) < source->amount) {
            item = actor->inventory;
            while (item != 0) {
                if (strike_item_groups[item->group][item->type].name ==
                        burst_item_marker &&
                    random_below(100) < 34) {
                    unlink_strike_item(actor, item, burst_item_status);
                    break;
                }
                item = item->next;
            }
        }
    }

    if (actor->statistics->health < 0) {
        destroy_actor(actor);
        return 1;
    }

    if ((actor->flags & 2) != 0) {
        select_record_mode(actor, 1);
        if (find_visible_actor(
                strike_shared.player_actor->row,
                strike_shared.player_actor->column,
                actor->row, actor->column) != 0)
            write_message_line(strike_wake_message);
    }

    visible_actor_reaction(actor);
    if ((record = find_record_by_key_8(actor->records, 0x1a)) != 0)
        remove_actor_effect_chain(actor, record);
    return 0;
}

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#undef burst_item_marker
#undef burned_item_marker
#undef strike_item_groups
#undef strike_definitions
#undef strike_shared
#endif
