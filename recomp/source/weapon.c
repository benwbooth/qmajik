#include "gstate.h"
/* Weapon-impact and equipment-damage resolution recovered from MAJIK.EXE. */

struct weapon_stats {
    char unused_00[0x10];
    int current_value;
};

struct weapon_item {
    struct weapon_item far *next;
    char unused_04[6];
    unsigned char amount;
};

struct weapon_actor {
    char unused_00[0x14];
    struct weapon_stats far *stats;
    struct weapon_item far *items;
    char unused_1c[0x0f];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct weapon_effect {
    char unused_00[0x0c];
    unsigned int kind;
    char unused_0e[4];
    int strength;
};

struct weapon_shared_state {
    char unused_0000[0x143];
    struct weapon_actor far *focus_actor;
};

#define weapon_shared \
    (*(struct weapon_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define weapon_message_buffer shared_message_buffer
extern int random_below();
extern int play_sound_effect();
extern int write_message_line();
extern int strcpy();
extern int strcat();
extern char far * format_item_display_name();
extern int unlink_inventory_node();
extern long find_visible_actor();
extern char far * describe_related_owner();
extern int count_effect_amount();
extern void far * destroy_actor();

static char focus_hit_message[] = "the acid burns you";
static char focus_glance_message[] = "you are surrounded by acid";
static char item_damage_prefix[] = "the";
static char item_damage_suffix[] = " in your pack corrodes!";
static char broken_item_reason[] = "crumbled";
#ifndef remote_hit_prefix
static char remote_hit_prefix[] = "the ";
#endif
static char remote_hit_suffix[] = " is burned by acid";

int resolve_weapon_impact(struct weapon_actor far *actor,
                          struct weapon_effect far *effect)
{
    struct weapon_item far *item;
    register int damage;
    register int resistance;

    if ((actor->flags & 0x80) != 0)
        return 1;
    if (effect->kind == 0x80)
        return 1;
    if (random_below(4) - 1 == 0)
        return 0;

    damage = effect->strength;
    if (weapon_shared.focus_actor == actor) {
        play_sound_effect(0x13);
        if (random_below(10) < 6)
            write_message_line(focus_hit_message);
        else
            write_message_line(focus_glance_message);

        if (random_below(100) < effect->strength) {
            item = actor->items;
            while (item != 0) {
                if (random_below(100) < 34) {
                    item->amount = item->amount - 1;
                    strcpy(weapon_message_buffer,
                                     item_damage_prefix);
                    strcat(weapon_message_buffer,
                                       format_item_display_name(item));
                    strcat(weapon_message_buffer,
                                       item_damage_suffix);
                    write_message_line(weapon_message_buffer);
                    if (item->amount <= 0) {
                        unlink_inventory_node(actor, item,
                                                  broken_item_reason);
                        break;
                    }
                }
                item = item->next;
            }
        }
    }
    else if (random_below(10) < 6) {
        if (find_visible_actor(weapon_shared.focus_actor->row,
                               weapon_shared.focus_actor->column,
                               actor->row, actor->column) != 0) {
            strcpy(weapon_message_buffer, remote_hit_prefix);
            strcat(weapon_message_buffer,
                               describe_related_owner(actor));
            strcat(weapon_message_buffer,
                               remote_hit_suffix);
            write_message_line(weapon_message_buffer);
        }
    }

    resistance = count_effect_amount(actor, 0x44);
    if (weapon_shared.focus_actor != actor)
        resistance *= 3;
    resistance = resistance > 90 ? 90 : resistance;
    damage -= damage * resistance / 100;
    damage = damage < 0 ? 0 : damage / 2;
    actor->stats->current_value -= damage;
    if (actor->stats->current_value < 0) {
        destroy_actor(actor);
        return 1;
    }
    return 0;
}
