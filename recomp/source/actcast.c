#include "gstate.h"
/* Actor-to-actor effect casting and damage resolution recovered from MAJIK.EXE. */

/* Effect record, chain link only. */
struct cast_record {
    struct cast_record far *next;
};

/* Creature stats block (28 bytes at creature+0x14, see recomp/NAMING.md). */
struct cast_statistics {
    unsigned char stat_copy[6];           /* +0x00 working copies of the six stats */
    unsigned char stats_base[6];          /* +0x06 the six base stats */
    unsigned char to_hit_stat;            /* +0x0c the seventh stat (to-hit) */
    unsigned char power;                  /* +0x0d the eighth stat — base the 0x409 damage boosts add to */
    int maximum_health;                   /* +0x0e maximum hit points */
    int health;                           /* +0x10 current hit points */
    unsigned char morale;                 /* +0x12 */
    unsigned char mana;                   /* +0x13 the panel's Mana line */
    long experience;                      /* +0x14 */
    unsigned char pace_now;               /* +0x18 working pace */
    unsigned char pace;                   /* +0x19 pace trait */
    unsigned char stealth;                /* +0x1a stealth trait */
    unsigned char resistance;             /* +0x1b armour base — what the 0x40a boosts add to */
};

/* Creature record (49 bytes minus the trailing display bytes). */
struct cast_actor {
    struct cast_actor far *next;          /* +0x00 chain link */
    struct cast_actor far *previous;      /* +0x04 backward link */
    struct cast_record far *records;      /* +0x08 the creature's effect chain */
    struct cast_actor far *owner;         /* +0x0c */
    struct cast_actor far *target;        /* +0x10 what it has fixed on */
    struct cast_statistics far *statistics; /* +0x14 stats block */
    void far *inventory;                  /* +0x18 carried-item list */
    void far *slots;                      /* +0x1c equipment-slot pointers */
    char before_turn[4];                  /* +0x20 cleared on reuse; no reader found */
    int turn;                             /* +0x24 next-turn credit the scheduler compares */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d 0x02 asleep, 0x20 hidden, 0x40 sees hidden, 0x80 gone */
};

/* The effect record being cast; its kind word indexes the definitions. */
struct cast_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low 15 bits index the master variant table */
};

/* Master variant table entry (33 bytes, table at image 0x4CA50). */
struct cast_definition {
    char before_glyph[4];                 /* +0x00 leading bytes, unread here */
    unsigned char glyph;                  /* +0x04 display glyph */
    char far *name;                       /* +0x05 the spell's name */
    unsigned int flags;                   /* +0x09 behaviour flags */
    unsigned int strength;                /* +0x0b */
    unsigned int handler;                 /* +0x0d handler number */
    unsigned int map_object_handler;      /* +0x0f run while lying on the map */
    unsigned int actor_handler;           /* +0x11 run while on a creature */
    unsigned int direct_handler;          /* +0x13 always run */
    unsigned int record_kind;             /* +0x15 effect kind it creates */
    unsigned int clear_mask;              /* +0x17 state bits its expiry clears */
    unsigned int duration_scale;          /* +0x19 */
    char far *description;                /* +0x1b condition text */
    unsigned int record_handler;          /* +0x1f handler stored into created records */
};

/* Game-state block view (DGROUP, flat 0x40570). */
struct cast_shared_state {
    char before_clock[0x11e];             /* view metrics, direction tables, pointers — unread here */
    int game_clock;                       /* +0x11e the turn counter */
    char before_hero[0x23];               /* dungeon level, view corners, queues — unread here */
    struct cast_actor far *player_actor;  /* +0x143 the hero pointer */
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

/* Resolve one creature casting a spell at its target: confused casters
   (kind-0x89 record) step randomly instead; on a hit the target wakes,
   damage rolls off the caster's power plus 0x409 boosts, then shield,
   kind-0x1d resistance (tripled for non-heroes, capped at 90%) and
   armour-based 0x40a resistance whittle it down.  Messages are shown
   only when the hero can see the caster.  The caster pays turn credit
   scaled by its attack tier; a target below zero hits is destroyed. */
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

    if ((result = actor->state_flags & 0x20) == 0 ||
        (result != 0 && (target->state_flags & 0x40) != 0)) {
        strcpy(cast_message_buffer, cast_actor_prefix);
        strcat(cast_message_buffer, describe_related_owner(actor));
        strcat(cast_message_buffer, cast_actor_suffix);
    } else {
        strcpy(cast_message_buffer, cast_hidden_prefix);
    }

    damage = 0;
    if ((target->state_flags & 0x80) != 0)
        return 1;

    if (resolve_actor_attack(actor, target) != 0) {
        play_sound_effect(1);
        if ((target->state_flags & 4) != 0 || (target->state_flags & 2) != 0) {
            select_record_mode(target, 1);
            target->turn = cast_shared.game_clock + 1;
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
