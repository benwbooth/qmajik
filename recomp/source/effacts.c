#define QMAJIK_TURBO_CALL_HEADER "efxcall.h"
#include "qconst.h"
/* Targeted effect and commanded-creature actions (segment C254C). */

/* ===== Begin inlined source: touchfx.c ===== */
#include "qapi.h"
#include "actors.h"
/* Touch-effect record construction recovered from MAJIK.EXE. */

/*
 * Effect-record view of the generic pool record header (NAMING.md):
 * kind +0x08, handler +0x0a, flags +0x0c, tag +0x0e, strength +0x10,
 * magnitude +0x12.
 */
typedef qmajik_effect_record touch_effect_record;

/* Creature record view (49 bytes, catalog 3); only the square matters here. */
typedef qmajik_actor touch_creature;

/* The effect that carries the touch: its magnitude is read as a level. */
typedef qmajik_effect_record touch_source_effect;


/* Attach the kind-0xa5 touch-effect chain to a creature: a lead record
   (tag 0x405, magnitude = level), companions for tags 0x40b, 0x40e,
   0x408 (the to-hit trait) and 0x409 (the damage trait, catalog 8), an
   expiry event through handler 0x8e after level*10 turns, and a '+'
   blink on the creature's square. Creator arguments run (owner,) kind,
   strength, magnitude, tag, handler. */
int create_actor_touch_effect(touch_creature far *actor,
                              touch_source_effect far *source)
{
    touch_effect_record far *child;
    touch_effect_record far *primary;

    primary = (touch_effect_record far *)prepend_effect_record(
        actor, QMAJIK_EFFECT_CREATURE_TOUCH, 0, source->magnitude,
        QMAJIK_TAG_TOUCH_PRIMARY, QMAJIK_HANDLER_TOUCH_EXPIRY);
    primary->flags = QMAJIK_RECORD_RUN_CONTINUES;

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0,
        QMAJIK_TOUCH_SECONDARY_MAGNITUDE,
        QMAJIK_TAG_TOUCH_SECONDARY, QMAJIK_HANDLER_TOUCH_SECONDARY);
    insert_node_after(primary, child);

    create_event_record(0, actor, (void far *)0, primary,
                        source->magnitude * QMAJIK_TOUCH_DURATION_PER_LEVEL,
                        QMAJIK_HANDLER_TOUCH_EXPIRY, 0);

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0,
        QMAJIK_TOUCH_RESISTANCE_MAGNITUDE,
        QMAJIK_TAG_TOUCH_RESISTANCE, QMAJIK_HANDLER_NONE);
    insert_node_after(primary, child);
    child->flags = QMAJIK_RECORD_RUN_CONTINUES;

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0, source->magnitude,
        QMAJIK_TAG_TO_HIT_BONUS, QMAJIK_HANDLER_NONE);
    insert_node_after(primary, child);
    child->flags = QMAJIK_RECORD_RUN_CONTINUES;

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0,
        source->magnitude / QMAJIK_TOUCH_DAMAGE_DIVISOR +
            QMAJIK_TOUCH_BASE_DAMAGE,
        QMAJIK_TAG_DAMAGE_BONUS, QMAJIK_HANDLER_NONE);
    insert_node_after(primary, child);

    blink_map_position(QMAJIK_PLUS_GLYPH, actor->row, actor->column);
    return 0;
}
/* ===== End inlined source: touchfx.c ===== */
/* ===== Begin inlined source: uncurse.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Curse-removal resource update recovered from MAJIK.EXE. */


static char uncursed_message[] = "item is uncursed";
static char still_cursed_message[] = "item is still cursed";

/* Spend an uncurse of the source's magnitude against the curse-inversion
   records on the item's effect
   chain, detaching every curse the remaining power covers; the result
   is reported only when the acting creature is the hero. */
int remove_item_curse(qmajik_item far *cursed_item,
                      qmajik_effect_record far *source)
{
    qmajik_effect_record far *curse;
    int remaining = source->magnitude;

    curse = (qmajik_effect_record far *)find_record_by_kind(
        cursed_item->effects, QMAJIK_EFFECT_CURSE_INVERSION);
    while (curse != 0 && remaining > 0) {
        remaining = remaining - curse->magnitude;
        if (remaining >= 0) {
            detach_and_free_object_run(cursed_item, curse);
            curse = (qmajik_effect_record far *)find_record_by_kind(
                cursed_item->effects, QMAJIK_EFFECT_CURSE_INVERSION);
        }
    }
    if (shared_game_state.focus_actor == shared_game_state.hero) {
        if (curse == 0)
            write_message_line(uncursed_message);
        else
            write_message_line(still_cursed_message);
    }
    return 0;
}
/* ===== End inlined source: uncurse.c ===== */
#define source_record curse_source_record
/* ===== Begin inlined source: cursefx.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "records.h"
/* Three-record curse-effect construction recovered from MAJIK.EXE. */

enum curse_construction_rule {
    QMAJIK_CURSE_MARK_HANDLER = 125,
    QMAJIK_CURSE_STRENGTH_DIVISOR = 5,
    QMAJIK_CURSE_SEEING_MULTIPLIER = 5,
    QMAJIK_CURSE_PENALTY_BASE = 1
};

/* Created-record view up to the flags word the event pump reads. */

/* Build a curse on the owner: a curse mark at the head of its chain,
   then negative strength and seeing modifiers chained after it, spelled
   magnitude * -5 / 5 - 1 exactly as recovered. Creator arguments run
   (owner,) kind, strength, magnitude, tag, handler. */
int create_curse_effects(void far *owner,
                         qmajik_effect_record far *source)
{
    qmajik_pool_record far *middle_effect;
    qmajik_pool_record far *outer_effect;

    outer_effect = prepend_contents_record(
        owner, QMAJIK_EFFECT_ACTOR_CURSE, 0, source->magnitude,
        QMAJIK_TAG_ON_PICK_UP, QMAJIK_CURSE_MARK_HANDLER);
    outer_effect->flags = QMAJIK_RECORD_RUN_CONTINUES;
    middle_effect = (qmajik_pool_record far *)make_record(
        QMAJIK_EFFECT_ACTOR_CURSE, 0,
        source->magnitude * -1 / QMAJIK_CURSE_STRENGTH_DIVISOR -
            QMAJIK_CURSE_PENALTY_BASE,
        QMAJIK_TAG_STRENGTH, QMAJIK_HANDLER_NONE);
    insert_node_after(outer_effect, middle_effect);
    middle_effect->flags = QMAJIK_RECORD_RUN_CONTINUES;
    outer_effect = (qmajik_pool_record far *)make_record(
        QMAJIK_EFFECT_ACTOR_CURSE, 0,
        source->magnitude * -QMAJIK_CURSE_SEEING_MULTIPLIER /
            QMAJIK_CURSE_STRENGTH_DIVISOR - QMAJIK_CURSE_PENALTY_BASE,
        QMAJIK_TAG_SEEING, QMAJIK_HANDLER_NONE);
    insert_node_after(middle_effect, outer_effect);
    return 0;
}
/* ===== End inlined source: cursefx.c ===== */
#undef source_record

/* ---- next historical module of the C254C0 translation unit ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_EFFECT_ACTIONS
/* ===== Begin inlined source: actutil.c ===== */
#include "qapi.h"
#include "gstate.h"
#if !defined(QMAJIK_SEGMENT) || \
    QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#include "statdata.h"
#endif
/* Small action and selection routines recovered from MAJIK.EXE. */


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM
/* Play sound 4, place the object on the map at the position's square,
   and run its kind-0x419 chained actions. */
int apply_mode_four_action(void far *owner,
                           qmajik_item far *position)
{
    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
    place_on_map(position->row, position->column, owner);
    run_tag_items(owner, QMAJIK_TAG_OWNER_RELEASE);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
char cursed_item_weld_message[] = "it welds itself on, you are cursed!";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
char still_webbed_message[] = "you are still stuck in the web";
#endif

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_record \
    (*(qmajik_actor far * volatile far *)(QMAJIK_GAME_DATA_BASE + \
                                         QMAJIK_ACTIVE_ACTOR_OFFSET))
/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define active_record \
    (*(qmajik_actor far * volatile far *)(QMAJIK_GAME_DATA_BASE + \
                                         QMAJIK_HERO_POINTER_OFFSET))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
/* Cursed-equipment message: play sound 0x13 and, when the acting
   creature is the hero, announce the weld. */
int show_if_selected_record(void)
{
    play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
    if (selected_record == active_record)
        write_message_line(cursed_item_weld_message);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Web handler: announce when the stuck creature is the hero, then
   charge it a full move's worth of banked turn credit. */
int update_active_record_value(qmajik_actor far *actor,
                               void far *unused_context)
{
    if (active_record == actor)
        write_message_line(still_webbed_message);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
enum scrambled_actor_rule {
    SCRAMBLED_ACTOR_DECISION_ROLL = 10,
    SCRAMBLED_ACTOR_IDLE_LIMIT = 6
};

/* Random turn for a scrambled actor: six times in ten do nothing,
   otherwise walk one step in a random non-5 direction (5 = stand still).
   The effect record selects this handler but does not affect the choice. */
int choose_random_action(qmajik_actor far *actor,
                         qmajik_pool_record far *unused_effect)
{
    register int action;

    if (random_below(SCRAMBLED_ACTOR_DECISION_ROLL) <
        SCRAMBLED_ACTOR_IDLE_LIMIT)
        return 0;
    do {
    } while ((action = random_below(QMAJIK_DIRECTION_ROLL_FACES)) ==
             QMAJIK_DIRECTION_CENTER);
    return try_actor_direction_fallbacks(actor, action);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS

enum protection_temperament_rule {
    PROTECTION_WARY_MINIMUM = 6,
    PROTECTION_LOW_MAXIMUM = 3
};

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_actor \
    (*(qmajik_actor far * far *) \
      (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))

/* Effect-total callback: when the acting creature ranks wary or above
   (temperament >= 6), add the protection record's magnitude, telling
   the hero when the protection is its own. */
int add_high_level_value(void far *candidate,
                         qmajik_pool_record far *record,
                         int running_total)
{
    if (selected_actor->temperament >= PROTECTION_WARY_MINIMUM) {
        if (active_record == candidate)
            write_message_line(feel_protected_message);
        return record->magnitude + running_total;
    }
    return running_total;
}

/* Effect-total callback: the counterpart for acting creatures ranked
   3 or below on the chase ladder (temperament <= 3). */
int add_low_level_value(void far *candidate,
                        qmajik_pool_record far *record,
                        int running_total)
{
    if (selected_actor->temperament <= PROTECTION_LOW_MAXIMUM) {
        if (active_record == candidate)
            write_message_line(feel_protected_message);
        return record->magnitude + running_total;
    }
    return running_total;
}
#endif

#undef active_record
#undef selected_record
/* ===== End inlined source: actutil.c ===== */

/* ---- next historical module of the C254C0 translation unit ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Contiguous C254C run spanning the original C254B and FS254C code. */

/* ===== Begin inlined source: reltarg.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Record release, taming, target selection, and cursor redraw group. */


/* ===== Begin inlined source: recwrap.c ===== */
/* C254C instantiation of the shared record wrappers. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_EFFECT_ACTIONS
/* ===== Begin inlined source: recops.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Effect-handler wrappers around record creation and dispatch
   recovered from MAJIK.EXE. */

typedef qmajik_actor positioned_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Compute the compass direction from one record's square to another's;
   the result is discarded here. */
QMAJIK_RECORD_DELTA_RETURN apply_record_delta(
    positioned_record far *from, positioned_record far *to)
{
    QMAJIK_RETURN_RECORD_DELTA(direction_from_delta(
        (unsigned)to->row - (unsigned)from->row,
        (unsigned)to->column - (unsigned)from->column));
}
#endif

/* A twenty-byte pool record seen as its ten words (catalog 1): word 4
   is the kind, 5 the handler, 7 the tag, 8 the strength, 9 the
   magnitude; words 0..3 are the two chain links. */
struct allocated_words {
    int words[10];
};


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Allocate a pool record and fill its header (image 0x21C29; catalog
   MAKE_RECORD), clearing both chain links. */
void far *make_record(kind, strength, magnitude, tag, handler)
int kind;
int strength;
int magnitude;
int tag;
int handler;
{
    struct allocated_words far *record;

    record = allocate_pool_record();
    record->words[4] = kind;
    record->words[8] = strength;
    record->words[9] = magnitude;
    record->words[7] = tag;
    record->words[5] = handler;
    record->words[1] = 0;
    record->words[0] = 0;
    record->words[3] = 0;
    record->words[2] = 0;
    return record;
}
#endif
#endif

typedef qmajik_actor targeted_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_PARLEY
/* A creature's stealth (image 0x34F95; catalog STEALTH): the stealth
   trait byte plus the total of its kind-0x410 effects. */
int effective_seeing(targeted_record far *record)
{
    register int effective_concealment;

    effective_concealment = record->stats->stealth;
    effective_concealment = total_actor_effect(
        record, QMAJIK_TAG_SEEING, effective_concealment);
    return effective_concealment;
}
#endif

/* Contextual name for the canonical value-carrying effect. */
typedef qmajik_effect_record value_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Attach an item-use action effect carrying the
   source record's magnitude. */
int create_record_effect(void far *owner,
                         value_record far *record)
{
    attach_item_effect(
        owner, QMAJIK_EFFECT_ITEM_USE_ACTION, 0, record->magnitude,
        QMAJIK_TAG_ITEM_USE, QMAJIK_HANDLER_ITEM_USE_ACTION);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Definition-handler wrapper: dispatch the item action for the acting
   creature (DGROUP+0x135, 0x406A5); the target words pushed by the
   dispatch are unread, the item pointer words are forwarded. */
int dispatch_acting_item_success(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS

/* Same success-reporting dispatch, emitted in the item-effect segment. */
int dispatch_acting_item_success_alt(void far *unused_target,
                                     qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define acting_creature \
    (*(void far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
/* The zero-returning sibling of the wrappers above. */
int dispatch_acting_item_failure(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(acting_creature, item);
    return 0;
}
#undef acting_creature
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
enum guarded_effect_rule {
    GUARDED_EFFECT_MASTER_INDEX = 20
};

/* Unless the creature is gone, attach master variant 20 with the
   pre-action tag and guarded-effect handler, carrying the source record's
   magnitude. */
int apply_guarded_effect(qmajik_actor far *record,
                         value_record far *source_effect)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    prepend_effect_record(
        record, QMAJIK_MASTER_VARIANT_KIND(GUARDED_EFFECT_MASTER_INDEX), 0,
        source_effect->magnitude, QMAJIK_TAG_PRE_ACTION_PHASE,
        QMAJIK_HANDLER_GUARDED_EFFECT);
    return 0;
}
#endif
/* ===== End inlined source: recops.c ===== */
/* ===== End inlined source: recwrap.c ===== */
/* ===== Begin inlined source: tametype.c ===== */
/* Original monster-taming and type-gated dispatch translation unit. */

/* ===== Begin inlined source: tame.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Monster taming and standoff scheduling recovered from MAJIK.EXE. */

enum tame_rule {
    TAME_STANDOFF_MINIMUM = 1,
    TAME_STANDOFF_MAXIMUM = 10,
    TAME_FOLLOWER_DURATION = 400,
    TAME_POSITIVE_LEVEL_DELAY_SCALE = 1000,
    TAME_POSITIVE_LEVEL_DELAY_BASE = 30,
    TAME_NEGATIVE_LEVEL_DELAY_SCALE = 30,
    TAME_EVENT_DELAY_BASE = 1
};

extern char far shared_message_buffer[];
#define tame_message_buffer shared_message_buffer

static char no_monster_message[] = "no monster";
static char tame_self_message[] = "you can't tame yourself";
static char already_tamed_message[] = "monster already tamed";
static char tame_no_effect_message[] = "it seems to have no effect!";
static char tamed_message[] = "it is tamed";
static char standoff_prompt[] =
    "enter standoff distance  <= 10 steps ";

/* Tame a monster to the acting creature: give it a standing-order effect
   whose magnitude is the prompted standoff distance, plus a follower-duration
   record, then schedule the release handler
   event after a delay that grows with the tamer's level advantage.
   Creator arguments run (owner,) kind, strength, magnitude, tag,
   handler. */
int tame_monster(monster, unused_gate_effect)
qmajik_actor far *monster;
qmajik_effect_record far *unused_gate_effect;
{
    qmajik_effect_record far *order;
    qmajik_effect_record far *bond;
    register int distance;

    if (monster == 0) {
        write_message_line(no_monster_message);
        return 0;
    }
    if (shared_game_state.focus_actor == monster) {
        write_message_line(tame_self_message);
        return 1;
    }
    if (monster->leader != 0) {
        write_message_line(already_tamed_message);
        return 1;
    }
    if ((monster->modes & QMAJIK_CREATURE_REJECTS_RECRUITING) != 0) {
        write_message_line(tame_no_effect_message);
        return 1;
    }

    monster->leader = shared_game_state.focus_actor;
    monster->quarry = 0;
    if (shared_game_state.focus_actor == shared_game_state.hero)
        write_message_line(tamed_message);
    write_message_line(standoff_prompt);
    read_text_input(tame_message_buffer);
    distance = atol(tame_message_buffer);
    distance = distance <= 0 ? TAME_STANDOFF_MINIMUM : distance;
    distance = distance > TAME_STANDOFF_MAXIMUM
        ? TAME_STANDOFF_MAXIMUM : distance;

    order = prepend_effect_record(
        monster, QMAJIK_EFFECT_TAMED_ORDER, 0, distance,
        QMAJIK_TAG_ACTION_PHASE, QMAJIK_HANDLER_FOLLOWER_POSITION);
    bond = (qmajik_effect_record far *)make_record(
        QMAJIK_EFFECT_FOLLOWER_DURATION, 0, TAME_FOLLOWER_DURATION,
        QMAJIK_TAG_PRE_ACTION_PHASE, QMAJIK_HANDLER_FOLLOWER_DURATION);
    insert_node_after(order, bond);

    /* distance is reused as the event delay from here on. */
    distance = shared_game_state.focus_actor->level - monster->level;
    distance = distance >= 0
        ? distance * TAME_POSITIVE_LEVEL_DELAY_SCALE +
              TAME_POSITIVE_LEVEL_DELAY_BASE
        : distance * -TAME_NEGATIVE_LEVEL_DELAY_SCALE;
    create_event_record(0, monster, (void far *)0, order,
                        distance + TAME_EVENT_DELAY_BASE,
                        QMAJIK_HANDLER_RELEASE_BOUND_ACTOR, 0);
    monster->quarry = 0;
    set_record_state(monster, QMAJIK_STATE_START_HUNTING);
    shared_game_state.screen_cells[monster->row][monster->column].flags |=
        QMAJIK_TERRAIN_CHANGED;
    return 1;
}
/* ===== End inlined source: tame.c ===== */
#define actor_record gate_actor_record
#define effect_record gate_effect_record
/* ===== Begin inlined source: typegate.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Type-gated actor effect dispatch recovered from MAJIK.EXE. */

enum type_gate_definition_layout {
    TYPE_GATE_DEFINITION_PREFIX_BYTES = 23,
    TYPE_GATE_DEFINITION_TAIL_BYTES = 6
};

/* Handler-specific view of one master definition. The creature kind and
   optional variant occupy bytes that other definition families interpret
   differently, so this narrow overlay intentionally remains private. */
struct type_definition {
    char ring_expiry_fields[TYPE_GATE_DEFINITION_PREFIX_BYTES];
    unsigned int creature_kind;     /* +0x17 creature kind the effect applies to */
    int creature_variant;           /* +0x19 required variant; negative accepts any */
    char expiry_tail[TYPE_GATE_DEFINITION_TAIL_BYTES];
};

extern struct type_definition far master_variant_table[];
#define apply_type_matched_effect tame_monster

/* Master-table gate: the effect's kind word names a variant entry;
   when the creature's kind index (and variant, if the entry demands
   one) matches, clear modes bit 0x02 -- the flag tame_monster reports
   "no effect" on -- and run the gated action (tame_monster in this
   translation unit). */
int apply_effect_if_type_matches(qmajik_actor far *actor,
                                 qmajik_effect_record far *effect)
{
    register unsigned int entry_index;

    entry_index = effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if ((unsigned int)actor->kind_index == master_variant_table[entry_index].creature_kind &&
        ((master_variant_table[entry_index].creature_variant >= 0 &&
          (unsigned int)actor->variant == master_variant_table[entry_index].creature_variant) ||
         master_variant_table[entry_index].creature_variant < 0)) {
        actor->modes &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
        apply_type_matched_effect(actor, effect);
    }
    return 1;
}
/* ===== End inlined source: typegate.c ===== */
#undef effect_record
#undef actor_record
/* ===== End inlined source: tametype.c ===== */
#define effect_record released_effect_record
#define actor_record released_actor_record
/* ===== Begin inlined source: freemove.c ===== */
#include "qapi.h"
/* Original actor release, chase, and seek/wander translation unit. */

/* ===== Begin inlined source: freeact.c ===== */
#include "qapi.h"
#include "records.h"
#include "gstate.h"
/* Actor release and residual-effect cleanup recovered from MAJIK.EXE. */


static char freed_message[] = "it is freed";

/* Free a bound (tamed) creature that still exists: clear its owner and
   quarry, strip its standing order, follower duration, and follower bond,
   and mark its square changed. Skipped when the triggering record was
   already released. */
int release_bound_actor(qmajik_actor far *actor,
                        qmajik_pool_record far *effect)
{
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        actor->leader != 0 &&
        (effect == 0 || effect->flags != QMAJIK_RECORD_FREED)) {
        set_record_state(actor, QMAJIK_STATE_START_HUNTING);
        actor->leader = 0;
        actor->quarry = 0;
        write_message_line(freed_message);

        effect = (qmajik_pool_record far *)find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_TAMED_ORDER);
        if (effect != 0)
            detach_and_free_effect(actor, effect);

        effect = (qmajik_pool_record far *)find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_FOLLOWER_DURATION);
        if (effect != 0) {
remove_residual_effect:
            detach_and_free_effect(actor, effect);
        }
        effect = (qmajik_pool_record far *)find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_FOLLOWER_BOND);
        if (effect != 0)
            goto remove_residual_effect;
        shared_game_state.screen_cells[actor->row][actor->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }
    return 1;
}
/* ===== End inlined source: freeact.c ===== */
/* ===== Begin inlined source: aichase.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Tamed-follower pursuit and standoff-keeping recovered from MAJIK.EXE. */


/* The kind-0x58 standing order (see tame.c): handler 0x94 attacks or
   follows, 0x95 walks to a square; its magnitude holds the standoff
   distance. */
typedef qmajik_effect_record chase_order;

/* Grid entry (catalog 9): word indexes into the list tables. */
#define release_strayed_follower(actor, order)                              \
    release_bound_actor((struct actor_record far *)(actor),             \
                        (struct effect_record far *)(order))

#define current_actor \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define chase_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
typedef qmajik_actor far *chase_actor_pointer;
typedef chase_actor_pointer far *chase_actor_table;
extern unsigned char floor_list_table;
#define chase_actor_groups \
    (*(chase_actor_table *)(&floor_list_table + 4U))
extern char far shared_message_buffer[];
#define chase_message shared_message_buffer

char chase_flinch_format[] = "the %s yells that he needs a target!";
char chase_missing_actor[] = "can't see 'em boss!";

/* One turn of a tamed follower: break the bond when it has strayed
   more than fifteen squares from its owner (release_strayed_follower is
   release_bound_actor in this translation unit); a hunting follower
   fights its quarry, asking the player for a new one when the quarry
   is gone and its base intelligence reaches ten; otherwise it steps to
   keep the order's standoff distance from its owner. Confusion (a
   confusion effect) can replace all of that with a random stumble. */
int tamed_follower_turn(qmajik_actor far *actor,
                        chase_order far *order)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    qmajik_actor far *selected;
    register int direction;

    row_pointer = &row;
    column_pointer = &column;
    row = column = 0;

    if (find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_CONFUSION) == 0 ||
        choose_random_action(actor, order) != 0) {
        if ((actor->row - actor->leader->row) *
                (actor->row - actor->leader->row) +
            (actor->column - actor->leader->column) *
                (actor->column - actor->leader->column) > 225) {
            release_strayed_follower(actor, order);
            goto default_action;
        }
        if ((actor->state_flags & QMAJIK_CREATURE_HUNTING) != 0) {
                if ((selected = actor->quarry) != 0) {
                    object_ai_turn(actor);
                    if ((selected->state_flags & QMAJIK_CREATURE_GONE) != 0)
                        actor->quarry = 0;
                    if (actor->quarry != 0)
                        goto finished;
                    if (find_visible_actor(
                            current_actor->row, current_actor->column,
                            actor->row, actor->column) == 0)
                        goto finished;
                    if (actor->stats->base_stats[
                            QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] < 10)
                        goto finished;

                    sprintf(chase_message, chase_flinch_format,
                            describe_related_owner(actor));
                    write_message_line(chase_message);
                    refresh_actor_view_edges(current_actor);

                    if (pick_map_target(current_actor, row_pointer,
                                        column_pointer) != 0) {
                        selected = chase_actor_groups[
                            chase_grid[*row_pointer]
                                .cells[*column_pointer]
                                .creature];
                        if (selected == 0) {
                            write_message_line(chase_missing_actor);
                            goto finished;
                        }
                        if (selected != current_actor && selected != actor)
                            actor->quarry = selected;
                        else
                            actor->quarry = 0;
                    } else {
                        actor->quarry = 0;
                    }
                    goto finished;
                }

                if (__abs__(actor->leader->row - actor->row) > order->magnitude ||
                    __abs__(actor->leader->column - actor->column) >
                        order->magnitude) {
                    direction = direction_from_delta(
                        actor->leader->row - actor->row,
                        actor->leader->column - actor->column);
                } else {
                    if (__abs__(actor->leader->row - actor->row) >=
                            order->magnitude &&
                        __abs__(actor->leader->column - actor->column) >=
                            order->magnitude)
                        goto default_action;
                    direction = direction_from_delta(
                        actor->row - actor->leader->row,
                        actor->column - actor->leader->column);
                }
                try_actor_direction_fallbacks(actor, direction);
                goto finished;
        }
    }

default_action:
    update_actor_rest(actor);

finished:
    return 1;
}
/* ===== End inlined source: aichase.c ===== */
/* ===== Begin inlined source: dirmove.c ===== */
/* C254C instantiation of shared directional movement. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_EFFECT_ACTIONS
/* ===== Begin inlined source: actmove.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Directional actor movement and collision handling recovered from MAJIK.EXE. */

/* Contextual row name for the canonical index-cell grid. */
typedef qmajik_index_cell movement_row[QMAJIK_MAP_COLUMNS];

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define movement_column_delta ((int far *)(&movement_and_startup_data - 20))
#define movement_row_delta ((int far *)(&movement_and_startup_data))
#define movement_map \
    (*(movement_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define movement_hero \
    (*(qmajik_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The floor-list table pointer stored at 0x40ACA: one far pointer (the
   square's floor chain head) per slot. */
#define movement_floor_lists \
    (*(unsigned long far * far *)&floor_list_table)

/* Contextual name for the canonical follow/wander effect. */
typedef qmajik_effect_record ai_tick_record;

enum actor_movement_rule {
    ACTOR_SEEK_MAXIMUM_DISTANCE_SQUARED = 225,
    ACTOR_SEEK_QUARRY_MAGNITUDE = 2,
    ACTOR_DIRECTION_MAXIMUM_STEPS = 4,
    ACTOR_QUARRY_ADJACENT_DISTANCE = 1,
    ACTOR_MOVEMENT_ROLL_FACES = 20,
    ACTOR_MOVEMENT_ROLL_UNDER = 11
};

#define npc_seek_or_despawn(actor, record)                              \
    release_bound_actor((struct actor_record far *)(actor),             \
                        (struct effect_record far *)(record))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
/* Turn tick of a follower's seek effect: act randomly while a kind-0x89
   (scrambled-movement) effect is attached; despawn/reseek when more
   than fifteen squares (squared distance 225) from the leader; switch
   the effect to handler 0x94 with magnitude 2 once a quarry is fixed;
   otherwise walk toward the goal square packed in the magnitude word. */
int npc_seek_wander_tick(qmajik_actor far *actor,
                         ai_tick_record far *record)
{
    register int target_row;
    register int target_column;

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0)
        return choose_random_action(actor, record);

    if ((int)(((unsigned)actor->row - actor->leader->row) *
                  ((unsigned)actor->row - actor->leader->row) +
              ((unsigned)actor->column - actor->leader->column) *
                  ((unsigned)actor->column - actor->leader->column)) >
        ACTOR_SEEK_MAXIMUM_DISTANCE_SQUARED) {
        npc_seek_or_despawn(actor, record);
        actor->stored_moves++;
        return 1;
    }

    if (actor->quarry != 0 &&
        (actor->quarry->state_flags & QMAJIK_CREATURE_GONE) != 0)
        actor->quarry = 0;

    if (actor->quarry != 0) {
        record->handler = QMAJIK_HANDLER_FOLLOWER_POSITION;
        record->magnitude = ACTOR_SEEK_QUARRY_MAGNITUDE;
        actor->stored_moves++;
        return 1;
    }

    if (record->magnitude != 0 &&
        (actor->state_flags & QMAJIK_CREATURE_HUNTING) != 0) {
        target_row = record->magnitude & QMAJIK_LOW_BYTE_MASK;
        target_column = record->magnitude >> 8;
        try_actor_direction_fallbacks(
            actor, direction_from_delta(target_row - actor->row,
                                        target_column - actor->column));
        if (actor->row == target_row && actor->column == target_column)
            record->magnitude = 0;
    } else {
        update_actor_rest(actor);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MENU_SYSTEM
/* Walk an actor up to four steps in a direction: stop early beside its
   quarry (55% roll), give up at sight-blocking squares unless a
   kind-0x87 effect lets it pass a doorway (terrain 3), play sound 10
   when the moving actor is visible from the hero's square, and charge
   the move to the actor's banked turn credit.  When the hero moves,
   inspect the floor chain of the landing square. */
int move_actor_direction(qmajik_actor far *actor, int direction)
{
    unsigned long other;
    int step;
    int starting_row;
    int starting_column;
    register int row;
    register int column;

    column = actor->column;
    row = actor->row;
    starting_column = column;
    starting_row = row;

    for (step = 0; step < ACTOR_DIRECTION_MAXIMUM_STEPS; ++step) {
        if (cell_accepts_object(row, column) != 0) {
            starting_row = row;
            starting_column = column;
            if (movement_hero != actor &&
                actor->quarry != 0 &&
                __abs__((int)actor->quarry->row - row) <=
                    ACTOR_QUARRY_ADJACENT_DISTANCE &&
                __abs__((int)actor->quarry->column - column) <=
                    ACTOR_QUARRY_ADJACENT_DISTANCE &&
                random_below(ACTOR_MOVEMENT_ROLL_FACES) <
                    ACTOR_MOVEMENT_ROLL_UNDER)
                break;
        }

        column = movement_column_delta[direction] + column;
        row = movement_row_delta[direction] + row;
        if (cell_transmits_sight(row, column) != 0)
            continue;

        if (movement_map[row][column].terrain != QMAJIK_TERRAIN_WALLED ||
            find_record_by_kind(
                actor->effects, QMAJIK_EFFECT_WALL_PASSAGE) == 0) {
            if (step == 0 && movement_hero != actor)
                return 0;

            if (random_below(ACTOR_MOVEMENT_ROLL_FACES) <
                    ACTOR_MOVEMENT_ROLL_UNDER &&
                find_visible_actor(
                    movement_hero->row,
                    movement_hero->column,
                    actor->row, actor->column) != 0)
                play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

            detach_actor_from_cell(actor);
            add_actor_to_cell(starting_row, starting_column, actor);
            actor->stored_moves += pace_after_effects(actor);
            if (movement_hero != actor)
                return 1;

            if ((other = movement_floor_lists[
                     movement_map[row][column].floor_list]) == 0)
                return 1;
            inspect_current_cell(other, 1L);
            return 1;
        }
    }

    if (cell_accepts_object(row, column) == 0) {
        row = starting_row;
        column = starting_column;
    }
    detach_actor_from_cell(actor);
    add_actor_to_cell(row, column, actor);

    if (random_below(ACTOR_MOVEMENT_ROLL_FACES) <
            ACTOR_MOVEMENT_ROLL_UNDER &&
        find_visible_actor(
            movement_hero->row,
            movement_hero->column,
            actor->row, actor->column) != 0)
        play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

    if (movement_hero == actor) {
        if ((other = movement_floor_lists[
                 movement_map[row][column].floor_list]) != 0)
            inspect_current_cell(other, 1L);
    }
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
#endif

#undef movement_floor_lists
#undef movement_hero
#undef movement_map
#undef movement_row_delta
#undef movement_column_delta
/* ===== End inlined source: actmove.c ===== */
/* ===== End inlined source: dirmove.c ===== */
/* ===== End inlined source: freemove.c ===== */
#undef actor_record
#undef effect_record
#undef chase_message
#undef chase_actor_groups
#undef chase_grid
#undef current_actor
/* ===== Begin inlined source: yellcmd.c ===== */
#include "qapi.h"
#include "items.h"
#include "gstate.h"
/* Tamed-monster command. Recovered from MAJIK.EXE. */

enum yell_layout {
    YELL_SHARED_VIEW_EVENT_BYTES = 51,
    YELL_DESCRIPTOR_DETAIL_BYTES = 8
};

enum yell_order_handler {
    YELL_ATTACK_OR_FOLLOW_HANDLER = 148,
    YELL_MOVE_TO_POSITION_HANDLER = 149
};

enum yell_rule {
    YELL_DEFAULT_STANDOFF_DISTANCE = 2,
    YELL_ADJACENT_DISTANCE = 1,
    YELL_COMMAND_MOVE_DIVISOR = 6,
    YELL_COMMAND_MOVE_BONUS = 1,
    YELL_ESCAPE_KEY = 27,
    YELL_STANDOFF_MINIMUM = 2,
    YELL_STANDOFF_MAXIMUM = 10,
    YELL_TARGET_COLUMN_SHIFT = 8
};

#define YELL_MONSTER_EATS_CATEGORY 0x4000
#define YELL_REMOVE_ITEM_ANNOUNCED ((void far *)1L)

/* The standing order attached by tame.c: rewriting its
   handler retasks the monster (attack/follow or go to a
   square) and its magnitude carries the standoff distance or the
   packed column<<8|row destination. */
typedef qmajik_effect_record yell_order;

/* Item record (catalog 6). */
/* Creature record (catalog 3). */
typedef qmajik_actor yell_actor;

#define yell_map ((qmajik_index_row far *)shared_game_state.grid)

/* Item variant descriptor, 33 bytes (catalog 7). */
/* Item kind entry, 11 bytes (catalog 7). */
typedef yell_actor far * far *yell_actor_table;
typedef yell_order far * far *yell_field_table;
extern unsigned char floor_list_table;
#define special_actor_lists \
    (*(yell_actor_table *)(&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#define special_field_lists \
    (*(yell_field_table *) \
         (&floor_list_table + 2 * QMAJIK_FAR_POINTER_BYTES))
extern unsigned char item_definition_data;
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer


static char yell_confused[] = "you are too confused!";
static char yell_who[] = "yell at who?";
static char yell_no_monster[] = "no monster here";
static char yell_silence[] = "he can't hear you above the silence!";
static char yell_not_tamed[] = "monster not tamed to you!";
static char yell_wakes_exclaim[] = "he wakes up!";
static char yell_wakes[] = "he wakes up";
static char yell_slave_confused[] = "he's too confused";
static char yell_all_target[] = "target all tamed to who?";
static char yell_clear_targets[] =
    "clear all tamed monsters' targets? (y/n)";
static char yell_all_attack[] = "they all move to attack";
static char yell_select_target[] = "select target";
static char yell_too_far[] = "slave too far for exchange of goods";
static char yell_exchange[] = "Exchange goods with slave";
static char yell_exchange_choices[] = "(g)ive, (t)ake <esc>";
static char yell_exchange_nothing[] = "exchange nothing";
static char yell_quit_exchange[] = "Quit (y/n/<esc>)?";
static char yell_eats_prefix[] = "it eats the";
static char yell_more_exchange[] = "More (y/n/<esc>)?";
static char yell_command_choices[] =
    "(c)ast (g)et (w)ear (t)akeoff (CR to untarget) <esc> ";
static char yell_more_command[] = "more? ";
static char yell_aborted[] = "aborted";
static char yell_untargeted[] = "monster is untargeted";
static char yell_follows[] = "monster moves to follow";
static char yell_standoff[] =
    "enter standoff distance  < 10 steps ";
static char yell_moves_location[] = "it moves to the location";
static char yell_moves_attack[] = "it moves to attack";
static char yell_cannot_see[] = "it can't seem to see the enemy!";

/* The Ctrl-Y yell command: shout at a monster tamed to you to exchange
   goods, relay a cast/get/wear/takeoff order, retarget it (rewriting
   its standing order), or set its standoff distance; yelling
   at yourself retargets every tamed monster at once. Blocked by
   confusion and by silence fields
   on either square. */
int yell_at_tamed_monster(yell_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    yell_actor far *tamed_monster;
    yell_actor far *target_actor;
    yell_actor far *exchange_destination;
    yell_actor far *exchange_source;
    yell_order far *standing_order;
    qmajik_item far *transferred_item;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int key;
    register int exchange_key;

    if (find_record_by_kind(actor->effects,
                            QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(yell_confused);
        return 0;
    }

    row_pointer = &row;
    column_pointer = &column;
    write_message_line(yell_who);
    if (pick_map_target(actor, row_pointer, column_pointer) == 0)
        return 0;

    tamed_monster = special_actor_lists[
        yell_map[*row_pointer][*column_pointer].creature];
    if (tamed_monster == 0) {
        write_message_line(yell_no_monster);
        return 0;
    }

    if (find_record_by_kind(
            special_field_lists[
                yell_map[tamed_monster->row]
                                  [tamed_monster->column].record_list],
            QMAJIK_EFFECT_SILENCING_FIELD) != 0 ||
        find_record_by_kind(
            special_field_lists[
                yell_map[actor->row][actor->column].record_list],
            QMAJIK_EFFECT_SILENCING_FIELD) != 0) {
        write_message_line(yell_silence);
        return 0;
    }

    create_actor_position_record(shared_game_state.hero);
    if (tamed_monster->leader != actor &&
        tamed_monster != shared_game_state.hero) {
        write_message_line(yell_not_tamed);
        if ((tamed_monster->state_flags & QMAJIK_CREATURE_ASLEEP) == 0)
            return 0;
        write_message_line(yell_wakes_exclaim);
        set_record_state(tamed_monster, QMAJIK_CREATURE_HUNTING);
        return 0;
    }

    if ((tamed_monster->state_flags & QMAJIK_CREATURE_ASLEEP) != 0 &&
        tamed_monster != shared_game_state.hero) {
        write_message_line(yell_wakes);
        set_record_state(tamed_monster, QMAJIK_CREATURE_HUNTING);
    }

    if (find_record_by_kind(tamed_monster->effects,
                            QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(yell_slave_confused);
        return 0;
    }

    if (tamed_monster == shared_game_state.hero) {
        write_message_line(yell_all_target);
        pick_map_target(actor, row_pointer, column_pointer);
        target_actor = special_actor_lists[
            yell_map[*row_pointer][*column_pointer].creature];
        if (target_actor == shared_game_state.hero)
            target_actor = 0;

        if (target_actor == 0) {
            write_message_line(yell_clear_targets);
            key = 0;
            if ((key = read_key_code()) != 'y')
                return 0;
        }

        tamed_monster = shared_game_state.creature_list;
        while (tamed_monster != 0) {
            if (tamed_monster->leader == shared_game_state.hero &&
                tamed_monster != target_actor) {
                tamed_monster->quarry = target_actor;
                standing_order = find_record_by_kind(
                    tamed_monster->effects, QMAJIK_EFFECT_TAMED_ORDER);
                if (standing_order != 0) {
                    standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
                    standing_order->magnitude =
                        YELL_DEFAULT_STANDOFF_DISTANCE;
                }
            }
            tamed_monster = tamed_monster->next;
        }
        if (key != 'y')
            write_message_line(yell_all_attack);
        goto action_finished;
    }

    write_message_line(yell_select_target);
    pick_map_target(actor, row_pointer, column_pointer);
    target_actor = special_actor_lists[
        yell_map[*row_pointer][*column_pointer].creature];

    if (tamed_monster->leader != target_actor)
        goto order_target;

    if (__abs__((int)actor->row - tamed_monster->row) >
            YELL_ADJACENT_DISTANCE ||
        __abs__((int)actor->column - tamed_monster->column) >
            YELL_ADJACENT_DISTANCE) {
        write_message_line(yell_too_far);
        return 0;
    }

exchange_heading:
    write_message_line(yell_exchange);
    write_message_line(yell_exchange_choices);
exchange_choice:
    key = getch();
exchange_process_choice:
    switch (key) {
    case 'g':
        exchange_destination = tamed_monster;
        exchange_source = actor;
        break;
    case 't':
        exchange_destination = actor;
        exchange_source = tamed_monster;
        break;
    default:
        write_message_line(yell_exchange_nothing);
        standing_order = find_record_by_kind(
            tamed_monster->effects, QMAJIK_EFFECT_TAMED_ORDER);
        if (standing_order != 0) {
            standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
            standing_order->magnitude = YELL_DEFAULT_STANDOFF_DISTANCE;
        }
        redraw_current_game_screen();
        return 0;
    }

    if ((transferred_item = exchange_object(
             exchange_source, exchange_destination)) == 0) {
        write_message_line(yell_quit_exchange);
        if (getch() == 'n')
            goto exchange_cost;
        goto exchange_done;
    } else if (exchange_destination == tamed_monster) {
        /* Gifts of an eaten category vanish down the monster's gullet. */
        kind_entry = &definition_groups[transferred_item->item_class]
                                       [transferred_item->kind];
        descriptor = &kind_entry->variants[transferred_item->variant];
        if ((descriptor->categories & YELL_MONSTER_EATS_CATEGORY) != 0) {
            unlink_actor_node(exchange_destination, transferred_item);
            transferred_item->row = tamed_monster->row;
            transferred_item->column = tamed_monster->column;
            any_effect_handles(transferred_item->effects,
                               QMAJIK_TAG_ITEM_USE, transferred_item);
            strcpy(message_buffer, yell_eats_prefix);
            strcat(message_buffer,
                   format_item_display_name(transferred_item));
            write_message_line(message_buffer);
            place_on_map(tamed_monster->row, tamed_monster->column,
                         transferred_item);
            remove_actor_record(transferred_item,
                                YELL_REMOVE_ITEM_ANNOUNCED);
        }
    }

exchange_cost:
    actor->stored_moves += pace_after_effects(actor) /
                               YELL_COMMAND_MOVE_DIVISOR +
                           YELL_COMMAND_MOVE_BONUS;
    write_message_line(yell_more_exchange);
    if ((exchange_key = getch()) == YELL_ESCAPE_KEY) {
exchange_done:
        redraw_current_game_screen();
        standing_order = find_record_by_kind(
            tamed_monster->effects, QMAJIK_EFFECT_TAMED_ORDER);
        standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
        standing_order->magnitude = YELL_DEFAULT_STANDOFF_DISTANCE;
        ++actor->stored_moves;
        return 1;
    }
    if (exchange_key != 'n')
        goto exchange_process_choice;
    goto exchange_heading;

order_target:
    standing_order = find_record_by_kind(
        tamed_monster->effects, QMAJIK_EFFECT_TAMED_ORDER);
    if (tamed_monster != target_actor)
        goto set_new_target;

command_prompt:
    write_message_line(yell_command_choices);
    key = read_and_echo_key();
    switch (key) {
    case 'c':
        cast_spell(tamed_monster);
        goto action_finished;

    case 'g':
command_get:
        get_item_from_pack(tamed_monster);
        actor->stored_moves += pace_after_effects(actor) /
                                   YELL_COMMAND_MOVE_DIVISOR +
                               YELL_COMMAND_MOVE_BONUS;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_get;
        return 1;

    case 'w':
command_wear:
        action_w_for_actor(tamed_monster);
        actor->stored_moves += pace_after_effects(actor) /
                                   YELL_COMMAND_MOVE_DIVISOR +
                               YELL_COMMAND_MOVE_BONUS;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_wear;
        return 1;

    case 't':
command_take_off:
        action_t_for_actor(tamed_monster);
        actor->stored_moves += pace_after_effects(actor) /
                                   YELL_COMMAND_MOVE_DIVISOR +
                               YELL_COMMAND_MOVE_BONUS;
        write_message_line(yell_more_command);
        key = read_and_echo_key();
        if (key == 'y')
            goto command_take_off;
        return 1;

    case YELL_ESCAPE_KEY:
        ++actor->stored_moves;
        write_message_line(yell_aborted);
        return 0;

    default:
        write_message_line(yell_untargeted);
        tamed_monster->quarry = 0;
        actor->stored_moves += pace_after_effects(actor) /
                                   YELL_COMMAND_MOVE_DIVISOR +
                               YELL_COMMAND_MOVE_BONUS;
        write_message_line(yell_follows);
        standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
        write_message_line(yell_standoff);
        read_text_input(message_buffer);
        key = atol(message_buffer);
        key = key <= 0 ? YELL_STANDOFF_MINIMUM : key;
        key = key > YELL_STANDOFF_MAXIMUM
                  ? YELL_STANDOFF_MAXIMUM
                  : key;
        standing_order->magnitude = key;
        return 1;
    }

set_new_target:
    if (target_actor == 0) {
        write_message_line(yell_moves_location);
        standing_order->handler = YELL_MOVE_TO_POSITION_HANDLER;
        standing_order->magnitude =
            (*column_pointer << YELL_TARGET_COLUMN_SHIFT) | *row_pointer;
    } else {
        write_message_line(yell_moves_attack);
        standing_order->handler = YELL_ATTACK_OR_FOLLOW_HANDLER;
        standing_order->magnitude = YELL_DEFAULT_STANDOFF_DISTANCE;
        if (find_visible_actor(tamed_monster->row, tamed_monster->column,
                               target_actor->row,
                               target_actor->column) == 0)
            write_message_line(yell_cannot_see);
        tamed_monster->quarry = target_actor;
    }

action_finished:
    actor->stored_moves += pace_after_effects(actor) /
                               YELL_COMMAND_MOVE_DIVISOR +
                           YELL_COMMAND_MOVE_BONUS;
    return 1;
}
/* ===== End inlined source: yellcmd.c ===== */
/* ===== Begin inlined source: curdraw.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Current-actor view redraw sequence recovered from MAJIK.EXE. */

#define current_actor (*(void far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define view_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))


/* Redraw the whole play screen: the dungeon heading, every panel stage
   for the hero (+0x143), and a forced map redraw at the view corner
   (+0x114/+0x116). */
void redraw_current_game_screen(void)
{
    draw_dungeon_level_heading();
    refresh_creature_panel(current_actor);
    redraw_map_viewport(view_row, view_column, 1);
}
/* ===== End inlined source: curdraw.c ===== */
#undef view_row
#undef view_column
#undef current_actor
/* ===== End inlined source: reltarg.c ===== */
/* ===== Begin inlined source: trapmiss.c ===== */
/* Trap-door near-miss wrapper from segment 0x254c. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_EFFECT_ACTIONS
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: gamewrap.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Small far-call wrappers and their messages recovered from MAJIK.EXE. */
#include <stdio.h>

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#define out_of_memory_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(355))
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
char still_in_pit_message[] = "you are still stuck in the pit";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
char trap_door_escape_message[] = "you almost fall through a trap door!";
#else
extern char trap_door_escape_message[];
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
/* The out-of-memory bailout (MAJIK+0x04716, catalog 17 OUT_OF_MEMORY):
   shut the graphics driver down, print "no memory", and exit. */
void out_of_memory_exit(void)
{
    cleardevice();
    closegraph();
    restorecrtmode();
    printf(out_of_memory_message);
    exit(1);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Trap-door near miss: play sound 6 and announce the escape. */
int select_mode_six_and_show_text(void)
{
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    write_message_line(trap_door_escape_message);
    return 1;
}
#endif
#endif

#if (!defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS) && \
    (!defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY)
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define current_action \
    (*(qmajik_actor far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Definition-handler wrapper: replace the unused target with the acting
   creature and forward the item to the summoning trap. */
int apply_current_action_pair(void far *unused_target,
                              qmajik_item far *item)
{
    spawn_timed_context_effect(current_action, item);
    return 1;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
/* Expiry pair for a light record: apply the light change, then detach
   and free the record's run (unlink.c signature: owner, run head). */
int apply_two_operations(void far *owner, void far *run)
{
    apply_light(owner, run);
    detach_and_free_object_run(owner, run);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Pit handler: announce the creature is still stuck and charge it a
   full move's worth of banked turn credit (it loses the turn). */
int accumulate_record_value(qmajik_actor far *record,
                            void far *unused_context)
{
    write_message_line(still_in_pit_message);
    record->stored_moves += pace_after_effects(record);
    return 1;
}
#endif
/* ===== End inlined source: gamewrap.c ===== */
/* ===== End inlined source: trapmiss.c ===== */

/* ---- next historical module of the C254C0 translation unit ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Contiguous late C254C run recovered as one Turbo C translation unit. */

/* ===== Begin inlined source: telfocus.c ===== */
/* Teleport/focus behavior followed by level drain and item naming. */

/* ===== Begin inlined source: telfoc.c ===== */
/* Contiguous C254C run spanning teleport and focus-glyph code. */

/* ===== Begin inlined source: teleport.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Actor teleport and display repair recovered from MAJIK.EXE. */

#define teleport_shared \
    (*(qmajik_game_state_record near *)QMAJIK_GAME_DATA_BASE)
extern unsigned char video_class;
#define teleport_screen \
    (*(qmajik_display_runtime near *) \
         ((unsigned char near *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))

static char teleport_message[] = "you teleport";

/* Teleport a creature to an open square beside the acting creature:
   erase and repaint its old square (with a message when the mover is
   the hero), reattach it at the found position, and rescroll the view
   when the hero moved out of it. The guard takes signed differences --
   the mover must sit at least two rows and two columns before the
   caster's square, exactly as compiled. */
int teleport_actor(qmajik_actor far *actor)
{
    int display_code;
    int far *row_address;
    int far *column_address;
    int selected_row;
    int selected_column;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    if (teleport_shared.focus_actor->row - row < 2 ||
        teleport_shared.focus_actor->column - column < 2)
        return 0;

    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_actor_from_cell(actor);
    if (teleport_shared.hero == actor) {
        moveto(
            (row - teleport_shared.view_top + 1) *
                teleport_screen.cell_width,
            (column - teleport_shared.view_left + 1) *
                teleport_screen.cell_height);
        display_code = map_cell_glyph(row, column);
        teleport_shared.glyph_echo.bytes[0] =
            display_code & QMAJIK_LOW_BYTE_MASK;
        draw_game_text(0, &teleport_shared.glyph_echo.bytes[0]);
        write_message_line(teleport_message);
        teleport_shared.screen_cells[row][column].glyph =
            display_code & QMAJIK_LOW_BYTE_MASK;
    }
    teleport_shared.screen_cells[row][column].flags |= 1;

    row_address = &selected_row;
    column_address = &selected_column;
    *row_address = teleport_shared.focus_actor->row;
    *column_address = teleport_shared.focus_actor->column;
    find_open_position(row_address, column_address);
    place_cell_payload(*row_address, *column_address, actor);

    if (teleport_shared.hero == actor) {
        if (record_is_in_view(teleport_shared.hero) == 0)
            adjust_scrolling_view(
                teleport_shared.hero->row,
                teleport_shared.hero->column,
                0, 4, teleport_shared.hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
/* ===== End inlined source: teleport.c ===== */
#define actor_record focus_actor_record
#define display_cell focus_display_cell
/* ===== Begin inlined source: focusg.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Three focus-actor glyph transitions recovered from MAJIK.EXE. */

enum focus_glyph_transition_rule {
    QMAJIK_FOCUS_GLYPH_ROLL_FACES = 10,
    QMAJIK_FOCUS_GLYPH_CHANGE_AT_OR_ABOVE = 6
};
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

char focus_glyph_prefix[] = "the ";
char focus_glyph_b_suffix[] = " turns into a bat!";
char focus_glyph_v_suffix[] = " regains his form!";
char focus_glyph_a_suffix[] = " turns into a wolf!";

/* Turn the acting creature's glyph to 'b' (a bat) -- 40% chance, never
   when it already is one -- announcing it when the hero can see the
   square; marks the square changed and charges one minimum action. */
int change_focus_glyph_b(void)
{
    if (shared_game_state.focus_actor->glyph == 'b' ||
        random_below(QMAJIK_FOCUS_GLYPH_ROLL_FACES) <
            QMAJIK_FOCUS_GLYPH_CHANGE_AT_OR_ABOVE)
        return 0;
    shared_game_state.focus_actor->glyph = 'b';
    if (position_is_in_view(shared_game_state.focus_actor->row,
                            shared_game_state.focus_actor->column) &&
        can_see_coordinate(shared_game_state.hero,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_game_state.focus_actor));
        strcat(message_buffer, focus_glyph_b_suffix);
        write_message_line(message_buffer);
    }
    shared_game_state.screen_cells[shared_game_state.focus_actor->row]
        [shared_game_state.focus_actor->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}

/* Turn the acting creature's glyph back to 'V' (the vampire regains
   his form) under the same odds, visibility message, and cost. */
int change_focus_glyph_v(void)
{
    if (shared_game_state.focus_actor->glyph == 'V' ||
        random_below(QMAJIK_FOCUS_GLYPH_ROLL_FACES) <
            QMAJIK_FOCUS_GLYPH_CHANGE_AT_OR_ABOVE)
        return 0;
    shared_game_state.focus_actor->glyph = 'V';
    if (position_is_in_view(shared_game_state.focus_actor->row,
                            shared_game_state.focus_actor->column) &&
        can_see_coordinate(shared_game_state.hero,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_game_state.focus_actor));
        strcat(message_buffer, focus_glyph_v_suffix);
        write_message_line(message_buffer);
    }
    shared_game_state.screen_cells[shared_game_state.focus_actor->row]
        [shared_game_state.focus_actor->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}

/* Turn the acting creature's glyph to 'a' (the message says wolf)
   under the same odds, visibility message, and cost. */
int change_focus_glyph_a(void)
{
    if (shared_game_state.focus_actor->glyph == 'a' ||
        random_below(QMAJIK_FOCUS_GLYPH_ROLL_FACES) <
            QMAJIK_FOCUS_GLYPH_CHANGE_AT_OR_ABOVE)
        return 0;
    shared_game_state.focus_actor->glyph = 'a';
    if (position_is_in_view(shared_game_state.focus_actor->row,
                            shared_game_state.focus_actor->column) &&
        can_see_coordinate(shared_game_state.hero,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_game_state.focus_actor));
        strcat(message_buffer, focus_glyph_a_suffix);
        write_message_line(message_buffer);
    }
    shared_game_state.screen_cells[shared_game_state.focus_actor->row]
        [shared_game_state.focus_actor->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}
/* ===== End inlined source: focusg.c ===== */
#undef display_cell
#undef actor_record
/* ===== End inlined source: telfoc.c ===== */
/* ===== Begin inlined source: drainnam.c ===== */
/* Level-drain, name-selection, and item-drain group. */

/* ===== Begin inlined source: levdrain.c ===== */
#include "qapi.h"
#include "bestaddr.h"
#include "gstate.h"
#include "legacyio.h"
/* Experience-level draining and player-stat loss recovered from MAJIK.EXE. */

enum level_drain_rule {
    LEVEL_DRAIN_THRESHOLD_LEVEL_ADJUSTMENT = 2
};

/* The drain path used a signed long literal; the advancement path uses the
   unsigned form, and Turbo C generates them differently. */
#define LEVEL_DRAIN_REQUIREMENT_INCREMENT 262144L

/* Contextual name for the canonical draining effect. */
typedef qmajik_effect_record drain_source;

#define experience_thresholds \
    ((unsigned long far *)((unsigned char far *)&bestiary_data + \
                           QMAJIK_EXPERIENCE_REQUIREMENTS_OFFSET))
extern char far shared_message_buffer[];
#define drain_message_buffer shared_message_buffer


static char drain_attack_format[] = "the %s leans closer!";
static char drain_player_message[] = "your life force fades!";
static char lost_level_message[] = "You lose an experience level!";
static char lost_mana_message[] = "you lose some mana!";
static char weaker_message[] = "you feel weaker!";
static char stupider_message[] = "you feel stupider!";
static char foolish_message[] = "you feel foolish!";
static char clumsier_message[] = "you feel clumsier!";
static char feeble_message[] = "you feel feeble";

/* The acting monster drains experience from its victim (transferring
   the loss to itself), then walks the victim down through every level
   its remaining experience no longer covers -- each lost level costing
   the hero mana (rolled on wisdom for the caster classes, otherwise on
   intelligence), a slice of maximum health rolled on constitution, and
   class-dependent 30% chances of losing a stat pair. Per-class
   thresholds double each level, clamped to +0x40000 a step. */
int drain_experience_level(qmajik_actor far *actor,
                           drain_source far *source)
{
    int drain_complete;
    unsigned long threshold;
    register int character_class;
    register int level_step_or_growth_limit;

    play_sound_effect(QMAJIK_SOUND_HISS_CONTINUOUS);
    sprintf(drain_message_buffer, drain_attack_format,
            describe_related_owner(shared_game_state.focus_actor));
    write_message_line(drain_message_buffer);

    if (resolve_actor_attack(shared_game_state.focus_actor, actor) == 0)
        return 1;

    if (shared_game_state.hero == actor)
        write_message_line(drain_player_message);

    threshold = actor->stats->experience -
                (source->magnitude / QMAJIK_DRAIN_MAGNITUDE_DIVISOR +
                 QMAJIK_DRAIN_MANA_BASE_LOSS) *
                    QMAJIK_DRAIN_EXPERIENCE_SCALE;
    shared_game_state.focus_actor->stats->experience +=
        actor->stats->experience - threshold;
    /* threshold is unsigned long here, exactly as recovered. */
    if (threshold < 0L) {
        destroy_actor(actor);
        return 1;
    }
    actor->stats->experience = threshold;

    drain_complete = 0;
    character_class = actor->variant;
    while (drain_complete == 0) {
        if (actor->level == 1) {
            threshold = 0L;
        } else {
            threshold = experience_thresholds[character_class];
            for (level_step_or_growth_limit = 0;
                 level_step_or_growth_limit <
                     actor->level - LEVEL_DRAIN_THRESHOLD_LEVEL_ADJUSTMENT;
                 ++level_step_or_growth_limit) {
                if (threshold < LEVEL_DRAIN_REQUIREMENT_INCREMENT)
                    threshold += threshold;
                else
                    threshold += LEVEL_DRAIN_REQUIREMENT_INCREMENT;
            }
        }

        if (actor->stats->experience < threshold) {
            --actor->level;
            if (shared_game_state.hero == actor) {
                write_message_line(lost_level_message);
                write_message_line(lost_mana_message);

                /* Caster classes roll the mana loss on wisdom. */
                if (character_class == QMAJIK_CLASS_ROW_12 ||
                    character_class == QMAJIK_CLASS_ROW_14 ||
                    character_class == QMAJIK_CLASS_ROW_15 ||
                    character_class == QMAJIK_CLASS_ROW_06 ||
                    character_class == QMAJIK_CLASS_ROW_20) {
                    actor->stats->maximum_mana -=
                        random_below(
                            actor->stats->working_stats[QMAJIK_WISDOM_BASE_STAT_INDEX]) /
                            QMAJIK_LEVEL_STAT_DIVISOR +
                        QMAJIK_DRAIN_MANA_BASE_LOSS;
                } else {
                    actor->stats->maximum_mana -=
                        random_below(
                            actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) /
                            QMAJIK_LEVEL_STAT_DIVISOR +
                        QMAJIK_DRAIN_MANA_BASE_LOSS;
                }

                if ((character_class == QMAJIK_CLASS_ROW_01 ||
                     character_class == QMAJIK_CLASS_ROW_21 ||
                     character_class == QMAJIK_CLASS_ROW_04 ||
                     character_class == QMAJIK_CLASS_ROW_05 ||
                     character_class == QMAJIK_CLASS_ROW_03 ||
                     character_class == QMAJIK_CLASS_ROW_13 ||
                     character_class == QMAJIK_CLASS_ROW_15 ||
                     character_class == QMAJIK_CLASS_ROW_06) &&
                    random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                    write_message_line(weaker_message);
                    --actor->stats->working_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX];
                }

                if ((character_class == QMAJIK_CLASS_ROW_02 ||
                     character_class == QMAJIK_CLASS_ROW_07 ||
                     character_class == QMAJIK_CLASS_ROW_08 ||
                     character_class == QMAJIK_CLASS_ROW_09 ||
                     character_class == QMAJIK_CLASS_ROW_03 ||
                     character_class == QMAJIK_CLASS_ROW_21) &&
                    random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                    write_message_line(stupider_message);
                    --actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX];
                }

                if ((character_class == QMAJIK_CLASS_ROW_12 ||
                     character_class == QMAJIK_CLASS_ROW_14 ||
                     character_class == QMAJIK_CLASS_ROW_15 ||
                     character_class == QMAJIK_CLASS_ROW_06 ||
                     character_class == QMAJIK_CLASS_ROW_20) &&
                    random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                    write_message_line(foolish_message);
                    --actor->stats->working_stats[QMAJIK_WISDOM_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_WISDOM_BASE_STAT_INDEX];
                }

                if ((character_class == QMAJIK_CLASS_ROW_06 ||
                     character_class == QMAJIK_CLASS_ROW_11 ||
                     character_class == QMAJIK_CLASS_ROW_05 ||
                     character_class == QMAJIK_CLASS_ROW_13) &&
                    random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                    write_message_line(clumsier_message);
                    --actor->stats->working_stats[QMAJIK_AGILITY_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX];
                }

                actor->stats->maximum_hit_points -=
                    random_below(
                        actor->stats->working_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX]) /
                    QMAJIK_LEVEL_STAT_DIVISOR;

                if (character_class == QMAJIK_CLASS_ROW_01 ||
                    character_class == QMAJIK_CLASS_ROW_21 ||
                    character_class == QMAJIK_CLASS_ROW_04 ||
                    character_class == QMAJIK_CLASS_ROW_05 ||
                    character_class == QMAJIK_CLASS_ROW_03 ||
                    character_class == QMAJIK_CLASS_ROW_13 ||
                    character_class == QMAJIK_CLASS_ROW_15 ||
                    character_class == QMAJIK_CLASS_ROW_06)
                    level_step_or_growth_limit =
                        QMAJIK_LEVEL_COMMON_GROWTH_LIMIT;
                else
                    level_step_or_growth_limit =
                        QMAJIK_LEVEL_UNCOMMON_GROWTH_LIMIT;

                if (random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                        level_step_or_growth_limit) {
                    write_message_line(feeble_message);
                    --actor->stats->working_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX];
                    --actor->stats->base_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX];
                }

                draw_level(actor);
                refresh_creature_panel(actor);
            }
        } else {
            drain_complete = 1;
        }
    }

    if (shared_game_state.hero == actor)
        draw_experience(actor);
    return 1;
}
/* ===== End inlined source: levdrain.c ===== */
#define effect_record namesel_effect_record
/* ===== Begin inlined source: namesel.c ===== */
#include "qapi.h"
#include "bestaddr.h"
#include "gstate.h"
/* Summon-monster name selection recovered from MAJIK.EXE. */

#define named_selection_actor shared_game_state.focus_actor
#define name_groups \
    ((qmajik_actor_kind far *) \
         ((unsigned char far *)&bestiary_data + \
          QMAJIK_BESTIARY_KIND_TABLE_OFFSET))
extern char far shared_message_buffer[];
#define shared_input_buffer shared_message_buffer

char named_selection_prompt[] = "summon monster: which one? ";
char named_selection_missing[] = "no such monster";

/* The summon-monster prompt: read a name, scan the twenty-three
   creature kinds' templates for it, and spawn magnitude-strength
   copies beside the acting creature. */
int summon_monster_by_name(qmajik_actor far *summoning_actor,
                       qmajik_pool_record far *effect)
{
    qmajik_actor_template far *templates;
    register int kind;
    register int variant;

    (void)summoning_actor;
    write_message_line(named_selection_prompt);
    read_text_input(shared_input_buffer);
    for (kind = 0; kind < QMAJIK_CREATURE_KIND_TABLE_ENTRIES; ++kind) {
        templates = name_groups[kind].variants;
        for (variant = 0;
             variant < name_groups[kind].variant_count; ++variant) {
            if (text_different(templates[variant].name,
                               shared_input_buffer) == 0) {
                populate_actors(kind, variant, effect->magnitude, 1,
                                named_selection_actor->row,
                                named_selection_actor->column);
                return 1;
            }
        }
    }
    write_message_line(named_selection_missing);
    return 1;
}

#undef name_groups
#undef named_selection_actor
/* ===== End inlined source: namesel.c ===== */
#undef effect_record
/* ===== Begin inlined source: itemdrn.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Holy/unholy aura vitality drain recovered from MAJIK.EXE. */

enum qmajik_aura_drain_rule {
    QMAJIK_HOLY_AURA_SELECTOR = 62,
    QMAJIK_HOLY_AURA_EFFECT = 125,
    QMAJIK_UNHOLY_AURA_EFFECT = 164,
    QMAJIK_AURA_DRAIN_DIVISOR = 6,
    QMAJIK_AURA_DRAIN_BONUS = 1
};

extern char far shared_message_buffer[];

char item_drain_prefix[] = "the monster screams in rage at the ";
char item_drain_first[] = "holyness";
char item_drain_second[] = "unholyness";
char item_drain_death[] = "it is banished!";

/* Drain a creature bearing the selected holy or unholy aura effect. It loses
   a sixth of
   its hit points plus one and is banished below zero; the scream is
   reported only when the hero is the acting creature. */
int drain_aura_bearer(qmajik_actor far *actor,
                      qmajik_effect_record far *effect)
{
    register int aura_kind;

    if (effect->kind == QMAJIK_HOLY_AURA_SELECTOR)
        aura_kind = QMAJIK_HOLY_AURA_EFFECT;
    else
        aura_kind = QMAJIK_UNHOLY_AURA_EFFECT;

    if (find_record_by_kind(actor->effects, aura_kind) != 0) {
        if (shared_game_state.focus_actor == shared_game_state.hero) {
            sprintf(shared_message_buffer, item_drain_prefix);
            if (aura_kind == QMAJIK_HOLY_AURA_EFFECT)
                strcat(shared_message_buffer, item_drain_first);
            else
                strcat(shared_message_buffer, item_drain_second);
            write_message_line(shared_message_buffer);
        }
        actor->stats->hit_points -=
            actor->stats->hit_points / QMAJIK_AURA_DRAIN_DIVISOR +
            QMAJIK_AURA_DRAIN_BONUS;
        if (actor->stats->hit_points < 0) {
            write_message_line(item_drain_death);
            destroy_actor(actor);
            return 1;
        }
    }
    return 0;
}
/* ===== End inlined source: itemdrn.c ===== */
/* ===== End inlined source: drainnam.c ===== */
/* ===== End inlined source: telfocus.c ===== */
/* ===== Begin inlined source: faritem.c ===== */
/* Late far-call wrappers followed by population and item effects. */

/* ===== Begin inlined source: actspawn.c ===== */
/* Acting-creature timed-spawn wrapper from segment 0x254c. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_EFFECT_ACTIONS
#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: gamewrap.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Small far-call wrappers and their messages recovered from MAJIK.EXE. */
#include <stdio.h>

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#define out_of_memory_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(355))
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
char still_in_pit_message[] = "you are still stuck in the pit";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
char trap_door_escape_message[] = "you almost fall through a trap door!";
#else
extern char trap_door_escape_message[];
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
/* The out-of-memory bailout (MAJIK+0x04716, catalog 17 OUT_OF_MEMORY):
   shut the graphics driver down, print "no memory", and exit. */
void out_of_memory_exit(void)
{
    cleardevice();
    closegraph();
    restorecrtmode();
    printf(out_of_memory_message);
    exit(1);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Trap-door near miss: play sound 6 and announce the escape. */
int select_mode_six_and_show_text(void)
{
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    write_message_line(trap_door_escape_message);
    return 1;
}
#endif
#endif

#if (!defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS) && \
    (!defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY)
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define current_action \
    (*(qmajik_actor far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Definition-handler wrapper: replace the unused target with the acting
   creature and forward the item to the summoning trap. */
int apply_current_action_pair(void far *unused_target,
                              qmajik_item far *item)
{
    spawn_timed_context_effect(current_action, item);
    return 1;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
/* Expiry pair for a light record: apply the light change, then detach
   and free the record's run (unlink.c signature: owner, run head). */
int apply_two_operations(void far *owner, void far *run)
{
    apply_light(owner, run);
    detach_and_free_object_run(owner, run);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Pit handler: announce the creature is still stuck and charge it a
   full move's worth of banked turn credit (it loses the turn). */
int accumulate_record_value(qmajik_actor far *record,
                            void far *unused_context)
{
    write_message_line(still_in_pit_message);
    record->stored_moves += pace_after_effects(record);
    return 1;
}
#endif
/* ===== End inlined source: gamewrap.c ===== */
/* ===== End inlined source: actspawn.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef current_action
/* ===== Begin inlined source: popitem.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor population, status effects, potion mixing, and map targeting. */

extern unsigned char video_class;
extern unsigned char item_definition_data;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];

/* ===== Begin inlined source: popactor.c ===== */
/* C254C instantiation of actor population and timed spawning. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_EFFECT_ACTIONS
/* ===== Begin inlined source: spawnact.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "bestdata.h"
/* Actor population and placement recovered from MAJIK.EXE. */

enum actor_spawn_rule {
    ACTOR_SPAWN_TIMED_KIND = 7,
    ACTOR_SPAWN_RANDOM_CHOICE = -1,
    ACTOR_SPAWN_TIMED_LEVEL_ROLL = 10,
    ACTOR_SPAWN_TIMED_LEVEL_BASE = 20,
    ACTOR_SPAWN_POPULATION_LIMIT = 50,
    ACTOR_SPAWN_STRENGTH_DIVISOR = 6,
    ACTOR_SPAWN_EFFECT_ROLL_FACES = 100,
    ACTOR_SPAWN_EFFECT_ROLL_UNDER = 51,
    ACTOR_SPAWN_FIRST_TURN_DELAY = 2,
    ACTOR_SPAWN_OPTIONAL_EFFECT_INDEX = 149
};

#define ACTOR_SPAWN_OPTIONAL_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | ACTOR_SPAWN_OPTIONAL_EFFECT_INDEX)

extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define spawn_grid \
    (*(qmajik_index_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* The creature-list table pointer at 0x40ACE (floor_list_table + 4):
   one far pointer -- the creature standing there -- per slot.  The name
   is kept for the umbrella units that #undef it. */
#define spawn_terrain_definitions \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + QMAJIK_FAR_POINTER_BYTES))

#define timed_effect_text_buffer shared_message_buffer

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
static char timed_effect_failed[] = "nothing arrives, WHEW!";
static char timed_effect_appears[] = "you feel the air displace";

/* Delayed arrival: make a class-7 creature at level 20+d10; announce
   it when the hero has a path to the acting creature's square; find an
   open square near there, set the newcomer hunting, schedule its first
   act one move ahead of the clock (charging the summoner a move too,
   unless the summoner is the hero), place it, and link it into the
   creatures-alive chain. */
int spawn_timed_context_effect(qmajik_actor far *unused_actor,
                               qmajik_item far *unused_item)
{
    qmajik_actor far *record;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;

    record = create_creature(
        ACTOR_SPAWN_TIMED_KIND,
        ACTOR_SPAWN_RANDOM_CHOICE,
        ACTOR_SPAWN_RANDOM_CHOICE,
        random_below(ACTOR_SPAWN_TIMED_LEVEL_ROLL) +
            ACTOR_SPAWN_TIMED_LEVEL_BASE);
    if (record == 0) {
        strcpy(timed_effect_text_buffer, timed_effect_failed);
        write_message_line(timed_effect_text_buffer);
        goto finished;
    }

    if (can_see_coordinate(
            shared_game_state.hero,
            shared_game_state.focus_actor->row,
            shared_game_state.focus_actor->column) != 0)
        write_message_line(timed_effect_appears);

    row_pointer = &row;
    column_pointer = &column;
    *row_pointer = shared_game_state.focus_actor->row;
    *column_pointer = shared_game_state.focus_actor->column;
    find_open_position(row_pointer, column_pointer);

    set_record_state(record, QMAJIK_STATE_START_HUNTING);
    record->stored_moves =
        pace_after_effects(record) + shared_game_state.game_clock;
    if (shared_game_state.focus_actor != shared_game_state.hero)
        shared_game_state.focus_actor->stored_moves +=
            pace_after_effects(shared_game_state.focus_actor);

    place_cell_payload(*row_pointer, *column_pointer, record);
    record->next = shared_game_state.creature_list;
    if (shared_game_state.creature_list != 0)
        record->next->previous = record;
    shared_game_state.creature_list = record;

finished:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
/* Stock creatures of a kind: a negative request derives the count from
   strength/6 up to the fifty-creature cap and, when the hero is acting,
   picks a target square and fixes the hero's quarry on the creature
   standing there.  Each newcomer may lose a kind-0x8095 effect chain
   (even chance), starts hunting with the acting creature's quarry, is
   scheduled two turns ahead, placed on an open square near the target,
   and linked into the creatures-alive chain. */
int populate_actors(int kind, int variant, int strength, int requested,
                    int row_argument, int column_argument)
{
    int far *row_address;
    int far *column_address;
    int row;
    int column;
    qmajik_actor far *created;
    qmajik_actor far *scan;
    void far *related;
    register int count;
    register int index;

    count = requested;
    row_address = &row;
    column_address = &column;
    row = row_argument;
    column = column_argument;

    if (count < 0) {
        count = 0;
        scan = shared_game_state.creature_list;
        while (scan != 0) {
            count++;
            scan = scan->next;
        }
        count = ACTOR_SPAWN_POPULATION_LIMIT - count;
        count = strength / ACTOR_SPAWN_STRENGTH_DIVISOR < count
            ? strength / ACTOR_SPAWN_STRENGTH_DIVISOR : count;
        if (count <= 0)
            return 0;

        if (shared_game_state.focus_actor == shared_game_state.hero) {
            pick_map_target(shared_game_state.hero,
                                     row_address, column_address);
            if (spawn_terrain_definitions
                    [spawn_grid[*row_address]
                         [*column_address].creature] != 0) {
                shared_game_state.hero->quarry =
                    spawn_terrain_definitions
                        [spawn_grid[*row_address]
                             [*column_address].creature];
            }
            else {
                write_message_line(missing_spawn_terrain_message);
                return 0;
            }
        }
    }
    else {
        row = row_argument;
        column = column_argument;
    }

    index = 0;
    while (index < count) {
        created = create_spawn_actor(
            kind, variant, ACTOR_SPAWN_RANDOM_CHOICE, strength);
        if (created != 0) {
            if (random_below(ACTOR_SPAWN_EFFECT_ROLL_FACES) <
                    ACTOR_SPAWN_EFFECT_ROLL_UNDER) {
                if ((related = find_record_by_kind(
                         created->effects,
                         ACTOR_SPAWN_OPTIONAL_EFFECT)) != 0)
                    detach_and_free_effect(created, related);
            }
            play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
            set_record_state(created, QMAJIK_STATE_START_HUNTING);
            created->stored_moves = shared_game_state.game_clock +
                ACTOR_SPAWN_FIRST_TURN_DELAY;
            created->quarry = shared_game_state.focus_actor->quarry;
            prepare_spawn_coordinates(row_address, column_address);
            created->next = shared_game_state.creature_list;
            if (shared_game_state.creature_list != 0)
                created->next->previous = created;
            shared_game_state.creature_list = created;
            place_cell_payload(*row_address, *column_address, created);
        }
        index++;
    }
    return 1;
}
#endif

#undef ACTOR_SPAWN_OPTIONAL_EFFECT
#undef spawn_grid
/* ===== End inlined source: spawnact.c ===== */
/* ===== End inlined source: popactor.c ===== */
/* ===== Begin inlined source: burnfx.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Conditional actor-damage effect recovered from MAJIK.EXE. */

enum conditional_fire_rule {
    QMAJIK_FIRE_HIGH_TEMPERAMENT_INDEX = 135,
    QMAJIK_FIRE_LOW_TEMPERAMENT_INDEX = 136,
    QMAJIK_FIRE_KIND_VULNERABILITY_INDEX = 137,
    QMAJIK_FIRE_HIGH_TEMPERAMENT_MINIMUM = 6,
    QMAJIK_FIRE_LOW_TEMPERAMENT_MAXIMUM = 2,
    QMAJIK_FIRE_VULNERABLE_CREATURE_KIND = 11,
    QMAJIK_FIRE_RETREAT_HEALTH_DIVISOR = 3,
    QMAJIK_FIRE_DAMAGE_BASE = 5
};

#define QMAJIK_FIRE_HIGH_TEMPERAMENT_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | QMAJIK_FIRE_HIGH_TEMPERAMENT_INDEX)
#define QMAJIK_FIRE_LOW_TEMPERAMENT_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | QMAJIK_FIRE_LOW_TEMPERAMENT_INDEX)
#define QMAJIK_FIRE_KIND_VULNERABILITY_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | QMAJIK_FIRE_KIND_VULNERABILITY_INDEX)

static char stops_fighting_message[] = "it quits fighting you";
static char burning_message[] = "it burns like fire!";
static char pain_message[] = "it wails at the pain!";

/* Conditional fire damage: the three master effects select high
   temperaments, low temperaments, or the one vulnerable creature kind.
   The vulnerable kind drops its quarry and stops noticing below one third
   health. Whoever qualifies loses d(magnitude) plus the base damage and
   dies below zero. */
int apply_conditional_damage(qmajik_actor far *actor,
                             qmajik_effect_record far *effect)
{
    switch (effect->kind) {
    case QMAJIK_FIRE_HIGH_TEMPERAMENT_EFFECT:
        if (actor->temperament < QMAJIK_FIRE_HIGH_TEMPERAMENT_MINIMUM)
            return 0;
        break;
    case QMAJIK_FIRE_LOW_TEMPERAMENT_EFFECT:
        if (actor->temperament > QMAJIK_FIRE_LOW_TEMPERAMENT_MAXIMUM)
            return 0;
        break;
    case QMAJIK_FIRE_KIND_VULNERABILITY_EFFECT:
        if (actor->kind_index != QMAJIK_FIRE_VULNERABLE_CREATURE_KIND)
            return 0;
        if (actor->stats->hit_points <
            actor->stats->maximum_hit_points /
                QMAJIK_FIRE_RETREAT_HEALTH_DIVISOR) {
            write_message_line(stops_fighting_message);
            actor->quarry = 0;
            actor->modes |= QMAJIK_CREATURE_NEVER_NOTICES;
        }
        break;
    }

    actor->stats->hit_points -=
        random_below(effect->magnitude) + QMAJIK_FIRE_DAMAGE_BASE;
    if (shared_game_state.hero == actor)
        write_message_line(burning_message);
    else
        write_message_line(pain_message);
    if (actor->stats->hit_points < 0)
        destroy_actor(actor);
    return 0;
}

#undef QMAJIK_FIRE_KIND_VULNERABILITY_EFFECT
#undef QMAJIK_FIRE_LOW_TEMPERAMENT_EFFECT
#undef QMAJIK_FIRE_HIGH_TEMPERAMENT_EFFECT
/* ===== End inlined source: burnfx.c ===== */
#define actor_record blind_actor_record
#define shared_actor_state_record blind_shared_actor_state_record
/* ===== Begin inlined source: blind.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Blindness-status message helper recovered from MAJIK.EXE. */

static char player_can_see_message[] = "you can see again!";
static char actor_can_see_message[] = "the monster can see again";
static char player_not_blind_message[] = "you were not blind!";
static char actor_not_blind_message[] = "it was not blind!";

/* Clear the cannot-see bit (0x80 in the modes byte at +0x30): report
   the recovery -- or that the creature was never blind -- with wording
   picked by whether it is the hero. */
int clear_blindness_status(qmajik_actor far *actor)
{
    if ((actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
        if (shared_game_state.hero == actor)
            write_message_line(player_can_see_message);
        else
            write_message_line(actor_can_see_message);
        actor->modes &= QMAJIK_CLEAR_BYTE_BIT_7_MASK;
        return 1;
    }
    if (shared_game_state.hero == actor)
        write_message_line(player_not_blind_message);
    else
        write_message_line(actor_not_blind_message);
    return 0;
}
/* ===== End inlined source: blind.c ===== */
#undef shared_actor_state_record
#undef actor_record
/* ===== Begin inlined source: mixpot.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menus.h"
/* Two-potion mixing recovered from MAJIK.EXE. */

enum potion_mix_rule {
    POTION_MIX_TIME_MULTIPLIER = 3,
    POTION_MIX_LEVEL_DIVISOR = 3,
    POTION_MIX_EXPLOSION_FACES = 6,
    POTION_MIX_RESULT_ITEM_CLASS = 1,
    POTION_MIX_RESULT_KIND = 14,
    POTION_MIX_RESULT_LEVEL_BONUS = 1
};

extern unsigned char far menu_display_data;
#define potion_mix_blocked_message \
    (*(char far * far *) \
        (&menu_display_data + QMAJIK_MENU_ACTION_BLOCKED_POINTER_OFFSET))

static char two_potions_required[] = "you must have two potions!";
static char mixing_message[] = "you mix the potions together";
static char incantation_message[] =
    "you mutter several arcane incantations...";
static char incantation_words[] = "...XOTLY...ZORAMAFUS...DANEEN!";
static char rumbling_message[] = "you hear a rumbling sound...";
static char potion_explosion_message[] = "the potions explode!";

/* Mix the two potions the hero holds in his first two slots, charging
   triple time. When either potion's tag-0x41c potency reaches the
   mixer's level plus a third of it, they explode for d6 damage;
   otherwise both are put down and destroyed and a fresh potion
   (category 1, variant 0x0e) one level above the mixer lands in the
   first slot. */
int mix_carried_potions(qmajik_actor far *actor)
{
    qmajik_item far *first_potion;
    qmajik_item far *second_potion;
    qmajik_pool_record far *first_potency;
    qmajik_pool_record far *second_potency;

    if (shared_game_state.hero != actor)
        return 0;
    if ((actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(potion_mix_blocked_message);
        return 0;
    }

    first_potion = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
    second_potion = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
    if (first_potion == 0 || second_potion == 0 ||
        (first_potency = find_record_by_tag(
             first_potion->effects, QMAJIK_TAG_ITEM_SHATTER)) == 0 ||
        (second_potency = find_record_by_tag(
             second_potion->effects, QMAJIK_TAG_ITEM_SHATTER)) == 0) {
        write_message_line(two_potions_required);
        return 0;
    }

    write_message_line(mixing_message);
    write_message_line(incantation_message);
    write_message_line(incantation_words);
    play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
    actor->stored_moves +=
        pace_after_effects(actor) * POTION_MIX_TIME_MULTIPLIER;

    if (actor->level / POTION_MIX_LEVEL_DIVISOR + actor->level <=
            first_potency->magnitude ||
        actor->level / POTION_MIX_LEVEL_DIVISOR + actor->level <=
            second_potency->magnitude) {
        write_message_line(rumbling_message);
        play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
        write_message_line(potion_explosion_message);
        actor->stats->hit_points -= random_below(POTION_MIX_EXPLOSION_FACES);
        if (actor->stats->hit_points < 0) {
            destroy_actor(actor);
            return 0;
        }
    } else {
        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        place_on_map(actor->row, actor->column, first_potion);
        remove_actor_record(first_potion, QMAJIK_ANNOUNCED_REMOVAL_SOURCE);
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        place_on_map(actor->row, actor->column, second_potion);
        remove_actor_record(second_potion, QMAJIK_ANNOUNCED_REMOVAL_SOURCE);
        first_potion = manufacture_item(
            POTION_MIX_RESULT_ITEM_CLASS, POTION_MIX_RESULT_KIND,
            QMAJIK_RANDOM_CHOICE,
            actor->level + POTION_MIX_RESULT_LEVEL_BONUS,
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = first_potion;
    }
    return 1;
}

#undef potion_mix_blocked_message
/* ===== End inlined source: mixpot.c ===== */
/* ===== Begin inlined source: specialo.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Special map-object activation recovered from MAJIK.EXE. */

/* An eleven-byte item kind entry (catalog 7); only its address is
   compared here. */
struct special_kind_entry {
    char kind_fields[11];
};

typedef qmajik_item special_object;

typedef qmajik_effect_record generated_effect;

typedef qmajik_actor special_actor;

#define special_map ((qmajik_index_row far *)shared_game_state.grid)

typedef special_object far *special_object_pointer;
typedef special_object_pointer far *special_object_table;
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define special_object_lists \
    (*(special_object_table *)&floor_list_table)
/* Per-class kind-entry tables inside the item factory data; the
   catalog's class-table anchor 0x4_4C67 sits ten bytes past this
   reference. */
#define special_class_tables \
    ((struct special_kind_entry far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Two adjacent eleven-byte kind entries in the factory data
   (0x4_4A21 and 0x4_4A2C). */
#define first_special_kind \
    (*(struct special_kind_entry far *)(&item_definition_data + 16193U))
#define second_special_kind \
    (*(struct special_kind_entry far *)(&item_definition_data + 16204U))
#define special_message_buffer shared_message_buffer

static char insufficient_message[] = "Woweee!";
static char default_message[] = "Hmmmmm...";
static char disappearance_format[] = "the%s disappears!";

enum special_object_effect_index {
    SPECIAL_OBJECT_FIXED_EFFECT_INDEX = 156,
    SPECIAL_OBJECT_RANDOM_EFFECT_FIRST_INDEX = 104,
    SPECIAL_OBJECT_RANDOM_EFFECT_COUNT = 13,
    SPECIAL_OBJECT_FINAL_EFFECT_INDEX = 65
};

/* These encoded kinds are unsigned 16-bit values whose high bit selects
   the master-variant table.  Turbo C does not fold the equivalent enum-plus-
   mask expression without changing this function's instruction sequence. */
#define SPECIAL_OBJECT_FIXED_EFFECT_KIND 32924U
#define SPECIAL_OBJECT_RANDOM_EFFECT_FIRST_KIND 32872U
#define SPECIAL_OBJECT_FINAL_EFFECT_KIND 32833U

/* Fire the special object lying on the actor's square (one of two
   specific item kind entries, matched by address). Level five and up
   rolls d10: poison, cure, an attachment, or a master-table effect
   (kinds with the top bit set, catalog 7) burst on the square; any
   other roll makes the object vanish. The scratch record carries the
   object's level as its magnitude -- creator arguments run kind,
   strength, magnitude, tag, handler. */
int activate_special_object(special_actor far *actor)
{
    special_object far *object;
    generated_effect far *effect;
    register int selection;

    object = special_object_lists[
        special_map[actor->row][actor->column].floor_list];
    while (object != 0) {
        if (special_class_tables[object->item_class] + object->kind ==
                &first_special_kind ||
            special_class_tables[object->item_class] + object->kind ==
                &second_special_kind)
            break;
        object = object->next;
    }

    if (object == 0)
        return 0;
    if (object->level < 5) {
        write_message_line(insufficient_message);
        return 0;
    }

    selection = random_below(10);
    effect = (generated_effect far *)make_record(0, 0, object->level, 0, 0);
    switch (selection) {
    case 1:
        create_actor_attachment(actor, 50);
        break;
    case 2:
        apply_poison(actor, effect);
        break;
    case 3:
        cure_poison(actor, effect);
        break;
    case 4:
        effect->kind = SPECIAL_OBJECT_FIXED_EFFECT_KIND;
        goto place_effect;
    case 5:
    case 6:
        effect->kind = random_below(SPECIAL_OBJECT_RANDOM_EFFECT_COUNT) +
            SPECIAL_OBJECT_RANDOM_EFFECT_FIRST_KIND;
        goto place_effect;
    case 7:
        effect->kind = SPECIAL_OBJECT_FINAL_EFFECT_KIND;
place_effect:
        shared_game_state.screen_cells[actor->row][actor->column].flags |=
            QMAJIK_DISPLAY_CELL_MARKED;
        execute_cell_position_callbacks(actor->row, actor->column, effect);
        break;
    default:
        write_message_line(default_message);
        sprintf(special_message_buffer, disappearance_format,
                format_item_display_name(object));
        write_message_line(special_message_buffer);
        remove_actor_record(object, 1L);
        break;
    }
    free_record_chain(effect);
    return 0;
}
/* ===== End inlined source: specialo.c ===== */
/* ===== Begin inlined source: maptrgt.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Group-teleport map targeting recovered from MAJIK.EXE. */

#define target_shared shared_game_state
#define display_setup                                             \
    (*(qmajik_display_runtime far *)                               \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;

static char choose_target_message[] = "teleport group to where?";
static char invalid_target_message[] = "sorry...";

enum group_teleport_rule {
    QMAJIK_GROUP_TELEPORT_SCROLL_MODE = 4
};

/* The group-teleport action: when the hero carries its enabling effect,
   he picks a destination (rejected squares fall back to row/column zero),
   his related records are collected, his old square is erased and
   repainted, and the collected records are merged back in at the
   target; the view rescrolls if he left it. */
int teleport_group_action(qmajik_actor far *actor)
{
    int row;
    int column;
    int glyph;
    int far *row_address;
    int far *column_address;
    register int hero_row;
    register int hero_column;

    column = row = 0;
    if (find_record_by_kind(target_shared.hero->effects,
                            QMAJIK_EFFECT_GROUP_TELEPORT) != 0) {
        write_message_line(choose_target_message);
        row_address = &row;
        column_address = &column;
        *row_address = target_shared.hero->row;
        *column_address = target_shared.hero->column;
        pick_map_target(target_shared.hero,
                        row_address, column_address);
        row = *row_address;
        column = *column_address;
        if (cell_accepts_object(row, column) == 0) {
            row = 0;
            column = 0;
            write_message_line(invalid_target_message);
        }
    }
    else {
        row = 0;
        column = 0;
    }

    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    collect_party(target_shared.hero);
    hero_row = target_shared.hero->row;
    hero_column = target_shared.hero->column;
    detach_party_for_transit();
    glyph = map_cell_glyph(hero_row, hero_column);
    target_shared.screen_cells[hero_row][hero_column].glyph = glyph;
    target_shared.screen_cells[hero_row][hero_column].flags |=
        QMAJIK_TERRAIN_CHANGED;
    if (position_is_in_view(hero_row, hero_column) != 0) {
        moveto(
            (hero_row - target_shared.view_top + 1) *
                display_setup.cell_width,
            (hero_column - target_shared.view_left + 1) *
                display_setup.cell_height);
        putimage(
            (hero_row - target_shared.view_top + 1) *
                display_setup.cell_width,
            (hero_column - target_shared.view_left + 1) *
                display_setup.cell_height,
            target_shared.view_wipe_image, 0);
        target_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(0, target_shared.glyph_echo.bytes);
    }
    replant_party(row, column);
    if (record_is_in_view(target_shared.hero) == 0) {
        adjust_scrolling_view(target_shared.hero->row,
                              target_shared.hero->column,
                              0, QMAJIK_GROUP_TELEPORT_SCROLL_MODE,
                              target_shared.hero->glyph);
    }
    refresh_actor_view_edges(target_shared.hero);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
/* ===== End inlined source: maptrgt.c ===== */
/* ===== End inlined source: popitem.c ===== */
/* ===== End inlined source: faritem.c ===== */
