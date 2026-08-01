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

extern struct weapon_shared_state weapon_shared;
extern char far weapon_message_buffer[];
extern int weapon_random(int limit);
extern void set_weapon_mode(int mode);
extern void show_weapon_message(char far *message);
extern void copy_weapon_text(char far *destination, char far *source);
extern void append_weapon_text(char far *destination, char far *source);
extern char far *weapon_item_name(struct weapon_item far *item);
extern void remove_broken_weapon_item(struct weapon_actor far *actor,
                                      struct weapon_item far *item,
                                      char far *reason);
extern void far *weapon_line_target(int first_row, int first_column,
                                    int second_row, int second_column);
extern char far *weapon_actor_name(struct weapon_actor far *actor);
extern int weapon_resistance(struct weapon_actor far *actor, int kind);
extern void kill_weapon_actor(struct weapon_actor far *actor);

static char focus_hit_message[] = "focus hit";
static char focus_glance_message[] = "focus glance";
static char item_damage_prefix[] = "item damage ";
static char item_damage_suffix[] = " damaged";
static char broken_item_reason[] = "broken";
static char remote_hit_prefix[] = "remote hit ";
static char remote_hit_suffix[] = " struck";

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
    if (weapon_random(4) - 1 == 0)
        return 0;

    damage = effect->strength;
    if (weapon_shared.focus_actor == actor) {
        set_weapon_mode(0x13);
        if (weapon_random(10) < 6)
            show_weapon_message(focus_hit_message);
        else
            show_weapon_message(focus_glance_message);

        if (weapon_random(100) < effect->strength) {
            item = actor->items;
            while (item != 0) {
                if (weapon_random(100) < 34) {
                    item->amount = item->amount - 1;
                    copy_weapon_text(weapon_message_buffer,
                                     item_damage_prefix);
                    append_weapon_text(weapon_message_buffer,
                                       weapon_item_name(item));
                    append_weapon_text(weapon_message_buffer,
                                       item_damage_suffix);
                    show_weapon_message(weapon_message_buffer);
                    if (item->amount <= 0) {
                        remove_broken_weapon_item(actor, item,
                                                  broken_item_reason);
                        break;
                    }
                }
                item = item->next;
            }
        }
    }
    else if (weapon_random(10) < 6) {
        if (weapon_line_target(weapon_shared.focus_actor->row,
                               weapon_shared.focus_actor->column,
                               actor->row, actor->column) != 0) {
            copy_weapon_text(weapon_message_buffer, remote_hit_prefix);
            append_weapon_text(weapon_message_buffer,
                               weapon_actor_name(actor));
            append_weapon_text(weapon_message_buffer,
                               remote_hit_suffix);
            show_weapon_message(weapon_message_buffer);
        }
    }

    resistance = weapon_resistance(actor, 0x44);
    if (weapon_shared.focus_actor != actor)
        resistance *= 3;
    resistance = resistance > 90 ? 90 : resistance;
    damage -= damage * resistance / 100;
    damage = damage < 0 ? 0 : damage / 2;
    actor->stats->current_value -= damage;
    if (actor->stats->current_value < 0) {
        kill_weapon_actor(actor);
        return 1;
    }
    return 0;
}
