#include "gstate.h"
/* Thrown-item impact, damage, messaging, and breakage handling. */

struct impact_record {
    struct impact_record far *next;
    char unused_04[0x0e];
    int amount;
};

struct impact_statistics {
    char unused_00[0x10];
    int health;
    char unused_12[9];
    unsigned char resistance;
};

struct impact_actor {
    char unused_00[8];
    struct impact_record far *records;
    struct impact_actor far *owner;
    struct impact_actor far *target;
    struct impact_statistics far *statistics;
    char unused_18[0x0c];
    int accumulated_action;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char state_flags;
};

struct impact_item {
    char unused_00[0x0b];
    unsigned char force;
    char unused_0c[3];
    unsigned char variant;
    unsigned int behavior;
    unsigned char type;
    unsigned char group;
    struct impact_record far *records;
};

struct impact_variant_definition {
    char unused_00[0x0a];
    int dice_count;
    int dice_sides;
    int dice_base;
    char unused_10[0x0f];
    unsigned int flags;
};

struct impact_item_definition {
    char unused_00[5];
    struct impact_variant_definition far *variants;
    char unused_09[2];
};

struct impact_shared_state {
    char unused_0000[0x135];
    struct impact_actor far *current_actor;
    char unused_0139[0x0a];
    struct impact_actor far *player_actor;
};

extern unsigned char nd003a;
extern char far shared_message_buffer[];
#define impact_shared \
    (*(struct impact_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define impact_definition_groups \
    ((struct impact_item_definition far * far *) \
         (&nd003a + 16765U))
#define impact_message_buffer shared_message_buffer

extern int play_sound_effect(int effect);
extern long find_visible_actor(int first_row, int first_column, int second_row, int second_column);
extern char far *format_item_display_name(void far *item);
extern char far *describe_related_owner(void far *actor);
extern int sprintf(char far *destination, char far *format, ...);
extern int strcat(char far *destination, char far *source);
extern int write_message_line(char far *message);
extern int place_map_object();
extern void far *find_record_by_key_8(void far *records, int kind);
extern void remove_actor_effect_chain(struct impact_actor far *actor,
                                 struct impact_record far *record);
extern int add_random_rolls(int base, int count, int sides);
extern int visit_action_nodes(void far *records, int kind, void far *owner);
extern void far *find_record_by_key_14();
extern int intercept_damage_with_shield();
extern int total_actor_effect(void far *actor, int kind, int value);
extern int apply_material_reaction(struct impact_actor far *actor,
                                struct impact_item far *item, int amount);
extern int path_reaches_coordinate(void far *actor, int row, int column);
extern int select_record_mode(void far *record, int mode);
extern void far *destroy_actor(void far *actor);
extern int random_below(int limit);
extern void far *remove_actor_record(void far *actor, void far *source);

#ifdef QMAJIK_NATIVE_DATA_C172
#define other_actor_impact_format ((char near *)&nd006 + 2503)
#define player_impact_format ((char near *)&nd006 + 2519)
#define shattered_impact_message ((char near *)&nd006 + 2534)
#define interrupted_impact_message ((char near *)&nd006 + 2549)
#define waking_impact_format ((char near *)&nd006 + 2574)
#define waking_impact_suffix ((char near *)&nd006 + 2581)
#else
static char other_actor_impact_format[] = "the%s hits the ";
static char player_impact_format[] = "the%s hits you";
static char shattered_impact_message[] = "it shatters!!!";
static char interrupted_impact_message[] = "the spell is interrupted";
static char waking_impact_format[] = "the %s";
static char waking_impact_suffix[] = " wakes up";
#endif

int resolve_item_impact(struct impact_actor far *actor,
                        struct impact_item far *item)
{
    struct impact_variant_definition far *definition;
    struct impact_variant_definition far *variants;
    struct impact_record far *record;
    register int amount;
    register int resistance;

    if ((impact_shared.player_actor != actor &&
         (impact_shared.current_actor == impact_shared.player_actor ||
          impact_shared.current_actor->owner != 0)) ||
        (impact_shared.current_actor->owner != 0 && actor->owner == 0)) {
        actor->target = impact_shared.current_actor;
        actor->state_flags &= 0xfe;
    }

    play_sound_effect(3);
    if (find_visible_actor(impact_shared.player_actor->row,
                                impact_shared.player_actor->column,
                                actor->row, actor->column) != 0) {
        if (impact_shared.player_actor != actor) {
            sprintf(impact_message_buffer,
                                  other_actor_impact_format,
                                  format_item_display_name(item));
            strcat(impact_message_buffer,
                                  describe_related_owner(actor));
        } else {
            sprintf(impact_message_buffer,
                                  player_impact_format,
                                  format_item_display_name(item));
        }
        write_message_line(impact_message_buffer);
    }

    place_map_object(actor->row, actor->column, item);
    if ((actor->flags & 0x80) != 0)
        return 1;

    if ((record = find_record_by_key_8(actor->records, 0x1a)) != 0)
        remove_actor_effect_chain(actor, record);

    amount = 0;
    variants = impact_definition_groups[item->group][item->type].variants;
    definition = &variants[item->variant];
    if ((definition->flags & 0x100) != 0) {
        amount += add_random_rolls(definition->dice_base,
                                    definition->dice_count,
                                    definition->dice_sides);
    } else {
        amount = item->force / 7 + 1;
    }

    visit_action_nodes(item->records, 0x402, actor);
    if (item->behavior != 0x80 && random_below(20) < 11 &&
        find_record_by_key_14(item->records, 0x41c) != 0) {
        if (path_reaches_coordinate(impact_shared.player_actor,
                                       actor->row, actor->column) != 0)
            write_message_line(shattered_impact_message);
        play_sound_effect(4);
        visit_action_nodes(item->records, 0x41c, item);
        goto damage_item;
    }

    amount = intercept_damage_with_shield(actor, amount);
    resistance = total_actor_effect(actor, 0x40a,
                                   actor->statistics->resistance);
    amount = amount - (amount * resistance) / 100;
    amount = apply_material_reaction(actor, item, amount);
    actor->statistics->health -= amount;

    if ((actor->flags & 0x80) == 0 && (actor->flags & 1) == 0) {
        if (impact_shared.player_actor == actor) {
            if ((actor->flags & 4) != 0) {
                write_message_line(interrupted_impact_message);
                select_record_mode(actor, 1);
            }
        } else if ((actor->flags & 2) != 0) {
            sprintf(impact_message_buffer,
                                  waking_impact_format,
                                  describe_related_owner(actor));
            strcat(impact_message_buffer,
                                  waking_impact_suffix);
            write_message_line(impact_message_buffer);
            select_record_mode(actor, 1);
        }
    }

    if ((actor->flags & 0x80) == 0 && actor->statistics->health < 0)
        destroy_actor(actor);

    if (random_below(10) < 3 && item->force < 20 &&
        item->behavior != 0x80) {
damage_item:
        remove_actor_record(item, 1L);
    }
    return 1;
}

#undef impact_message_buffer
#undef impact_definition_groups
#undef impact_shared
