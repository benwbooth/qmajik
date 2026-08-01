/* Actor-to-actor effect casting and damage resolution recovered from MAJIK.EXE. */

struct cast_record {
    struct cast_record far *next;
};

struct cast_statistics {
    char unused_00[0x0d];
    unsigned char power;
    int maximum_health;
    int health;
    char unused_12[9];
    unsigned char resistance;
};

struct cast_actor {
    struct cast_actor far *next;
    struct cast_actor far *previous;
    struct cast_record far *records;
    struct cast_actor far *owner;
    struct cast_actor far *target;
    struct cast_statistics far *statistics;
    char unused_18[0x0c];
    int turn;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct cast_source {
    char unused_00[8];
    unsigned int definition;
};

struct cast_definition {
    char unused_00[5];
    char far *name;
    char unused_09[0x18];
};

struct cast_shared_state {
    char unused_0000[0x11e];
    int turn;
    char unused_0120[0x23];
    struct cast_actor far *player_actor;
};

extern struct cast_shared_state cast_shared;
extern struct cast_definition far cast_definitions[];
extern char far cast_message_buffer[];

extern void display_cast_message(char far *message);
extern struct cast_record far *find_cast_record(
    struct cast_record far *records, int kind);
extern void remove_cast_record(struct cast_actor far *actor,
                               struct cast_record far *record);
extern int random_cast_value(int limit);
extern int perform_random_cast_action(struct cast_actor far *actor,
                                      int direction);
extern void copy_cast_message(char far *destination, char far *source);
extern void append_cast_message(char far *destination, char far *source);
extern char far *describe_cast_actor(struct cast_actor far *actor);
extern int resolve_cast_attack(struct cast_actor far *actor,
                               struct cast_actor far *target);
extern void set_cast_message_delay(int delay);
extern void set_cast_actor_state(struct cast_actor far *actor, int state);
extern int calculate_cast_value(struct cast_actor far *actor,
                                int kind, int value);
extern int calculate_cast_property(struct cast_actor far *actor, int kind);
extern void far *cast_position_visible(int first_row, int first_column,
                                       int second_row, int second_column);
extern int adjust_cast_damage(struct cast_actor far *actor, int amount);
extern int count_cast_hits(struct cast_actor far *actor);
extern int calculate_cast_cost(struct cast_actor far *actor);
extern void destroy_cast_actor(struct cast_actor far *actor);

static char self_target_debug[] = "ph1";
static char cast_actor_prefix[] = "the ";
static char cast_actor_suffix[] = " ";
static char cast_hidden_prefix[] = "it ";
static char cast_attempt_text[] = "tries to ";
static char cast_verb_suffix[] = "s";
static char cast_player_target[] = " you!";
static char cast_other_target[] = " the ";
static char cast_interrupted_text[] = "the spellcast is interrupted";
static char cast_no_hits_text[] = "no hits!";

int resolve_actor_cast(struct cast_actor far *actor,
                       struct cast_source far *source)
{
    int secondary_resistance;
    int resistance;
    int interrupted;
    struct cast_actor far *target;
    struct cast_record far *record;
    register int damage;
    register int result;

    if (actor->target == actor)
        display_cast_message(self_target_debug);
    if (actor->target == 0)
        return 1;

    if (find_cast_record(actor->records, 0x89) != 0) {
        while ((result = random_cast_value(9)) == 5)
            ;
        result = perform_random_cast_action(actor, result);
        return result;
    }

    target = actor->target;
    interrupted = 0;
    if ((record = find_cast_record(target->records, 0x1a)) != 0)
        remove_cast_record(target, record);

    if ((result = actor->flags & 0x20) == 0 ||
        (result != 0 && (target->flags & 0x40) != 0)) {
        copy_cast_message(cast_message_buffer, cast_actor_prefix);
        append_cast_message(cast_message_buffer,
                            describe_cast_actor(actor));
        append_cast_message(cast_message_buffer, cast_actor_suffix);
    } else {
        copy_cast_message(cast_message_buffer, cast_hidden_prefix);
    }

    damage = 0;
    if ((target->flags & 0x80) != 0)
        return 1;

    if (resolve_cast_attack(actor, target) != 0) {
        set_cast_message_delay(1);
        if ((target->flags & 4) != 0 || (target->flags & 2) != 0) {
            set_cast_actor_state(target, 1);
            target->turn = cast_shared.turn + 1;
            interrupted = 1;
        }
        append_cast_message(
            cast_message_buffer,
            cast_definitions[source->definition & 0x7fff].name);
        append_cast_message(cast_message_buffer, cast_verb_suffix);
        damage = calculate_cast_value(actor, 0x409,
                                      actor->statistics->power);
    } else {
        append_cast_message(cast_message_buffer, cast_attempt_text);
        append_cast_message(
            cast_message_buffer,
            cast_definitions[source->definition & 0x7fff].name);
    }

    if (cast_shared.player_actor == target) {
        append_cast_message(cast_message_buffer, cast_player_target);
    } else {
        append_cast_message(cast_message_buffer, cast_other_target);
        append_cast_message(cast_message_buffer,
                            describe_cast_actor(target));
    }

    if (cast_position_visible(cast_shared.player_actor->row,
                              cast_shared.player_actor->column,
                              actor->row, actor->column) != 0)
        display_cast_message(cast_message_buffer);

    if (damage != 0) {
        damage = adjust_cast_damage(target, damage);
        resistance = calculate_cast_property(target, 0x1d);
        if (cast_shared.player_actor != target)
            resistance = resistance * 3;
        resistance = resistance > 90 ? 90 : resistance;
        damage -= (damage * resistance) / 100;

        secondary_resistance = calculate_cast_value(
            target, 0x40a, target->statistics->resistance);
        secondary_resistance = secondary_resistance > 90
                                   ? 90
                                   : secondary_resistance;
        damage = damage - (damage * secondary_resistance) / 100;
        target->statistics->health -= damage;
        if (target->statistics->health > target->statistics->maximum_health)
            target->statistics->health = target->statistics->maximum_health;

        if ((target->owner != 0 || cast_shared.player_actor == target) &&
            interrupted != 0)
            display_cast_message(cast_interrupted_text);
    }

    result = count_cast_hits(actor);
    if (result == 0)
        display_cast_message(cast_no_hits_text);
    actor->turn += calculate_cast_cost(actor) / result + 1;
    if (actor->target->statistics->health < 0)
        destroy_cast_actor(target);
    return 1;
}
