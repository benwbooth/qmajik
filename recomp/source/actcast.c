#include "gstate.h"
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

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#define cast_shared \
    (*(struct cast_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define cast_definitions \
    ((struct cast_definition far *)(&type_data_tail - 4257U))
#else
extern struct cast_shared_state cast_shared;
extern struct cast_definition far cast_definitions[];
#endif
#ifndef cast_message_buffer
extern char far cast_message_buffer[];
#endif


static char self_target_debug[] = "ph1";
#ifndef cast_actor_prefix
static char cast_actor_prefix[] = "the ";
#endif
#ifndef cast_actor_suffix
static char cast_actor_suffix[] = " ";
#endif
static char cast_hidden_prefix[] = "it ";
static char cast_attempt_text[] = "tries to ";
#ifndef cast_verb_suffix
static char cast_verb_suffix[] = "s";
#endif
#ifndef cast_player_target
static char cast_player_target[] = " you!";
#endif
#ifndef cast_other_target
static char cast_other_target[] = " the ";
#endif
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
        write_message_line(self_target_debug);
    if (actor->target == 0)
        return 1;

    if (find_record_by_key_8(actor->records, 0x89) != 0) {
        while ((result = random_below(9)) == 5)
            ;
        result = object_attempt_step(actor, result);
        return result;
    }

    target = actor->target;
    interrupted = 0;
    if ((record = find_record_by_key_8(target->records, 0x1a)) != 0)
        remove_actor_effect_chain(target, record);

    if ((result = actor->flags & 0x20) == 0 ||
        (result != 0 && (target->flags & 0x40) != 0)) {
        strcpy(cast_message_buffer, cast_actor_prefix);
        strcat(cast_message_buffer, describe_related_owner(actor));
        strcat(cast_message_buffer, cast_actor_suffix);
    } else {
        strcpy(cast_message_buffer, cast_hidden_prefix);
    }

    damage = 0;
    if ((target->flags & 0x80) != 0)
        return 1;

    if (resolve_actor_attack(actor, target) != 0) {
        play_sound_effect(1);
        if ((target->flags & 4) != 0 || (target->flags & 2) != 0) {
            select_record_mode(target, 1);
            target->turn = cast_shared.turn + 1;
            interrupted = 1;
        }
        strcat(
            cast_message_buffer,
            cast_definitions[source->definition & 0x7fff].name);
        strcat(cast_message_buffer, cast_verb_suffix);
        damage = total_actor_effect(actor, 0x409,
                                    actor->statistics->power);
    } else {
        strcat(cast_message_buffer, cast_attempt_text);
        strcat(
            cast_message_buffer,
            cast_definitions[source->definition & 0x7fff].name);
    }

    if (cast_shared.player_actor == target) {
        strcat(cast_message_buffer, cast_player_target);
    } else {
        strcat(cast_message_buffer, cast_other_target);
        strcat(cast_message_buffer, describe_related_owner(target));
    }

    if (find_visible_actor(cast_shared.player_actor->row,
                           cast_shared.player_actor->column,
                           actor->row, actor->column) != 0)
        write_message_line(cast_message_buffer);

    if (damage != 0) {
        damage = intercept_damage_with_shield(target, damage);
        resistance = count_effect_amount(target, 0x1d);
        if (cast_shared.player_actor != target)
            resistance = resistance * 3;
        resistance = resistance > 90 ? 90 : resistance;
        damage -= (damage * resistance) / 100;

        secondary_resistance = total_actor_effect(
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
            write_message_line(cast_interrupted_text);
    }

    result = compute_actor_link_tier(actor);
    if (result == 0)
        write_message_line(cast_no_hits_text);
    actor->turn += actor_minimum_value(actor) / result + 1;
    if (actor->target->statistics->health < 0)
        destroy_actor(target);
    return 1;
}

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#undef cast_definitions
#undef cast_shared
#endif
