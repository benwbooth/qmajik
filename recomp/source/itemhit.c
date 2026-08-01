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

extern struct impact_shared_state impact_shared;
extern struct impact_item_definition far * far impact_definition_groups[];
extern char far impact_message_buffer[];

extern void set_impact_message_delay(int delay);
extern void far *impact_position_visible(int first_row, int first_column,
                                         int second_row, int second_column);
extern char far *impact_item_name(struct impact_item far *item);
extern char far *impact_actor_name(struct impact_actor far *actor);
extern void format_impact_message(char far *destination,
                                  char far *format, ...);
extern void append_impact_message(char far *destination, char far *source);
extern void display_impact_message(char far *message);
extern void place_impact_item(int row, int column,
                              struct impact_item far *item);
extern struct impact_record far *find_impact_record(
    struct impact_record far *records, int kind);
extern void remove_impact_record(struct impact_actor far *actor,
                                 struct impact_record far *record);
extern int roll_impact_value(int base, int count, int sides);
extern void apply_impact_record(struct impact_record far *records, int kind,
                                struct impact_actor far *actor);
extern struct impact_record far *find_secondary_impact_record(
    struct impact_record far *records, int kind);
extern int scale_impact_damage(struct impact_actor far *actor, int amount);
extern int impact_resistance(struct impact_actor far *actor, int kind,
                             int resistance);
extern int adjust_impact_damage(struct impact_actor far *actor,
                                struct impact_item far *item, int amount);
extern int actor_at_impact_is_visible(struct impact_actor far *actor,
                                      int row, int column);
extern void set_impacted_actor_state(struct impact_actor far *actor,
                                     int state);
extern void destroy_impacted_actor(struct impact_actor far *actor);
extern int random_impact_value(int limit);
extern void damage_impact_item(struct impact_item far *item, long amount);

static char other_actor_impact_format[] = "the%s hits the ";
static char player_impact_format[] = "the%s hits you";
static char shattered_impact_message[] = "it shatters!!!";
static char interrupted_impact_message[] = "the spell is interrupted";
static char waking_impact_format[] = "the %s";
static char waking_impact_suffix[] = " wakes up";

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

    set_impact_message_delay(3);
    if (impact_position_visible(impact_shared.player_actor->row,
                                impact_shared.player_actor->column,
                                actor->row, actor->column) != 0) {
        if (impact_shared.player_actor != actor) {
            format_impact_message(impact_message_buffer,
                                  other_actor_impact_format,
                                  impact_item_name(item));
            append_impact_message(impact_message_buffer,
                                  impact_actor_name(actor));
        } else {
            format_impact_message(impact_message_buffer,
                                  player_impact_format,
                                  impact_item_name(item));
        }
        display_impact_message(impact_message_buffer);
    }

    place_impact_item(actor->row, actor->column, item);
    if ((actor->flags & 0x80) != 0)
        return 1;

    if ((record = find_impact_record(actor->records, 0x1a)) != 0)
        remove_impact_record(actor, record);

    amount = 0;
    variants = impact_definition_groups[item->group][item->type].variants;
    definition = &variants[item->variant];
    if ((definition->flags & 0x100) != 0) {
        amount += roll_impact_value(definition->dice_base,
                                    definition->dice_count,
                                    definition->dice_sides);
    } else {
        amount = item->force / 7 + 1;
    }

    apply_impact_record(item->records, 0x402, actor);
    if (item->behavior != 0x80 && random_impact_value(20) < 11 &&
        find_secondary_impact_record(item->records, 0x41c) != 0) {
        if (actor_at_impact_is_visible(impact_shared.player_actor,
                                       actor->row, actor->column) != 0)
            display_impact_message(shattered_impact_message);
        set_impact_message_delay(4);
        apply_impact_record(item->records, 0x41c, item);
        goto damage_item;
    }

    amount = scale_impact_damage(actor, amount);
    resistance = impact_resistance(actor, 0x40a,
                                   actor->statistics->resistance);
    amount = amount - (amount * resistance) / 100;
    amount = adjust_impact_damage(actor, item, amount);
    actor->statistics->health -= amount;

    if ((actor->flags & 0x80) == 0 && (actor->flags & 1) == 0) {
        if (impact_shared.player_actor == actor) {
            if ((actor->flags & 4) != 0) {
                display_impact_message(interrupted_impact_message);
                set_impacted_actor_state(actor, 1);
            }
        } else if ((actor->flags & 2) != 0) {
            format_impact_message(impact_message_buffer,
                                  waking_impact_format,
                                  impact_actor_name(actor));
            append_impact_message(impact_message_buffer,
                                  waking_impact_suffix);
            display_impact_message(impact_message_buffer);
            set_impacted_actor_state(actor, 1);
        }
    }

    if ((actor->flags & 0x80) == 0 && actor->statistics->health < 0)
        destroy_impacted_actor(actor);

    if (random_impact_value(10) < 3 && item->force < 20 &&
        item->behavior != 0x80) {
damage_item:
        damage_impact_item(item, 1L);
    }
    return 1;
}
