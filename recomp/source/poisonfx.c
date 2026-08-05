#include "qapi.h"
#include "gstate.h"
/* Poison application, cure, damage, and item finishing recovered from MAJIK.EXE. */

enum poison_layout {
    POISON_VARIANT_PREFIX_BYTES = 4,
    POISON_VARIANT_GLYPH_TAIL_BYTES = 3
};

enum poison_identity {
    POISON_RESISTANCE_EFFECT = 50,
    POISON_VARIANT_MARKER_EFFECT = 28,
    POISON_ITEM_PRIMARY_HANDLER = 164,
    POISON_ITEM_LINKED_HANDLER = 57,
    POISON_ACTOR_HANDLER = 38,
    POISON_EXPIRY_EVENT = 142
};

enum poison_rule {
    POISON_RECORD_ENABLED = 1,
    POISON_INITIAL_STRENGTH_DIVISOR = 3,
    POISON_INITIAL_STRENGTH_BONUS = 1,
    POISON_DURATION_PER_STRENGTH = 10,
    POISON_MONSTER_RESISTANCE_MULTIPLIER = 3,
    POISON_MAXIMUM_RESISTANCE_PERCENT = 100,
    POISON_DAMAGE_DICE = 1,
    POISON_DAMAGE_STRENGTH_DIVISOR = 5,
    POISON_DAMAGE_SIDES_BONUS = 1,
    POISON_DAMAGE_ROLL_BONUS = 3,
    POISON_REMINDER_ROLL = 20,
    POISON_REMINDER_LIMIT = 7
};

typedef int poison_resistance_percent;

/* One 33-byte master variant entry (table at 0x4ca50, catalog section 7);
   the three effect words drive the created record. */
struct item_definition {
    char variant_head[POISON_VARIANT_PREFIX_BYTES];
                                        /* +0x00: role not yet recovered */
    int glyph;                         /* +0x04: the variant's glyph word */
    char glyph_tail[POISON_VARIANT_GLYPH_TAIL_BYTES];
                                        /* +0x06: role not yet recovered */
    int expiry_flags;                  /* +0x09 */
    int strength;                      /* +0x0b */
    int variant_handler;               /* +0x0d */
    int on_lying_kind;                 /* +0x0f: effect run while lying on the ground */
    int effect_type;                   /* +0x11: trailing word of the created effect */
    int always_kind;                   /* +0x13: effect run either way */
    int effect_kind;                   /* +0x15: the effect kind this variant applies */
    int effect_class;                  /* +0x17: tag word of the created effect */
    int duration;                      /* +0x19: base duration of the effect */
    char far *gone_text;               /* +0x1b: expiry/status text */
    int variant_tail;                  /* +0x1f: role not yet recovered */
};

#ifndef __clang__
extern void far *attach_item_effect();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern qmajik_effect_record far *create_effect_record(
    int kind, int strength, int magnitude, int tag, int handler);
#endif
#ifndef __clang__
extern void link_effect_records(qmajik_effect_record far *primary_effect,
                                qmajik_effect_record far *linked_effect);
#endif
#endif
#ifndef __clang__
extern int write_message_line();
#endif
extern unsigned char floor_list_table;
/* The creature list table at 0x40ace (the anchor public sits at 0x40aca). */
#define cell_creature_lists \
    (*(void far * far * far *)(&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#ifndef __clang__
extern int apply_poison_damage();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int count_effect_amount();
#endif
#ifndef __clang__
extern int roll_dice_total(int count, int sides, int bonus);
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern void far *destroy_actor();
#endif
extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define item_definitions \
    ((struct item_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))

#ifndef QMAJIK_NATIVE_DATA_STAT
static char poisoned_message[] = "it is poisoned";
static char missing_object_message[] = "ap1";
static char you_are_poisoned_message[] = "you are poisoned";
static char you_resist_poison_message[] = "you resist the poison";
static char it_resists_poison_message[] = "it resists the poison";
static char you_are_cured_message[] = "you are cured!";
static char it_is_cured_message[] = "it is cured";
static char poison_reduced_message[] = "the poison is reduced";
static char still_poisoned_message[] = "you are still poisoned!";
static char you_die_message[] = "you die due to poison";
static char it_dies_message[] = "it dies due to poison";
#endif

/* Attach the two-record item poison effect.  The first record runs during item
   use; its linked record runs during item impact.  Both carry the source's
   poison strength. */
int create_poison_effects(void far *owner, qmajik_effect_record far *source)
{
    qmajik_effect_record far *primary_effect;
    qmajik_effect_record far *linked_effect;

    primary_effect = attach_item_effect(owner, QMAJIK_EFFECT_POISON, 0,
                                source->magnitude, QMAJIK_TAG_ITEM_USE,
                                POISON_ITEM_PRIMARY_HANDLER);
    primary_effect->flags = POISON_RECORD_ENABLED;
    linked_effect = create_effect_record(QMAJIK_EFFECT_POISON, 0,
                                source->magnitude,
                                QMAJIK_TAG_ITEM_IMPACT,
                                POISON_ITEM_LINKED_HANDLER);
    link_effect_records(primary_effect, linked_effect);
    write_message_line(poisoned_message);
    return 0;
}

/* Run the poison damage against whatever creature stands on the record's
   square; "ap1" is the debug marker for an empty square. */
int apply_action_at_position(qmajik_item far *position,
                             int target_offset, int target_segment)
{
    void far *object;
    int damage_result;

    object = cell_creature_lists[
        shared_game_state.grid[position->row][position->column].creature];
    if (object == 0) {
        write_message_line(missing_object_message);
        return 0;
    }
    damage_result = apply_poison_damage(object, target_offset, target_segment);
    return damage_result;
}

/* Poison the owner unless poison resistance blocks it.  The stored strength is
   one plus a third of the source strength, and its expiry delay is ten turns
   per stored point. */
int apply_poison(qmajik_actor far *owner,
                 qmajik_effect_record far *source)
{
    qmajik_effect_record far *poison;

    if (shared_game_state.hero == owner) {
        write_message_line(you_are_poisoned_message);
        if (find_record_by_kind(owner->effects,
                                POISON_RESISTANCE_EFFECT) != 0) {
            write_message_line(you_resist_poison_message);
            return 1;
        }
    } else {
        write_message_line(poisoned_message);
        if (find_record_by_kind(owner->effects,
                                POISON_RESISTANCE_EFFECT) != 0) {
            write_message_line(it_resists_poison_message);
            return 1;
        }
    }

    poison = prepend_effect_record(
        owner, QMAJIK_EFFECT_POISON, 0,
        source->magnitude / POISON_INITIAL_STRENGTH_DIVISOR +
            POISON_INITIAL_STRENGTH_BONUS,
        QMAJIK_TAG_PRE_ACTION_PHASE, POISON_ACTOR_HANDLER);
    create_event_record(0, owner, 0, 0, poison,
                        poison->magnitude * POISON_DURATION_PER_STRENGTH,
                        POISON_EXPIRY_EVENT, 0);
    return 1;
}

/* Consume the source's amount against the owner's poison records.  Exhausted
   records are removed with a cure message (shown when
   visible), a partly-drained one is reduced instead. */
int cure_poison(qmajik_actor far *owner,
                qmajik_effect_record far *source)
{
    qmajik_effect_record far *poison;
    register int remaining;

    remaining = source->magnitude;
    goto find_next;

consume_record:
    if (poison->magnitude - remaining <= 0)
        goto remove_record;
    goto reduce_record;

remove_record:
    remaining = remaining - poison->magnitude;
    detach_and_free_effect(owner, poison);
    if (shared_game_state.hero == owner) {
        write_message_line(you_are_cured_message);
    } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       owner->row, owner->column) != 0) {
        write_message_line(it_is_cured_message);
    }

find_next:
    poison = find_record_by_kind(owner->effects, QMAJIK_EFFECT_POISON);
    goto test_record;

reduce_record:
    write_message_line(poison_reduced_message);
    poison->magnitude -= remaining;
    poison = 0;

test_record:
    if (poison != 0 && remaining > 0)
        goto consume_record;
    return 1;
}

/* Apply one poison tick.  Monster resistance is tripled and all resistance is
   capped at 100 percent.  A failed resistance roll deals damage scaled by the
   unresisted percentage; the hero periodically receives a reminder. */
int apply_poison_damage(qmajik_actor far *owner,
                        qmajik_effect_record far *source)
{
    poison_resistance_percent resistance;

    if ((owner->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    if ((resistance = count_effect_amount(
             owner, POISON_RESISTANCE_EFFECT)) == 0)
        goto apply_damage;
    if (shared_game_state.hero != owner)
        resistance = resistance * POISON_MONSTER_RESISTANCE_MULTIPLIER;
    resistance = resistance > POISON_MAXIMUM_RESISTANCE_PERCENT
                     ? POISON_MAXIMUM_RESISTANCE_PERCENT
                     : resistance;
    if (random_below(QMAJIK_PERCENT_ROLL_FACES) < resistance) {
        if (shared_game_state.hero == owner)
            write_message_line(you_resist_poison_message);
        return 0;
    }

apply_damage:
    owner->stats->hit_points -=
        roll_dice_total(POISON_DAMAGE_DICE,
                        source->magnitude / POISON_DAMAGE_STRENGTH_DIVISOR +
                            POISON_DAMAGE_SIDES_BONUS,
                        POISON_DAMAGE_ROLL_BONUS) *
        (POISON_MAXIMUM_RESISTANCE_PERCENT - resistance) /
        POISON_MAXIMUM_RESISTANCE_PERCENT;

    if (shared_game_state.hero == owner &&
        random_below(POISON_REMINDER_ROLL) < POISON_REMINDER_LIMIT) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        write_message_line(still_poisoned_message);
    }

    if (owner->stats->hit_points < 0) {
        if (shared_game_state.hero == owner) {
            write_message_line(you_die_message);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       owner->row, owner->column) != 0) {
            write_message_line(it_dies_message);
        }
        destroy_actor(owner);
        return 1;
    }
    return 0;
}

/* Finish poisoning an item: unless the item already carries the
   variant's effect kind, attach it (kind, class, and type words from the
   33-byte master variant entry) plus a linked marker naming the variant. */
int finish_item_poisoning(qmajik_pool_record far *owner,
                          qmajik_effect_record far *item)
{
    qmajik_effect_record far *poison_effect;
    qmajik_effect_record far *variant_marker;
    register unsigned int kind;

    kind = item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (find_record_by_kind(owner->contents,
                             item_definitions[kind].effect_kind) != 0)
        return 0;

    poison_effect = attach_item_effect(owner, item_definitions[kind].effect_kind,
                                0, item->magnitude,
                                item_definitions[kind].effect_class,
                                item_definitions[kind].effect_type);
    poison_effect->flags = POISON_RECORD_ENABLED;
    variant_marker = create_effect_record(
        POISON_VARIANT_MARKER_EFFECT, 0, POISON_RECORD_ENABLED, kind, 0);
    link_effect_records(poison_effect, variant_marker);
    return 1;
}
