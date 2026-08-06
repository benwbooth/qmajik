#define QMAJIK_TURBO_CALL_HEADER "cmbcall.h"
#include "qconst.h"
/* Original combat, collision, and map-cell translation unit. */

/*
 * Umbrella for the fightall fragments: each fragment also builds alone,
 * so struct tags and helper names that repeat across fragments are
 * remapped with #define/#undef pairs around every #include to keep this
 * translation unit collision-free.  Aliases like destroy_impacted_source
 * or calculate_impact_mitigation bind a fragment's extern helper to the
 * function that fills that role inside this unit.
 */

extern char impact_ears_suffix[];
extern char impact_eyes_suffix[];
extern char impact_nose_suffix[];
extern char impact_mouth_suffix[];
extern char impact_orifices_suffix[];

char far *impact_orifice_suffixes[QMAJIK_IMPACT_ORIFICE_COUNT] = {
    impact_ears_suffix,
    impact_eyes_suffix,
    impact_nose_suffix,
    impact_mouth_suffix,
    impact_orifices_suffix
};

#define actor_record removal_actor_record
#define effect_record removal_effect_record
#define shared_actor_state_record removal_shared_actor_state_record
#define start_actor_message removal_start_actor_message
#define append_actor_message removal_append_actor_message
#define actor_name removal_actor_name
/* ===== Begin inlined source: actorout.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Record destruction, its message, and name-slot cleanup recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
/* Far-pointer table at item_definition_data+16944 (flat 0x44D10): each slot addresses a
   forty-byte player-given-name block, indexed by a name effect's magnitude. */
#define effect_action_table \
    ((void far * far *) \
        (&item_definition_data + QMAJIK_ITEM_NAME_SLOT_TABLE_OFFSET))

char actor_removal_prefix[] = "The";
char actor_removal_suffix[] = " is destroyed";
extern char far shared_message_buffer[];
#define actor_removal_message shared_message_buffer

/* Destroy a record and everything chained behind it: detach it from its
   square when it stands on one, announce "The <name> is destroyed" when
   asked to and the hero has line of sight, blank the forty-byte name slot
   of every chained record that carries a name-slot effect, and hand
   the whole chain back to the pool.  A freed record (+0x10 flags == 0x80)
   is left alone. */
void far *remove_actor_record(qmajik_item far *actor,
                              void far *announce_source)
{
    qmajik_item far *cursor;
    qmajik_pool_record far *effect;

    if (actor->flags == QMAJIK_RECORD_FREED)
        return 0;

    if (actor->row != 0 && actor->column != 0)
        detach_object_chain(actor);

    if (announce_source != 0 &&
        can_see_coordinate(shared_game_state.hero,
                      actor->row, actor->column) != 0) {
        strcpy(actor_removal_message,
                            actor_removal_prefix);
        strcat(actor_removal_message, format_item_display_name(actor));
        strcat(actor_removal_message,
                             actor_removal_suffix);
        write_message_line(actor_removal_message);
    }

    cursor = actor;
    while (cursor != 0) {
        if ((effect = find_record_by_kind(
                 cursor->effects, QMAJIK_EFFECT_NAME_SLOT)) != 0)
            clear_bytes(effect_action_table[effect->magnitude],
                        QMAJIK_ITEM_NAME_BYTES);
        cursor = cursor->next;
    }
    release_item_chain(actor);
    return 0;
}
/* ===== End inlined source: actorout.c ===== */
#undef shared_actor_state
#undef actor_name
#undef append_actor_message
#undef start_actor_message
#undef shared_actor_state_record
#undef effect_record
#undef actor_record

#define impact_source visible_impact_source
#define destroy_impacted_source remove_actor_record
/* ===== Begin inlined source: hitflash.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Impact damage with a glyph flash on the struck square recovered from MAJIK.EXE. */

/*
 * Partial item-family view of the struck thing: quality at +0x0a, the
 * square it lies on at +0x0d/+0x0e, flags word at +0x10 (0x80 = freed).
 */
typedef qmajik_item impact_source;

/* Contextual name for the canonical striking effect. */
typedef qmajik_effect_record impact_effect;

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The draw-through glyph byte, the
 * wipe image, the view corner and the hero pointer are read here.
 */


extern unsigned char video_class;
/* video_class is the video-class byte at flat 0x522B1; the words 26 and
   50 bytes past it are the square's pixel steps across (0x522CB) and down
   (0x522E3) -- catalog section 12. */
#define impact_step_across \
    (*(unsigned int far *)(&video_class + 26U))
#define impact_step_down \
    (*(unsigned int far *)(&video_class + 50U))

static char restored_character[] = "~";

/* An impact reaches a lying thing: a third of the force plus one may come
   off its quality, and when the square is on view with the hero holding
   line of sight, the square's glyph is flashed (wipe image, true glyph,
   spin, wipe image, tilde).  At quality zero the thing is destroyed
   (record destruction in this unit); quality's unsigned byte wraps past
   zero rather than going negative (as recovered).  Answers 0 only while
   the thing still stands. */
int apply_visible_impact(impact_source far *source,
                         impact_effect far *effect)
{
    register int delay;
    int damage;
    int character;

    if (source->flags != QMAJIK_RECORD_FREED && effect->flags != QMAJIK_RECORD_FREED) {
        damage = effect->magnitude / 3 + 1;
        if (random_below(10) < 4 &&
            position_is_in_view(source->row, source->column) != 0) {
            play_sound_effect(QMAJIK_SOUND_HISS_CONTINUOUS);
            if (can_see_coordinate(shared_game_state.hero,
                                        source->row, source->column) != 0) {
                /* rows step across the screen, columns step down */
                putimage(
                    (source->row - shared_game_state.view_top + 1) *
                        impact_step_across,
                    (source->column - shared_game_state.view_left + 1) *
                        impact_step_down,
                    shared_game_state.view_wipe_image, 0);
                moveto(
                    (source->row - shared_game_state.view_top + 1) *
                        impact_step_across,
                    (source->column - shared_game_state.view_left + 1) *
                        impact_step_down);
                character = map_cell_glyph(source->row,
                                                  source->column);
                shared_game_state.glyph_echo.bytes[0] =
                    (unsigned char)character;
                draw_game_text(
                    0, shared_game_state.glyph_echo.bytes);
                /* raw spin: the flash's duration */
                for (delay = 0; delay <= 5000; delay++)
                    ;
                putimage(
                    (source->row - shared_game_state.view_top + 1) *
                        impact_step_across,
                    (source->column - shared_game_state.view_left + 1) *
                        impact_step_down,
                    shared_game_state.view_wipe_image, 0);
                moveto(
                    (source->row - shared_game_state.view_top + 1) *
                        impact_step_across,
                    (source->column - shared_game_state.view_left + 1) *
                        impact_step_down);
                draw_game_text(0, restored_character);
                for (delay = 0; delay <= 10000; delay++)
                    ;
            }
        }
        if (random_below(10) < 4)
            source->quality -= (unsigned char)damage;
        if (source->quality > 0)
            goto still_active;
        destroy_impacted_source(source, effect);
    }
    return 1;

still_active:
    return 0;
}
/* ===== End inlined source: hitflash.c ===== */
#undef destroy_impacted_source
#undef impact_source
#define handle_negative_source_value remove_actor_record
/* ===== Begin inlined source: effhalve.c ===== */
#include "qapi.h"
#include "items.h"
/* Effect halving with quality spill-over recovered from MAJIK.EXE. */

enum qmajik_effect_halving_rule {
    QMAJIK_SPENT_EFFECT_MAXIMUM = 2,
    QMAJIK_QUALITY_DAMAGE_ROLL_FACES = 10,
    QMAJIK_QUALITY_DAMAGE_ROLL_LIMIT = 4
};


/* Halve an effect on an item-family bearer; spent (half <= 2) it is
   detached and freed.  Otherwise the bearer's quality sometimes absorbs
   the half -- the follow-up (record destruction in this unit) would then
   finish a ruined bearer, though quality's unsigned type keeps that guard
   from ever firing (as recovered).  Answers 1 when either record is gone. */
int halve_target_record(qmajik_item far *source,
                        qmajik_effect_record far *target)
{
    int half;

    if (source->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (target->flags == QMAJIK_RECORD_FREED)
        return 1;

    half = target->magnitude / 2;
    if (half <= QMAJIK_SPENT_EFFECT_MAXIMUM) {
        detach_and_free_object_run(source, target);
        return 1;
    }

    target->magnitude = half;
    if (random_below(QMAJIK_QUALITY_DAMAGE_ROLL_FACES) <
        QMAJIK_QUALITY_DAMAGE_ROLL_LIMIT)
        source->quality -= (char)half;
    if (source->quality < 0) {
        handle_negative_source_value(source, target);
        return 1;
    }
    return 0;
}
/* ===== End inlined source: effhalve.c ===== */
#undef handle_negative_source_value

#define actor_record damage_actor_record
#define shared_actor_state_record damage_shared_actor_state_record
/* ===== Begin inlined source: actordmg.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Burning-damage effect tick recovered from MAJIK.EXE. */


char actor_damage_message[] = "you are on fire";
char actor_resource_message[] = "you are burned";

/* One tick of burning ("you are on fire"): on a coin flip the effect's
   magnitude, less the victim's kind-9 fire-resistance total (tripled for
   anything that is not the hero, capped at 90%), may come out of the
   victim's hit points.  Answers 1 when the bearer was already gone, the
   effect freed, or the victim dies of it. */
int apply_probabilistic_actor_damage(qmajik_actor far *actor,
                                     qmajik_pool_record far *effect)
{
    register int amount;
    register int resistance;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (effect->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(2) - 1) {
        amount = effect->magnitude;
        play_sound_effect(QMAJIK_SOUND_HISS_CONTINUOUS);
        if (shared_game_state.hero == actor && random_below(10) < 4)
            write_message_line(actor_damage_message);

        /* kind 9: the fire-resistance effect total */
        resistance = count_effect_amount(actor, 9);
        if (shared_game_state.hero != actor)
            resistance *= 3;
        resistance = resistance > 90 ? 90 : resistance;
        amount -= amount * resistance / 100;
        amount = amount < 0 ? 0 : amount;

        if (random_below(10) < 6) {
            actor->stats->hit_points -= amount;
            if (shared_game_state.hero == actor)
                write_message_line(actor_resource_message);
        }
        if (actor->stats->hit_points < 0) {
            destroy_actor(actor);
            return 1;
        }
    }
    return 0;
}
/* ===== End inlined source: actordmg.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_record

#define actor_record drain_actor_record
#define actor_resource drain_actor_resource
#define shared_actor_state_record drain_shared_actor_state_record
/* ===== Begin inlined source: actdrain.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Cold-drain effect tick recovered from MAJIK.EXE. */


char drain_start_message[] = "you are frostbitten!";
char drain_continue_message[] = "you are freezing";

/* One tick of the cold drain: on a random_below(10) >= 6 roll the effect
   loses a quarter of its magnitude plus one; spent (<= 2) it is removed,
   otherwise the remainder comes out of the victim's hit points after the
   cold-resistance total (tripled for anything that is not the hero,
   capped at 90%).  Answers 1 when the bearer was already gone or dies. */
int apply_actor_resource_drain(qmajik_actor far *actor,
                               qmajik_pool_record far *effect)
{
    register int amount;
    register int resistance;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (effect->flags != QMAJIK_RECORD_FREED && random_below(10) >= 6) {
        if (shared_game_state.hero == actor)
            write_message_line(drain_start_message);

        amount = effect->magnitude - effect->magnitude / 4 - 1;
        if (amount <= 2) {
            detach_and_free_effect(actor, effect);
        } else {
            effect->magnitude = amount;
            if (shared_game_state.hero == actor &&
                random_below(10) < 4)
                write_message_line(drain_continue_message);

            resistance = count_effect_amount(
                actor, QMAJIK_EFFECT_COLD_RESISTANCE);
            if (shared_game_state.hero != actor)
                resistance *= 3;
            resistance = resistance > 90 ? 90 : resistance;
            amount -= amount * resistance / 100;
            amount = amount < 0 ? 0 : amount;
            actor->stats->hit_points -= amount;
            if (actor->stats->hit_points < 0) {
                destroy_actor(actor);
                return 1;
            }
        }
    }
    return 0;
}
/* ===== End inlined source: actdrain.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_resource
#undef actor_record

#define actor_record smoke_actor_record
#define effect_record smoke_effect_record
#define shared_actor_state_record smoke_shared_actor_state_record
/* ===== Begin inlined source: smoke.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "cmbdata.h"
/* Smoke-exposure tick recovered from MAJIK.EXE. */

#define message_buffer shared_message_buffer

static char player_smoke_message[] = "the smoke makes you cough";
char combat_actor_prefix[] = "the ";
static char actor_smoke_suffix[] = " is enveloped in smoke";

/* One tick inside smoke: usually a quarter of the effect's magnitude
   comes off the victim's hit points; the hero coughs aloud, and a monster
   the hero can see (find_visible_actor tests the line of sight) is named
   "enveloped in smoke".  Answers 1 when the bearer was already gone, the
   effect freed, or the victim dies of it. */
int update_actor_smoke_damage(qmajik_actor far *actor,
                              qmajik_pool_record far *effect)
{
    register int damage;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (effect->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(QMAJIK_SMOKE_DAMAGE_ROLL_FACES) -
            QMAJIK_RANDOM_RESULT_BASE == 0)
        goto survived;

    damage = effect->magnitude;
    play_sound_effect(QMAJIK_SOUND_PULSES_THREE);
    if (shared_game_state.hero == actor) {
        if (random_below(QMAJIK_SMOKE_MESSAGE_ROLL_FACES) <
            QMAJIK_SMOKE_MESSAGE_ROLL_UNDER)
            write_message_line(player_smoke_message);
    } else if (random_below(QMAJIK_SMOKE_MESSAGE_ROLL_FACES) <
                   QMAJIK_SMOKE_MESSAGE_ROLL_UNDER &&
               find_visible_actor(shared_game_state.hero->row,
                                   shared_game_state.hero->column,
                                   actor->row, actor->column) != 0) {
        strcpy(message_buffer, combat_actor_prefix);
        strcat(message_buffer, describe_related_owner(actor));
        strcat(message_buffer, actor_smoke_suffix);
        write_message_line(message_buffer);
    }

    damage = damage < 0 ? 0 : damage / QMAJIK_SMOKE_DAMAGE_DIVISOR;
    actor->stats->hit_points -= damage;
    if (actor->stats->hit_points >= 0)
        goto survived;
    destroy_actor(actor);
    return 1;

survived:
    return 0;
}
/* ===== End inlined source: smoke.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef effect_record
#undef actor_record

/* ===== Begin inlined source: interact.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "cmbdata.h"
/* Melee swing at a creature's quarry recovered from MAJIK.EXE. */

enum interaction_rule {
    INTERACTION_CONFUSION_DIRECTION_ROLL = 9,
    INTERACTION_MOVE_COST_BONUS = 1
};

/* Bare record-header view; only the chain is walked (find-by-kind). */
struct interaction_record {
    struct interaction_record far *next;
};

/* Partial creature-record view (49 bytes; recomp/NAMING.md). */
typedef qmajik_actor interaction_actor;

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the hero pointer at +0x143
 * is read here.
 */


extern char far shared_message_buffer[];
#define interaction_message_buffer shared_message_buffer
char interaction_first_suffix[] = " takes a swing at";
char interaction_current_suffix[] = " you!";
char interaction_other_prefix[] = " the ";
char interaction_second_suffix[] = " hits";

/* One melee swing at the creature's quarry.  A creature carrying a
   confusion effect staggers one random noncentral step instead.  Otherwise:
   announce the swing when the hero can see it, strip the quarry's running
   effect, resolve
   the to-hit (resolve_actor_attack), on a hit announce and apply the
   melee damage, and charge the swing's turn cost -- the attacker's pace
   over its link tier, plus one -- to its stored moves.  Answers 1 when a
   swing happened, 0 with no quarry, or the stagger step's own answer. */
int process_target_interaction(interaction_actor far *actor,
                               struct interaction_record far *record)
{
    interaction_actor far *quarry;
    register int direction_or_speed_tier;

    if (find_record_by_kind(actor->effects,
                            QMAJIK_EFFECT_CONFUSION) != 0) {
        do {
        } while ((direction_or_speed_tier =
                      random_below(INTERACTION_CONFUSION_DIRECTION_ROLL)) ==
                 QMAJIK_DIRECTION_CENTER);
        direction_or_speed_tier =
            object_attempt_step(actor, direction_or_speed_tier);
        return direction_or_speed_tier;
    }

    quarry = actor->quarry;
    if (quarry == 0)
        return 0;

    if (find_visible_actor(
            shared_game_state.hero->row,
            shared_game_state.hero->column,
            actor->row, actor->column) != 0) {
        strcpy(interaction_message_buffer,
                                  combat_actor_prefix);
        strcat(interaction_message_buffer,
                                   describe_related_owner(actor));
        strcat(interaction_message_buffer,
                                   interaction_first_suffix);
        if (actor->quarry == shared_game_state.hero) {
            strcat(interaction_message_buffer,
                                       interaction_current_suffix);
        } else {
            strcat(interaction_message_buffer,
                                       interaction_other_prefix);
            strcat(interaction_message_buffer,
                                       describe_related_owner(quarry));
        }
        write_message_line(interaction_message_buffer);
    }

    if ((record = find_record_by_kind(
             quarry->effects, QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(quarry, record);

    if (resolve_actor_attack(actor, quarry) != 0) {
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
        if (find_visible_actor(
                shared_game_state.hero->row,
                shared_game_state.hero->column,
                actor->row, actor->column) != 0) {
            strcpy(interaction_message_buffer,
                                      combat_actor_prefix);
            strcat(interaction_message_buffer,
                                       describe_related_owner(actor));
            strcat(interaction_message_buffer,
                                       interaction_second_suffix);
            if (actor->quarry == shared_game_state.hero) {
                strcat(interaction_message_buffer,
                                           interaction_current_suffix);
            } else {
                strcat(interaction_message_buffer,
                                           interaction_other_prefix);
                strcat(interaction_message_buffer,
                                           describe_related_owner(quarry));
            }
            write_message_line(interaction_message_buffer);
        }
        melee_apply_hit_damage(actor, quarry);
    }

    /* Preserve the recovered register reuse for the turn-cost divisor. */
    direction_or_speed_tier = attack_speed_tier(actor);
    actor->stored_moves +=
        pace_after_effects(actor) / direction_or_speed_tier +
        INTERACTION_MOVE_COST_BONUS;
    return 1;
}
/* ===== End inlined source: interact.c ===== */

/* ===== Begin inlined source: weapon.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "cmbdata.h"
/* Acid-exposure tick with pack corrosion recovered from MAJIK.EXE. */

#define weapon_message_buffer shared_message_buffer

static char focus_hit_message[] = "the acid burns you";
static char focus_glance_message[] = "you are surrounded by acid";
static char item_damage_prefix[] = "the";
static char item_damage_suffix[] = " in your pack corrodes!";
static char broken_item_reason[] = "crumbled";
static char remote_hit_suffix[] = " is burned by acid";

/* One tick in acid: half the effect's magnitude, less the victim's
   acid-resistance total (tripled for anything that is not the
   hero, capped at 90%), comes off the hit points.  A splashed hero may
   also have pack items corrode -- each loses a point of quality, crumbling
   away at zero -- while a monster the hero can see is named "burned by
   acid".  Answers 1 when the bearer was already gone, the effect freed,
   or the victim dies of it. */
int resolve_weapon_impact(qmajik_actor far *actor,
                          qmajik_pool_record far *effect)
{
    qmajik_item far *item;
    register int damage;
    register int resistance;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (effect->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(4) - 1 == 0)
        return 0;

    damage = effect->magnitude;
    if (shared_game_state.hero == actor) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        if (random_below(10) < 6)
            write_message_line(focus_hit_message);
        else
            write_message_line(focus_glance_message);

        if (random_below(100) < effect->magnitude) {
            item = actor->inventory;
            while (item != 0) {
                if (random_below(100) < 34) {
                    item->quality = item->quality - 1;
                    strcpy(weapon_message_buffer,
                                     item_damage_prefix);
                    strcat(weapon_message_buffer,
                                       format_item_display_name(item));
                    strcat(weapon_message_buffer,
                                       item_damage_suffix);
                    write_message_line(weapon_message_buffer);
                    if (item->quality <= 0) {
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
        if (find_visible_actor(shared_game_state.hero->row,
                               shared_game_state.hero->column,
                               actor->row, actor->column) != 0) {
            strcpy(weapon_message_buffer, combat_actor_prefix);
            strcat(weapon_message_buffer,
                               describe_related_owner(actor));
            strcat(weapon_message_buffer,
                               remote_hit_suffix);
            write_message_line(weapon_message_buffer);
        }
    }

    resistance = count_effect_amount(
        actor, QMAJIK_EFFECT_ACID_RESISTANCE);
    if (shared_game_state.hero != actor)
        resistance *= 3;
    resistance = resistance > 90 ? 90 : resistance;
    damage -= damage * resistance / 100;
    damage = damage < 0 ? 0 : damage / 2;
    actor->stats->hit_points -= damage;
    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }
    return 0;
}
/* ===== End inlined source: weapon.c ===== */

/* ===== Begin inlined source: gas.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "cmbdata.h"
/* Noxious-gas exposure tick recovered from MAJIK.EXE. */

#define message_buffer shared_message_buffer

char player_choke_message[] = "the stink makes you choke";
char player_fumes_message[] = "you are surrounded by noxious fumes";
char actor_choke_suffix[] = " is gasping and choking";

/* One tick inside noxious gas: usually a third of the effect's magnitude
   comes off the victim's hit points; the hero chokes aloud, and a monster
   the hero can see (find_visible_actor tests the line of sight) is named
   "gasping and choking".  Answers 1 when the bearer was already gone, the
   effect freed, or the victim dies of it. */
int apply_noxious_gas(qmajik_actor far *actor,
                      qmajik_pool_record far *effect)
{
    register int damage;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        goto return_one;
    if (effect->flags == QMAJIK_RECORD_FREED)
        goto return_one;
    if (!(random_below(4) - 1))
        goto return_zero;

    damage = effect->magnitude;
    if (shared_game_state.hero == actor) {
        play_sound_effect(QMAJIK_SOUND_NOISE_LONG);
        if (random_below(10) < 6)
            write_message_line(player_choke_message);
        else
            write_message_line(player_fumes_message);
    } else if (random_below(10) < 6 &&
               find_visible_actor(
                   shared_game_state.hero->row,
                   shared_game_state.hero->column,
                   actor->row, actor->column) != 0L) {
        strcpy(message_buffer, combat_actor_prefix);
        strcat(message_buffer, describe_related_owner(actor));
        strcat(message_buffer, actor_choke_suffix);
        write_message_line(message_buffer);
    } else
        goto apply_damage;
    play_sound_effect(QMAJIK_SOUND_PULSES_THREE);

apply_damage:
    damage = damage < 0 ? 0 : damage / 3;
    actor->stats->hit_points -= damage;
    if (actor->stats->hit_points >= 0)
        goto return_zero;
    destroy_actor(actor);

return_one:
    return 1;
return_zero:
    return 0;
}
/* ===== End inlined source: gas.c ===== */

#define actor_record ranged_actor_record
#define effect_is_resisted apply_visible_impact
/* ===== Begin inlined source: rangefx.c ===== */
#include "qapi.h"
#include "items.h"
/* Enchantment-window ranged effect recovered from MAJIK.EXE. */

enum range_effect_rule {
    RANGE_EFFECT_ENCHANTMENT_MINIMUM = 30,
    RANGE_EFFECT_ENCHANTMENT_MAXIMUM = 36,
    RANGE_EFFECT_MASTER_KIND_SIGNED = -32750,
    RANGE_EFFECT_SECONDARY_HANDLER = 104,
    RANGE_EFFECT_EVENT_PERIOD = 10,
    RANGE_EFFECT_EVENT_DELAY = 1,
    RANGE_EFFECT_EVENT_CALLBACK = 110
};


/* If the target's enchantment is in the accepted window and resistance
   fails, attach two copies of master effect 18 carrying the source force.
   The second handles arrival and continues the record run, then an event
   is queued for it. Answers one only when either record was already freed. */
int apply_range_gated_effect(qmajik_item far *target_item,
                             qmajik_pool_record far *source)
{
    qmajik_pool_record far *record;
    register int resisted;

    if (target_item->flags == QMAJIK_RECORD_FREED ||
        source->flags == QMAJIK_RECORD_FREED)
        return 1;

    if ((record = find_record_by_kind(
             target_item->effects, QMAJIK_EFFECT_ENCHANTMENT)) != 0 &&
        record->magnitude >= RANGE_EFFECT_ENCHANTMENT_MINIMUM &&
        record->magnitude <= RANGE_EFFECT_ENCHANTMENT_MAXIMUM) {
        resisted = effect_is_resisted(target_item, source);
        if (resisted != 1) {
            /* The signed value preserves the word representation of
               QMAJIK_MASTER_VARIANT_MARK | master-effect index 18. */
            record = attach_item_effect(target_item,
                                         RANGE_EFFECT_MASTER_KIND_SIGNED, 0,
                                         source->magnitude, 0, 0);
            record = attach_item_effect(target_item,
                                         RANGE_EFFECT_MASTER_KIND_SIGNED, 0,
                                         source->magnitude, QMAJIK_TAG_ARRIVAL,
                                         RANGE_EFFECT_SECONDARY_HANDLER);
            record->flags = QMAJIK_RECORD_RUN_CONTINUES;
            create_event_record(RANGE_EFFECT_EVENT_PERIOD, (void far *)0,
                                target_item, record, RANGE_EFFECT_EVENT_DELAY,
                                RANGE_EFFECT_EVENT_CALLBACK, 0);
        }
    }
    return 0;
}
/* ===== End inlined source: rangefx.c ===== */
#undef effect_is_resisted
#undef actor_record

/* ===== Begin inlined source: itemaura.c ===== */
#include "qapi.h"
#include "items.h"
/* Scheduled item-effect attachment recovered from MAJIK.EXE. */

/*
 * Partial item-family view of a pool record (recomp/NAMING.md).  Only the
 * flags word at +0x10 is read here; 0x80 there marks a freed record.
 */
typedef qmajik_item scheduled_item;

/* Contextual name for the canonical triggering effect. */
typedef qmajik_effect_record item_effect_source;


/* Unless the item is already freed, attach master-variant effect 20 carrying
   the source magnitude and queue its event. Answers one only for a freed
   item. */
int attach_scheduled_item_effect(scheduled_item far *item,
                                 item_effect_source far *source)
{
    void far *attached_effect;

    if (item->flags == QMAJIK_RECORD_FREED)
        return 1;
    /* attach_item_effect(holder, kind, strength, magnitude, tag, handler) */
    attached_effect = attach_item_effect(
        item,
        QMAJIK_MASTER_VARIANT_MARK | QMAJIK_ITEM_TRIGGER_EFFECT_INDEX,
        0, source->magnitude, 0, 0);
    create_event_record(QMAJIK_ITEM_TRIGGER_EVENT_KIND, (void far *)0,
                        item, attached_effect,
                        QMAJIK_ITEM_TRIGGER_EVENT_DELAY,
                        QMAJIK_ITEM_TRIGGER_EVENT_HANDLER, 0);
    return 0;
}
/* ===== End inlined source: itemaura.c ===== */

#define allocated_words combat_allocated_words
#define guarded_record combat_guarded_record
#define positioned_record combat_positioned_record
#define target_detail combat_target_detail
#define targeted_record combat_targeted_record
#define value_record combat_value_record
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_COMBAT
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
#undef QMAJIK_SEGMENT
#undef value_record
#undef targeted_record
#undef target_detail
#undef positioned_record
#undef guarded_record
#undef allocated_words

/* ===== Begin inlined source: effhalf.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Halve effect magnitudes and clean holders for expired effects. */

/* Contextual name for the canonical effect being halved. */
typedef qmajik_effect_record halved_effect;

/*
 * Partial item-family view of the effect's bearer; the flags word at
 * +0x10 (0x80 = freed) is all that is read.
 */
typedef qmajik_item halved_item;

/*
 * Partial creature-record view of the effect's bearer; the state flags
 * at +0x2d (0x80 = no longer there) are all that is read.
 */
typedef qmajik_actor halved_creature;

/*
 * A holder record on the list at 0x406A1: the pair of words at +0x0e/+0x10
 * reads as one far pointer to the record it holds (the reclaim sweeps'
 * held_by +0x0e; recomp/NAMING-catalog.md section 2).
 */
typedef qmajik_holder_record holder_record;

/* 0x406A1: the holders / event-queue list head (GAME_DATA+0x131). */
#define link_head \
    (*(holder_record far * far *) \
      (QMAJIK_GAME_DATA_BASE + QMAJIK_EVENT_QUEUE_HEAD_OFFSET))

/* Halve an effect on an item-family bearer; fallen under two, the run is
   detached and freed.  Answers 1 when the effect is spent or either
   record was already freed. */
int decay_item_effect_magnitude(halved_item far *owner,
                                halved_effect far *node)
{
    if (owner->flags == QMAJIK_RECORD_FREED || node->flags == QMAJIK_RECORD_FREED)
        return 1;
    node->magnitude = node->magnitude / QMAJIK_EFFECT_DECAY_DIVISOR;
    if (node->magnitude < QMAJIK_ITEM_EFFECT_MINIMUM_MAGNITUDE) {
        detach_and_free_object_run(owner, node);
        return 1;
    }
    return 0;
}

/* Halve an effect on a creature; fallen under five, it is removed from the
   creature's chain and every holder record still pointing at it is
   unlinked from the holders list at 0x406A1 (so nothing dangles at the
   reclaimed effect).  Answers 1 when the effect is spent or gone. */
int decay_creature_effect_magnitude(halved_creature far *owner,
                                    halved_effect far *node)
{
    holder_record far *related;

    if ((owner->state_flags & QMAJIK_CREATURE_GONE) != 0 || node->flags == QMAJIK_RECORD_FREED)
        return 1;
    node->magnitude = node->magnitude / QMAJIK_EFFECT_DECAY_DIVISOR;
    if (node->magnitude < QMAJIK_CREATURE_EFFECT_MINIMUM_MAGNITUDE) {
        detach_and_free_effect(owner, node);
        goto find_related;
unlink_related:
        recycle_event(&link_head, related);
find_related:
        /* Exact-ABI exception: the original call pushes only node even though
           take_holder_of_record reads a second far pointer.  Supplying the
           apparently missing list-head argument changes the executable. */
        related = take_holder_of_record(node);
        if (related != 0)
            goto unlink_related;
        return 1;
    }
    return 0;
}
/* ===== End inlined source: effhalf.c ===== */
/* ===== Begin inlined source: decay.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Positioned field-record decay tick recovered from MAJIK.EXE. */

/*
 * Partial pool-record view: the decaying field record itself, and (via
 * find-by-kind) its position child, whose magnitude packs the
 * square as row<<8|column.
 */
typedef qmajik_effect_record decaying_record;

/* One screen cell: glyph plus change/seen flag bits. */
/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the screen grid pointer at
 * +0x13b is read here.
 */


/* "rda": a leftover debug marker shown if the position child is missing. */
static char missing_position_message[] = "rda";

/* One decay tick for a positioned field record: on most rolls it loses a
   third of its magnitude; fallen under five, it is unlinked from its
   square, recycled, and the square's screen cell marked changed.  Answers
   1 when the record is gone (or was already freed / mispositioned). */
int decay_position_record(decaying_record far *record)
{
    decaying_record far *position;
    int row;
    int column;

    if (record->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(20) >= 3) {
        record->magnitude = record->magnitude - record->magnitude / 3;
        if ((position = find_record_by_kind(
                 record, QMAJIK_EFFECT_FIELD_POSITION)) == 0) {
            write_message_line(missing_position_message);
            return 1;
        }
        row = position->magnitude >> 8;
        column = position->magnitude & QMAJIK_LOW_BYTE_MASK;
        if (record->magnitude < 5) {
            unlink_cell_link(record, row, column);
            free_record_chain(record);
            shared_game_state.screen_cells[row][column].flags |=
                QMAJIK_DISPLAY_CELL_CHANGED;
            return 1;
        }
    }
    return 0;
}
/* ===== End inlined source: decay.c ===== */
/* ===== Begin inlined source: drift.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Drifting field-record decay and wander recovered from MAJIK.EXE. */

/* Contextual names for the canonical field and position effects. */
typedef qmajik_effect_record drift_record;

/* Its position child; the magnitude packs row<<8|column. */
typedef qmajik_effect_record drift_position;

/* One screen cell: glyph plus change/seen flag bits. */
/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The grid pointer at +0x108 and the
 * screen grid pointer at +0x13b are read here.
 */

/* "dcl"/"dcl2": leftover debug markers for a missing position child. */
static char drift_missing_position[] = "dcl";
static char drift_missing_new_position[] = "dcl2";

extern unsigned char movement_and_startup_data;
/* The per-direction step tables (0x40580/0x40594), the same pair gameutil.c
   reaches as direction_columns/direction_rows. */
#define drift_column_delta ((int far *)(&movement_and_startup_data - 20))
#define drift_row_delta ((int far *)(&movement_and_startup_data))

/* One tick of a drifting field (gas cloud style): on most rolls it loses a
   third of its magnitude plus one -- under two it is unlinked, recycled and
   its square marked changed -- and it usually also drifts one step in a
   random direction (numpad die, 5 = stay), refused off-map squares and
   terrain kinds 3 and 8, repacking its position child when it moves.
   Answers 1 when the record is gone. */
int update_decaying_record(drift_record far *record)
{
    drift_position far *position;
    int new_row;
    int new_column;
    int direction;
    int terrain_kind;
    register int row;
    register int column;

    if (record->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(20) >= 2) {
        record->magnitude = record->magnitude - record->magnitude / 3 - 1;
        if ((position = find_record_by_kind(
                 record, QMAJIK_EFFECT_FIELD_POSITION)) == 0) {
            write_message_line(drift_missing_position);
            return 1;
        }

        row = position->magnitude >> 8;
        column = position->magnitude & QMAJIK_LOW_BYTE_MASK;
        if (record->magnitude < 2) {
            unlink_cell_link(record, row, column);
            free_record_chain(record);
            shared_game_state.screen_cells[row][column].flags |=
                QMAJIK_DISPLAY_CELL_CHANGED;
            return 1;
        }

        if (random_below(20) < 15) {
            do {
                direction = random_below(9);
            } while (direction == QMAJIK_DIRECTION_CENTER);
            new_row = drift_row_delta[direction] + row;
            new_column = drift_column_delta[direction] + column;
            if (position_in_bounds(new_row, new_column) != 0) {
                terrain_kind =
                    shared_game_state.grid[new_row][new_column].terrain;
                if (terrain_kind != QMAJIK_TERRAIN_WALLED &&
                    terrain_kind != QMAJIK_TERRAIN_WALL) {
                    unlink_cell_link(record, row, column);
                    shared_game_state.screen_cells[row][column].flags |=
                        QMAJIK_DISPLAY_CELL_CHANGED;
                    add_node_chain_to_cell(new_row, new_column, record);
                    shared_game_state.screen_cells[new_row][new_column].flags |=
                        QMAJIK_DISPLAY_CELL_CHANGED;
                    if ((position =
                             find_record_by_kind(
                                 record,
                                 QMAJIK_EFFECT_FIELD_POSITION)) == 0) {
                        write_message_line(drift_missing_new_position);
                        return 1;
                    }
                    position->magnitude =
                        new_row << 8 | new_column;
                }
            }
        }
    }
    return 0;
}
/* ===== End inlined source: drift.c ===== */

#define actor_record amount_actor_record
#define effect_record amount_effect_record
/* ===== Begin inlined source: countamt.c ===== */
#include "qapi.h"
#include "actors.h"
/* Kind-matched effect total over creature and equipment recovered from MAJIK.EXE. */


/* Sum the magnitudes of every kind-matched effect on the creature itself
   and on everything chained in its sixteen equipment slots, capped at 100.
   The damage handlers read the answer as a resistance percentage. */
int count_effect_amount(qmajik_actor far *actor, int kind)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    qmajik_pool_record far *effect;
    int index;
    register int total;
    register int wanted_kind;

    wanted_kind = kind;
    total = 0;
    effect = find_record_by_kind(actor->effects, wanted_kind);
    while (effect != 0) {
        total += effect->magnitude;
        effect = effect->next;
        effect = find_record_by_kind(effect, wanted_kind);
    }

    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            item = *slot;
            while (item != 0) {
                effect = find_record_by_kind(item->effects, wanted_kind);
                while (effect != 0) {
                    total += effect->magnitude;
                    effect = effect->next;
                    effect = find_record_by_kind(effect, wanted_kind);
                }
                item = item->next;
            }
            ++slot;
        }
    }
    total = total > QMAJIK_PERCENT_ROLL_FACES ?
        QMAJIK_PERCENT_ROLL_FACES : total;
    return total;
}
/* ===== End inlined source: countamt.c ===== */
#undef effect_record
#undef actor_record

#define impact_source actor_impact_source
#define calculate_impact_mitigation count_effect_amount
/* ===== Begin inlined source: impact.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "cmbdata.h"
/* Explosive impact damage and shield-scaled throw recovered from MAJIK.EXE. */

enum impact_rule {
    IMPACT_NONHERO_MITIGATION_MULTIPLIER = 3,
    IMPACT_MAXIMUM_MITIGATION_PERCENT = 90,
    IMPACT_PERCENT_SCALE = 100,
    IMPACT_BLOOD_ROLL = 50,
    IMPACT_BLOOD_ROLL_LIMIT = 26,
    IMPACT_BLOOD_MINIMUM_DAMAGE = 13,
    IMPACT_FORCE_DIVISOR = 7,
    IMPACT_LIGHT_WEIGHT_LIMIT = 20,
    IMPACT_MEDIUM_WEIGHT_LIMIT = 50,
    IMPACT_HEAVY_WEIGHT_LIMIT = 100,
    IMPACT_VERY_HEAVY_WEIGHT_LIMIT = 175,
    IMPACT_MAXIMUM_WEIGHT = 250,
    IMPACT_DISPLACEMENT_SCALE = 20,
    IMPACT_HEAVY_DISPLACEMENT_PENALTY = 20,
    IMPACT_VERY_HEAVY_DISPLACEMENT_PENALTY = 40,
    IMPACT_EXTREME_DISPLACEMENT_PENALTY = 60,
    IMPACT_DIRECTION_ROLL = 9,
    IMPACT_MAP_DISTANCE_DIVISOR = 10,
    IMPACT_DESTINATION_ROW_SHIFT = 8
};

#define IMPACT_FLIGHT_RECORD_ACTIVE 0x0001

typedef int impact_force;
typedef int impact_mitigation_percent;

/* The hero far pointer at game-state +0x143 (flat 0x406B3). */
#define impact_hero shared_game_state.hero
#define impact_message_buffer shared_message_buffer

extern char impact_ears_suffix[];
extern char impact_eyes_suffix[];
extern char impact_nose_suffix[];
extern char impact_mouth_suffix[];
extern char impact_orifices_suffix[];


char impact_ears_suffix[] = "ears";
char impact_eyes_suffix[] = "eyes";
char impact_nose_suffix[] = "nose";
char impact_mouth_suffix[] = "mouth";
char impact_orifices_suffix[] = "orifices";
char impact_initial_message[] = "blood spurts from ";
char impact_player_message[] = "KA-BLAM!!";
char impact_player_suffix[] = "your ";
char impact_subject_suffix[] = "'s ";
char impact_unseen_message[] = "you are splashed with blood and gore!";
char impact_moved_message[] = "you are thrown across the room!";
char impact_stationary_message[] = "you are slammed against the ceiling!";

/* A blast ("KA-BLAM!!") strikes a creature: the force, less the victim's
   grip resistance (count_effect_amount in this unit; tripled for
   anything that is not the hero, capped at 90%), comes off the hit points
   -- big hits spurt blood from a random orifice.  A survivor may then be
   thrown in a random direction (numpad die, 5 = stay): the distance falls
   off in bands of the shield byte, and travel runs as an item-flight
   effect with a destination child.  A thrown hero has any
   spellcast dropped back to hunting mode and hears how far he went.  Answers 1
   when the victim was already gone or dies. */
int apply_actor_impact(qmajik_actor far *actor,
                       qmajik_pool_record far *source)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    impact_force scaled_force;
    qmajik_pool_record far *flight_effect;
    qmajik_pool_record far *destination;
    int direction;
    impact_mitigation_percent mitigation;
    register int displacement;
    register int damage;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (source->flags == QMAJIK_RECORD_FREED)
        return 1;

    damage = source->magnitude;
    mitigation = calculate_impact_mitigation(
        actor, QMAJIK_EFFECT_GRIP_RESISTANCE);
    if (actor != impact_hero)
        mitigation = mitigation * IMPACT_NONHERO_MITIGATION_MULTIPLIER;
    mitigation = mitigation > IMPACT_MAXIMUM_MITIGATION_PERCENT
                     ? IMPACT_MAXIMUM_MITIGATION_PERCENT
                     : mitigation;
    damage -= damage * mitigation / IMPACT_PERCENT_SCALE;
    damage = damage < 0 ? 0 : damage;
    actor->stats->hit_points -= damage;

    strcpy(impact_message_buffer, impact_initial_message);
    if (actor == impact_hero) {
        play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
        write_message_line(impact_player_message);
        strcat(impact_message_buffer, impact_player_suffix);
    } else {
        strcat(impact_message_buffer, combat_actor_prefix);
        strcat(impact_message_buffer,
                           describe_related_owner(actor));
        strcat(impact_message_buffer, impact_subject_suffix);
    }

    if (random_below(IMPACT_BLOOD_ROLL) < IMPACT_BLOOD_ROLL_LIMIT &&
        damage >= IMPACT_BLOOD_MINIMUM_DAMAGE) {
        strcat(impact_message_buffer,
               impact_orifice_suffixes[
                   random_below(QMAJIK_IMPACT_ORIFICE_COUNT) - 1]);
        if (find_visible_actor(impact_hero->row,
                                     impact_hero->column,
                                     actor->row, actor->column) != 0)
            write_message_line(impact_message_buffer);
        else
            write_message_line(impact_unseen_message);
    }

    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }

    scaled_force = source->magnitude / IMPACT_FORCE_DIVISOR;
    if (actor->shield < IMPACT_LIGHT_WEIGHT_LIMIT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE +
                       IMPACT_DISPLACEMENT_SCALE;
    else if (actor->shield < IMPACT_MEDIUM_WEIGHT_LIMIT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE;
    else if (actor->shield < IMPACT_HEAVY_WEIGHT_LIMIT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE -
                       IMPACT_HEAVY_DISPLACEMENT_PENALTY;
    else if (actor->shield < IMPACT_VERY_HEAVY_WEIGHT_LIMIT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE -
                       IMPACT_VERY_HEAVY_DISPLACEMENT_PENALTY;
    else if (actor->shield < IMPACT_MAXIMUM_WEIGHT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE -
                       IMPACT_EXTREME_DISPLACEMENT_PENALTY;
    else
        displacement = 0;

    if (displacement <= 0)
        return 0;

    flight_effect = prepend_effect_record(actor, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
                                         displacement, 0, 0);
    flight_effect->flags |= IMPACT_FLIGHT_RECORD_ACTIVE;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    do {
        direction = random_below(IMPACT_DIRECTION_ROLL);
    } while (direction == QMAJIK_DIRECTION_CENTER);

    offset_position(actor->row, actor->column,
                              row_pointer, column_pointer,
                              displacement / IMPACT_MAP_DISTANCE_DIVISOR,
                              direction);
    /* The destination record packs row and column into its magnitude. */
    destination = make_record(
        QMAJIK_EFFECT_FLIGHT_TARGET, 0,
        (destination_row << IMPACT_DESTINATION_ROW_SHIFT) |
            destination_column,
        0, 0);
    insert_node_after(flight_effect, destination);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, flight_effect);

    if (actor == impact_hero) {
        if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0)
            set_record_state(actor, QMAJIK_CREATURE_HUNTING);
        if (actor->row != destination_row &&
            actor->column != destination_column)
            write_message_line(impact_moved_message);
        else
            write_message_line(impact_stationary_message);
    }
    return 0;
}
/* ===== End inlined source: impact.c ===== */
#undef calculate_impact_mitigation
#undef impact_source
#define collision_underflow remove_actor_record
/* ===== Begin inlined source: collide.c ===== */
#include "qapi.h"
#include "items.h"
/* Blast knock-back of a lying item recovered from MAJIK.EXE. */

/*
 * Partial item-family view of a pool record (recomp/NAMING.md): quality
 * at +0x0a, grade at +0x0c, the square it lies on at +0x0d/+0x0e, and the
 * flags word at +0x10 (0x80 = freed).
 */
typedef qmajik_item collision_item;

/* Contextual name for the canonical blast effect. */
typedef qmajik_effect_record collision_source;

typedef qmajik_effect_record collision_effect;

extern unsigned char master_variant_table_end;
/* Where the current area effect was centred (master_variant_table_end+2368/2370,
   flat 0x4E431/0x4E433); things are flung directly away from it. */
#define blast_origin_row \
    (*(int far *)(&master_variant_table_end + 2368U))
#define blast_origin_column \
    (*(int far *)(&master_variant_table_end + 2370U))

/* A blast reaches a lying item: its quality takes the force as durability
   damage (collision_underflow -- record destruction in this unit -- would
   finish it, though the unsigned byte keeps that guard from firing), then
   the item is flung away from the blast origin with momentum force*10/grade
   as a flight effect with a destination child, and
   projectile_fly_to_target runs the flight.  Answers 1 when nothing flew. */
int process_collision_effect(collision_item far *actor,
                             collision_source far *source)
{
    int far *row_address;
    int far *column_address;
    int destination_row;
    int destination_column;
    collision_effect far *effect;
    void far *marker;
    int damage;
    int direction;
    register int scaled_amount;
    register int divisor;

    if (actor->flags == QMAJIK_RECORD_FREED || source->flags == QMAJIK_RECORD_FREED)
        return 1;

    damage = source->magnitude;
    actor->quality -= (unsigned char)damage;
    if (actor->quality < 0) {
        collision_underflow(actor, source);
        return 1;
    }

    divisor = actor->grade;
    if (divisor <= 0)
        divisor = 10;
    scaled_amount = source->magnitude * 10 / divisor;
    effect = attach_item_effect(
        actor, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
        scaled_amount <= 0 ? 1 : scaled_amount, 0, 0);
    effect->flags |= QMAJIK_RECORD_RUN_CONTINUES;

    row_address = &destination_row;
    column_address = &destination_column;
    direction = direction_from_delta(
        actor->row - blast_origin_row,
        actor->column - blast_origin_column);
    offset_position(actor->row, actor->column,
                              row_address, column_address,
                              scaled_amount / 10, direction);
    /* The destination magnitude packs row<<8|column. */
    marker = make_record(
        QMAJIK_EFFECT_FLIGHT_TARGET, 0,
        destination_row << QMAJIK_FLIGHT_TARGET_ROW_SHIFT |
            destination_column,
        0, 0);
    insert_node_after(effect, marker);

    /* hold the position across the detach, which clears it */
    destination_row = actor->row;
    destination_column = actor->column;
    detach_object_chain(actor);
    actor->row = destination_row;
    actor->column = destination_column;
    projectile_fly_to_target(actor, effect);
    return 0;
}
/* ===== End inlined source: collide.c ===== */
#undef collision_underflow
/* ===== Begin inlined source: misoff.c ===== */
#include "qapi.h"
#include "actors.h"
#include "gstate.h"

extern unsigned char movement_and_startup_data;
#define direction_columns ((int far *)(&movement_and_startup_data - 20))
#define direction_rows ((int far *)(&movement_and_startup_data))

/* Step a square `distance` cells along a direction and clamp the result
   toward the playable area.  (Sic: the original writes the row cell
   when the column overflows high, and re-checks the row instead of the
   column on the low side.) */
int offset_position(int row, int column, int far *answer_row,
                    int far *answer_column, int distance, int direction)
{
    *answer_row = direction_rows[direction] * distance + row;
    *answer_column = direction_columns[direction] * distance + column;
    if (*answer_row >= 99)
        *answer_row = 98;
    if (*answer_row <= 0)
        *answer_row = 1;
    if (*answer_column >= 49)
        *answer_row = 48;
    if (*answer_row <= 0)
        *answer_row = 1;
    return 0;
}
/* ===== End inlined source: misoff.c ===== */

#define actor_record revival_actor_record
#define actor_stats revival_actor_stats
#define shared_actor_state_record revival_shared_actor_state_record
/* ===== Begin inlined source: revive.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Stun-recovery tick recovered from MAJIK.EXE. */


static char still_stunned_message[] = "you are still stunned!";
static char player_revives_message[] = "you revive!";
static char actor_revives_message[] = "it revives!";

/* One tick while stunned: a roll over the third base stat (adjusted by
   tag-0x461 effects through total_actor_effect) retargets the victim
   (place_current_linked_target); a bearer of the revival effect then has
   a chance to revive -- announced to whoever can see it -- removing this
   effect.  Any spellcast drops back to mode 1, a stunned hero has the
   view edges refreshed, and the tick's pace lands in the stored moves.
   Always answers 1: the turn is spent. */
int update_actor_revival(qmajik_actor far *actor, void far *effect)
{
    if (shared_game_state.hero == actor)
        write_message_line(still_stunned_message);

    if (random_below(100) >
        total_actor_effect(actor, QMAJIK_TAG_CONSTITUTION, actor->stats->base_stats[QMAJIK_STUN_RECOVERY_BASE_STAT_INDEX]))
        place_current_linked_target(actor);

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_REVIVAL) != 0 &&
        random_below(10) < 6) {
        if (shared_game_state.hero == actor)
            write_message_line(player_revives_message);
        else if (find_visible_actor(shared_game_state.hero->row,
                                    shared_game_state.hero->column,
                                    actor->row, actor->column) != 0)
            write_message_line(actor_revives_message);
        detach_and_free_effect(actor, effect);
    }

    if ((actor->state_flags & 4) != 0)
        set_record_state(actor, 1);
    if (shared_game_state.hero == actor)
        refresh_actor_view_edges(actor);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
/* ===== End inlined source: revive.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_stats
#undef actor_record

/* ===== Begin inlined source: chnjoin.c ===== */
#include "qapi.h"
#include "records.h"
/* Splice chains onto a record's effect and contents lists. */

typedef qmajik_link_node chain_record;

/*
 * Partial pool-record view of the holder: its effect chain hangs at +0x08
 * and its contents chain at +0x14 (recomp/NAMING.md record header).
 */
/* Splice a chain in front of the holder's effect list (+0x08): walk to the
   chain's tail, hang the old list behind it, and let the chain head the
   list. */
int prepend_effect_chain(qmajik_effect_container far *owner,
                         chain_record far *chain)
{
    chain_record far *tail;

    tail = chain;
    while (tail->next != 0)
        tail = tail->next;
    tail->next = owner->effects;
    if (owner->effects != 0)
        tail->next->previous = tail;
    owner->effects = chain;
    return 0;
}

/* The same splice against the holder's contents list (+0x14). */
int prepend_contents_chain(qmajik_effect_container far *owner,
                           chain_record far *chain)
{
    chain_record far *tail;

    tail = chain;
    while (tail->next != 0)
        tail = tail->next;
    tail->next = owner->contents;
    if (owner->contents != 0)
        tail->next->previous = tail;
    owner->contents = chain;
    return 0;
}
/* ===== End inlined source: chnjoin.c ===== */
/* ===== Begin inlined source: fieldgen.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Definition-driven map-field_record construction recovered from MAJIK.EXE. */

enum generated_field_rule {
    GENERATED_FIELD_GUARD_MAGNITUDE = 35,
    GENERATED_FIELD_EVENT_PERIOD = 20,
    GENERATED_FIELD_EVENT_ARGUMENT = 20,
    GENERATED_FIELD_EVENT_CALLBACK = 152
};

#define shared_field_state shared_game_state
extern unsigned char master_variant_table_end;
/* The master variant table (master_variant_table, flat 0x4CA50): master_variant_table_end sits
   right past its 129 33-byte entries, 4257 bytes in. */
#define field_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))

/* Raise a field_record on an in-bounds square whose terrain is not kind 3 or 8:
   the field_record record takes its kind and strength from the master-variant
   entry, its magnitude from the trigger, and -- when the entry has an
   on-creature handler -- tag 0x3f1 pointing at it.  Behind it hang a
   kind-0x47 position child (row<<8|column packed), a kind-0x46 child
   tagged 0x413, and a kind-0x45c sight-stopper of the same magnitude.
   The square's record chain takes the lot, the screen cell is marked
   changed, and an upkeep event is queued. */
int generate_map_field(qmajik_pool_record far *source,
                       register int row, int column)
{
    qmajik_pool_record far *field_record;
    qmajik_pool_record far *position;
    qmajik_pool_record far *event;
    int cell_type;
    register int definition;

    if (position_in_bounds(row, column) != 0) {
        definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
        cell_type = shared_field_state.grid[row][column].terrain;
        if (cell_type != QMAJIK_TERRAIN_WALLED &&
            cell_type != QMAJIK_TERRAIN_WALL) {
            /* make_record(kind, strength, magnitude, tag, handler) */
            field_record = make_record(
                field_definitions[definition].effect_kind,
                field_definitions[definition].strength,
                source->magnitude,
                field_definitions[definition].on_creature_handler == 0
                    ? 0 : QMAJIK_TAG_ARRIVAL,
                field_definitions[definition].on_creature_handler);
            field_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            position = make_record(QMAJIK_EFFECT_FIELD_POSITION, 0,
                                   row << QMAJIK_FIELD_POSITION_ROW_SHIFT |
                                       column,
                                   0, 0);
            insert_node_after(field_record, position);
            position->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            event = make_record(QMAJIK_EFFECT_GENERATED_FIELD_UPKEEP, 0,
                                GENERATED_FIELD_GUARD_MAGNITUDE,
                                QMAJIK_TAG_FIELD_UPKEEP, 0);
            insert_node_after(position, event);
            event->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            /* kind 0x45c: the sight-stopping record (catalog STOPS_SIGHT) */
            position = make_record(QMAJIK_EFFECT_BLOCKS_CELL, 0,
                                           source->magnitude, 0, 0);
            insert_node_after(event, position);
            add_node_chain_to_cell(row, column, field_record);
            shared_field_state.screen_cells[row][column].flags |=
                QMAJIK_TERRAIN_CHANGED;
            create_event_record(GENERATED_FIELD_EVENT_PERIOD,
                                (void far *)0, (void far *)0, field_record,
                                GENERATED_FIELD_EVENT_ARGUMENT,
                                GENERATED_FIELD_EVENT_CALLBACK, 0);
        }
    }
    return 0;
}
/* ===== End inlined source: fieldgen.c ===== */
/* ===== Begin inlined source: mapfield.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Definition-linked persistent map-field construction recovered from MAJIK.EXE. */
extern unsigned char master_variant_table_end;
/* The master variant table (master_variant_table, flat 0x4CA50): master_variant_table_end sits
   right past its 129 33-byte entries, 4257 bytes in. */
#define map_field_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - \
          QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
/* A DGROUP word at master_variant_table_end+30899 (flat 0x553A4): the strength the
   caller parks there for the field_record record; no writer in this unit. */
#define map_field_strength \
    (*(int far *)(&master_variant_table_end + \
                  QMAJIK_FIELD_STRENGTH_STATE_OFFSET))

/* Raise a kind-0x429 field_record (tag 0x45e, handler 0x11) on an in-bounds
   square whose terrain is not kind 3 or 8, with a kind-0x47 position
   child (row<<8|column packed) and a kind-0x48 child tagged 0x413.  When
   the master-variant entry names a field_record kind, an extra record of that
   kind (tag 0x3f1 to its on-creature handler) hangs off the field_record and
   the field_record's flags gain bit 2.  The square's record chain takes the
   lot, the screen cell is marked changed, and an upkeep event is queued. */
int create_definition_field(qmajik_effect_record far *source,
                            register int row, int column)
{
    qmajik_effect_record far *field_record;
    qmajik_effect_record far *position;
    qmajik_effect_record far *auxiliary;
    int terrain_kind;
    register int definition_index;

    if (position_in_bounds(row, column) != 0) {
        definition_index =
            source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
        terrain_kind = shared_game_state.grid[row][column].terrain;
        if (terrain_kind != QMAJIK_TERRAIN_WALLED &&
            terrain_kind != QMAJIK_TERRAIN_WALL) {
            /* make_record(kind, strength, magnitude, tag, handler) */
            field_record = make_record(QMAJIK_EFFECT_MAP_FIELD,
                                map_field_strength,
                                source->magnitude,
                                QMAJIK_TAG_MAP_FIELD,
                                QMAJIK_HANDLER_MAP_FIELD);
            field_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            position = make_record(
                QMAJIK_EFFECT_FIELD_POSITION, 0,
                row << QMAJIK_FIELD_POSITION_ROW_SHIFT | column, 0, 0);
            insert_node_after(field_record, position);
            position->flags |= QMAJIK_RECORD_RUN_CONTINUES;

            auxiliary = make_record(QMAJIK_EFFECT_FIELD_UPKEEP, 0,
                                    QMAJIK_FIELD_UPKEEP_MAGNITUDE,
                                    QMAJIK_TAG_FIELD_UPKEEP, 0);
            insert_node_after(position, auxiliary);

            if (map_field_definitions[definition_index].effect_kind != 0) {
                auxiliary = make_record(
                    map_field_definitions[definition_index].effect_kind,
                    map_field_definitions[definition_index].strength,
                    source->magnitude,
                    QMAJIK_TAG_FIELD_CREATURE_EFFECT,
                    map_field_definitions[definition_index]
                        .on_creature_handler);
                auxiliary->flags |= QMAJIK_RECORD_RUN_CONTINUES;
                insert_node_after(field_record, auxiliary);
                field_record->flags |= QMAJIK_RECORD_HAS_AUXILIARY;
            }

            add_node_chain_to_cell(row, column, field_record);
            shared_game_state.screen_cells[row][column].flags |=
                QMAJIK_TERRAIN_CHANGED;
            create_event_record(QMAJIK_FIELD_EVENT_DELAY,
                                (void far *)0, (void far *)0, field_record,
                                QMAJIK_FIELD_EVENT_INTERVAL,
                                QMAJIK_HANDLER_FIELD_UPKEEP, 0);
        }
    }
    return 0;
}
/* ===== End inlined source: mapfield.c ===== */

#define actor_record minimum_actor_record
/* ===== Begin inlined source: actmin.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Effective creature pace recovered from MAJIK.EXE. */


/* How far something moves in a turn (lockstep-verified as pace_after_effects,
   MAJIK+0x2DF97): the kind's pace trait adjusted by every kind-0x418 pace
   effect, never below 1 -- or below 2 for the hero, who is never slowed to
   a crawl the way anything else can be. */
int pace_after_effects(qmajik_actor far *actor)
{
    register int effective_pace;

    effective_pace = actor->stats->pace;
    effective_pace = total_actor_effect(actor, QMAJIK_TAG_PACE, effective_pace);
    if (shared_game_state.hero == actor && effective_pace < 2)
        return 2;
    if (effective_pace <= 0)
        return 1;
    return effective_pace;
}
/* ===== End inlined source: actmin.c ===== */
#undef actor_record

#define actor_record total_actor_record
#define effect_record total_effect_record
/* ===== Begin inlined source: efftotal.c ===== */
#include "qapi.h"
#include "actors.h"
/* Tag-matched effect total with handler dispatch recovered from MAJIK.EXE. */

typedef int (far *effect_handler)(qmajik_actor far *actor,
                                  qmajik_pool_record far *effect,
                                  int running_total);

extern unsigned char master_variant_table_end;
/* The handler table at flat 0x4E121 (master_variant_table_end sits at 0x4DAF1, the
   end of the 33-byte-stride master variant table), four bytes a slot. */
#define effect_handlers \
    ((effect_handler far *)(&master_variant_table_end + \
                            QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

/* Total the effects of one tag on top of a starting value, over the
   creature's own chain and its sixteen equipment slots (lockstep-verified
   as total_effects, MAJIK+0x2DFF6).  An effect with a handler REPLACES the
   running total with the handler's answer; one without adds its magnitude.
   Armour effects (tag 0x40a) skip the two hand slots; a two-handed weapon
   (same record in slots 0 and 1) is counted once for to-hit/damage (tags
   0x408/0x409).  Every answer but pace (0x418) and damage is floored at 3. */
int total_actor_effect(qmajik_actor far *actor, int requested_tag,
                       int base_value)
{
    int slot_index;
    int duplicate_first_slot;
    qmajik_item far *item;
    qmajik_item far * far *slot;
    qmajik_pool_record far *effect;
    register int effective_total;
    register int selected_tag;

    effective_total = base_value;
    selected_tag = requested_tag;

    effect = actor->effects;
    while (effect != 0) {
        if (effect->tag == selected_tag) {
            if (effect->handler != 0)
                effective_total = effect_handlers[effect->handler](
                    actor, effect, effective_total);
            else
                effective_total += effect->magnitude;
        }
        effect = effect->next;
    }

    if (actor->equipment_slots != 0 &&
        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0 &&
        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] ==
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] &&
        (selected_tag == QMAJIK_TAG_DAMAGE_BONUS || selected_tag == QMAJIK_TAG_TO_HIT_BONUS))
        duplicate_first_slot = 1;
    else
        duplicate_first_slot = 0;

    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (slot_index = 0;
             slot_index < QMAJIK_EQUIPMENT_SLOT_COUNT;
             slot_index++) {
            if ((selected_tag != QMAJIK_TAG_ARMOUR_OR_POWER ||
                 slot_index >= QMAJIK_FIRST_NON_HAND_SLOT) &&
                (!duplicate_first_slot ||
                 slot_index != QMAJIK_LEFT_HAND_SLOT)) {
                item = *slot;
                while (item != 0) {
                    effect = item->effects;
                    while (effect != 0) {
                        if (effect->tag == selected_tag) {
                            if (effect->handler != 0)
                                effective_total =
                                    effect_handlers[effect->handler](
                                        actor, effect, effective_total);
                            else
                                effective_total += effect->magnitude;
                        }
                        effect = effect->next;
                    }
                    item = item->next;
                }
            }
            slot++;
        }
    }

    if (effective_total < QMAJIK_MINIMUM_EFFECT_TOTAL &&
        selected_tag != QMAJIK_TAG_PACE &&
        selected_tag != QMAJIK_TAG_DAMAGE_BONUS)
        effective_total = QMAJIK_MINIMUM_EFFECT_TOTAL;
    return effective_total;
}
/* ===== End inlined source: efftotal.c ===== */
#undef effect_record
#undef actor_record

#define fling_actor_effect_total total_actor_effect
/* ===== Begin inlined source: flingfx.c ===== */
#include "qapi.h"
#include "actors.h"
/* Stat-scaled item flight recovered from MAJIK.EXE. */

typedef qmajik_actor fling_actor;

/*
 * Partial item-family view of the thing being flung: grade at +0x0c
 * divides the momentum, the square it lies on is at +0x0d/+0x0e.
 */
typedef qmajik_item flung_item;

typedef qmajik_effect_record flight_effect;


/* Fling an item at a square (the move-object command's effect): momentum
   is the actor's tag-0x406 total on its first base stat, /6*100, divided
   by the item's grade when that tops ten.  Too weak, and the item merely
   drops where it lies.  A failed tag-0x41e aim roll scatters the landing
   square by up to two each way, clamped inside the 98x48 playfield.  The
   flight runs as a kind-0x0b effect with a kind-0x3f destination child. */
int start_item_flight(fling_actor far *actor,
                      flung_item far *item,
                      register int target_row,
                      register int target_column)
{
    flight_effect far *flight;
    void far *destination;
    int strength;
    int momentum;
    int grade;
    int dexterity;

    strength = fling_actor_effect_total(actor, QMAJIK_TAG_STRENGTH,
                                        actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]);
    momentum = strength / QMAJIK_FLIGHT_STRENGTH_DIVISOR *
               QMAJIK_FLIGHT_MOMENTUM_SCALE;
    grade = item->grade;
    if (grade == 0)
        grade = QMAJIK_FLIGHT_DEFAULT_GRADE;
    if (grade > QMAJIK_FLIGHT_HEAVY_GRADE_THRESHOLD)
        momentum = momentum / grade;

    if (momentum <= 0) {
        place_on_map(item->row, item->column, item);
    } else {
        dexterity = fling_actor_effect_total(actor, QMAJIK_TAG_DEXTERITY,
                                             actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]);
        if (random_below(QMAJIK_FLIGHT_AIM_ROLL_FACES) >
                dexterity * QMAJIK_FLIGHT_DEXTERITY_MULTIPLIER +
                QMAJIK_FLIGHT_AIM_BASE) {
            target_row = target_row + QMAJIK_FLIGHT_SCATTER_RADIUS -
                         random_below(QMAJIK_FLIGHT_SCATTER_ROLL_FACES);
            target_row =
                target_row < QMAJIK_PLAYABLE_MINIMUM_COORDINATE
                    ? QMAJIK_PLAYABLE_MINIMUM_COORDINATE
                    : target_row;
            target_row =
                target_row > QMAJIK_PLAYABLE_MAXIMUM_ROW
                    ? QMAJIK_PLAYABLE_MAXIMUM_ROW
                    : target_row;
            target_column =
                target_column + QMAJIK_FLIGHT_SCATTER_RADIUS -
                random_below(QMAJIK_FLIGHT_SCATTER_ROLL_FACES);
            target_column =
                target_column < QMAJIK_PLAYABLE_MINIMUM_COORDINATE
                    ? QMAJIK_PLAYABLE_MINIMUM_COORDINATE
                    : target_column;
            target_column =
                target_column > QMAJIK_PLAYABLE_MAXIMUM_COLUMN
                    ? QMAJIK_PLAYABLE_MAXIMUM_COLUMN
                    : target_column;
        }

        /* The flight carries momentum; its child stores the packed target. */
        flight = attach_item_effect(item, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
                                    momentum, 0, 0);
        flight->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        destination = make_record(
            QMAJIK_EFFECT_FLIGHT_TARGET, 0,
            target_row << QMAJIK_FLIGHT_TARGET_ROW_SHIFT | target_column,
            0, 0);
        insert_node_after(flight, destination);
        projectile_fly_to_target(item, flight);
    }
    return 0;
}
/* ===== End inlined source: flingfx.c ===== */
#undef fling_actor_effect_total

#define actor_record hazard_actor_record
#define effect_record hazard_effect_record
#define shared_actor_record hazard_shared_actor_record
/* ===== Begin inlined source: hazard.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Flight-collision damage against an obstacle recovered from MAJIK.EXE. */


/* Something in flight slams into an obstacle: the obstacle's kind-0x405
   action list runs, and the flier loses shield*momentum/1000 hit points
   (the shield byte reading as heft, the momentum from its flight
   flight effect).  Death destroys it; the hero's hits line is redrawn. */
int apply_position_damage(qmajik_actor far *actor,
                          void far *obstacle)
{
    qmajik_pool_record far *effect;

    play_sound_effect(QMAJIK_SOUND_CRACKLE_SHORT);
    run_tag_items(obstacle, QMAJIK_TAG_TOUCH_PRIMARY);
    if ((effect = find_record_by_kind(
             actor->effects, QMAJIK_EFFECT_ITEM_FLIGHT)) != 0) {
        actor->stats->hit_points -=
            (int)((unsigned int)actor->shield * effect->magnitude) / 1000;
    }
    if (actor->stats->hit_points < 0)
        destroy_actor(actor);
    if (shared_game_state.hero == actor)
        draw_hit_points(actor);
    return 0;
}
/* ===== End inlined source: hazard.c ===== */
#undef shared_actor_state
#undef shared_actor_record
#undef effect_record
#undef actor_record

#define collision_actor actor_collision_actor
#define collision_record actor_collision_record
#define collision_statistics actor_collision_statistics
#define collision_shared_state actor_collision_shared_state
/* ===== Begin inlined source: actorcol.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Creature-on-creature mid-flight collision recovered from MAJIK.EXE. */


static char monster_hits_player[] = "a monster flys into you";
static char spellcast_interrupted[] = "the spellcast is interrupted";
static char player_hits_monster[] = "you fly into a monster";

/* One creature in flight strikes another: both run their collision action
   lists (kinds 0x405 and 0x402), an interrupted spellcast drops back to
   mode 1, and -- when the link gate below allows and the flier still has
   its flight effect -- each may lose hit points rolled from the
   other's shield byte (heavier things hit harder).  The hero's hits line
   is redrawn afterwards. */
int resolve_actor_collision(qmajik_actor far *flying,
                            qmajik_actor far *struck)
{
    play_sound_effect(QMAJIK_SOUND_CRACKLE_SHORT);
    run_tag_holder(struck, QMAJIK_TAG_TOUCH_PRIMARY);
    run_tag_holder(flying, QMAJIK_TAG_ITEM_IMPACT);

    if (shared_game_state.hero == struck) {
        write_message_line(monster_hits_player);
        if ((struck->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
            /* state bit 4: mid-spellcast; back to mode 1 (see set_record_state) */
            set_record_state(struck, QMAJIK_STATE_START_HUNTING);
            write_message_line(spellcast_interrupted);
        }
    }
    if (shared_game_state.hero == flying)
        write_message_line(player_hits_monster);

    if ((flying->leader == 0 || struck->leader == 0) &&
        (flying->leader != 0 || struck->leader != 0 ||
         shared_game_state.hero == struck ||
         shared_game_state.hero == flying) &&
        (flying->leader == 0 || shared_game_state.hero != struck)) {
        if (find_record_by_kind(
                flying->effects, QMAJIK_EFFECT_ITEM_FLIGHT) != 0) {
            if (random_below(50) < 35) {
                struck->stats->hit_points -=
                    random_below((flying->shield / 50) << 3);
                if (struck->stats->hit_points < 0)
                    destroy_actor(struck);
            }
            if (random_below(50) < 19) {
                flying->stats->hit_points -=
                    random_below((struck->shield / 50) << 2);
                if (flying->stats->hit_points < 0)
                    destroy_actor(flying);
            }
        }
        if (shared_game_state.hero == struck)
            draw_hit_points(struck);
        if (shared_game_state.hero == flying)
            draw_hit_points(flying);
    }
    return 0;
}
/* ===== End inlined source: actorcol.c ===== */
#undef collision_shared_state
#undef collision_statistics
#undef collision_record
#undef collision_actor

#define map_cell leaf_map_cell
#define map_row leaf_map_row
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_COMBAT
/* ===== Begin inlined source: mapleaf.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Terrain-screen and map-grid leaf routines recovered from MAJIK.EXE. */
#include "mapleaf.h"

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Blank every drawn cell and mark it changed, forcing a full redraw. */
int clear_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            terrain_grid[row].cells[column].glyph = ' ';
            terrain_grid[row].cells[column].flags |= QMAJIK_TERRAIN_CHANGED;
        }
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Mark every drawn cell changed without blanking it. */
int mark_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row)
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column)
            terrain_grid[row].cells[column].flags |= QMAJIK_TERRAIN_CHANGED;
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* True when both vertical or both horizontal neighbours of a square
   are kind 3 or kind 8. */
int map_has_opposite_open_neighbors(int row, int column)
{
    int state;

    return (((state = map_grid[row + 1].cells[column].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL) &&
            ((state = map_grid[row - 1].cells[column].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL)) ||
           (((state = map_grid[row].cells[column + 1].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL) &&
            ((state = map_grid[row].cells[column - 1].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL));
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Rewrite every kind-6 (plain) square to kind 2. */
int normalize_map_state_six(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            if (map_grid[row].cells[column].terrain == QMAJIK_TERRAIN_PLAIN)
                map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
        }
    }
    return 0;
}

/* Rewrite every kind-8 square inside the map border to kind 3. */
int normalize_inner_map_state_eight(void)
{
    int row;
    int column;

    for (row = 1; row < QMAJIK_LAST_MAP_ROW; ++row) {
        for (column = 1; column < QMAJIK_LAST_MAP_COLUMN; ++column) {
            if (map_grid[row].cells[column].terrain == QMAJIK_TERRAIN_WALL)
                map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_WALLED;
        }
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
/* True when the full three-by-three neighbourhood is walled terrain. */
int map_neighborhood_is_walled(int row, int column)
{
    int row_offset;
    int column_offset;

    for (row_offset = QMAJIK_NEIGHBOR_OFFSET_MINIMUM;
         row_offset < QMAJIK_NEIGHBOR_OFFSET_END; ++row_offset) {
        for (column_offset = QMAJIK_NEIGHBOR_OFFSET_MINIMUM;
             column_offset < QMAJIK_NEIGHBOR_OFFSET_END; ++column_offset) {
            if (map_grid[row + row_offset].cells[column + column_offset].terrain !=
                QMAJIK_TERRAIN_WALLED)
                return 0;
        }
    }
    return 1;
}
#endif
/* ===== End inlined source: mapleaf.c ===== */
#undef QMAJIK_SEGMENT
#undef map_row
#undef map_cell

#define mapchar_special_cell map_neighborhood_is_walled
/* ===== Begin inlined source: mapchar.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Blanked screen-cell glyph reconstruction recovered from MAJIK.EXE. */

/* One screen cell: glyph plus change/seen flag bits. */
/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The draw-through glyph byte, the
 * grid, the view corner and the screen grid are read here.
 */

/* One 11-byte kind-glyph entry; only the glyph byte is read here. */
struct mapchar_terrain_definition {
    unsigned char glyph;
    unsigned char rest[10];             /* rest of the eleven-byte entry, not read here */
};

extern unsigned char item_definition_data;
/* Kind-indexed 11-byte glyph entries at item_definition_data+16578 (flat 0x44BA2). */
#define mapchar_terrain_definitions \
    ((struct mapchar_terrain_definition far *)(&item_definition_data + 16578U))
extern unsigned char video_class;
/* video_class is the video-class byte at flat 0x522B1; 42 bytes past it
   sits the inner colour word (0x522DB) walls are drawn in. */
#define mapchar_inner_colour \
    (*(int far *)(&video_class + 42U))
/* The square's pixel steps across (0x522CB) and down (0x522E3). */
#define mapchar_step_across \
    (*(unsigned int far *)(&video_class + 26U))
#define mapchar_step_down \
    (*(unsigned int far *)(&video_class + 50U))

/* Rebuild a blanked screen cell: when the square's screen glyph is a
   space, restore it -- a wall glyph drawn in the inner colour is
   kept, anything else takes its terrain kind's glyph from the glyph-entry
   table.  Kind-3 squares still showing a wall stay blank while their
   whole neighbourhood is kind 3 (mapchar_special_cell resolves to
   map_neighborhood_is_walled in this unit).  On-view squares are redrawn
   in place; off-view ones only marked changed. */
int refresh_empty_mapchar(int actor_context, int action_record_context,
                          register int row, register int column)
{
    int terrain;
    int glyph_word;

    if (shared_game_state.screen_cells[row][column].glyph == ' ') {
        terrain =
            shared_game_state.grid[row][column].terrain;
        glyph_word = map_cell_glyph(row, column);
        if ((terrain != QMAJIK_TERRAIN_WALLED &&
             glyph_word != QMAJIK_WALL_GLYPH) ||
            mapchar_special_cell(row, column) == 0) {
            /* glyph in the low byte, its attribute in the high byte */
            if ((glyph_word & QMAJIK_LOW_BYTE_MASK) == QMAJIK_WALL_GLYPH &&
                (glyph_word >> 8) == mapchar_inner_colour) {
                shared_game_state.screen_cells[row][column].glyph =
                    glyph_word & QMAJIK_LOW_BYTE_MASK;
            } else {
                shared_game_state.screen_cells[row][column].glyph =
                    mapchar_terrain_definitions[terrain].glyph;
            }
            if (position_is_in_view(row, column)) {
                /* rows step across the screen, columns step down */
                moveto(
                    (row - shared_game_state.view_top + 1) *
                        mapchar_step_across,
                    (column - shared_game_state.view_left + 1) *
                        mapchar_step_down);
                shared_game_state.glyph_echo.bytes[0] =
                    shared_game_state.screen_cells[row][column].glyph;
                draw_game_text(0, shared_game_state.glyph_echo.bytes);
            } else {
                shared_game_state.screen_cells[row][column].flags |=
                    QMAJIK_DISPLAY_CELL_CHANGED;
            }
        }
    }
    return 0;
}
/* ===== End inlined source: mapchar.c ===== */
#undef mapchar_special_cell

#define display_cell tile_display_cell
#define map_cell tile_map_cell
/* ===== Begin inlined source: tileupd.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Creature-glyph refresh for one map square recovered from MAJIK.EXE. */

extern unsigned char floor_list_table;
/* &floor_list_table anchors the list-table region: 4 bytes past the
   floor-list pointer (0x40ACA) sits the pointer to the creature-list
   table (0x40ACE), whose slots hold the creatures standing on squares. */
#define creature_lists \
    (*(qmajik_actor far * far * far *) \
      (&floor_list_table + 4U))
extern unsigned char video_class;
/* The square's pixel steps across (0x522CB) and down (0x522E3). */
#define tile_step_across \
    (*(int far *)(&video_class + 26U))
#define tile_step_down \
    (*(int far *)(&video_class + 50U))

/* Draw the creature standing on a square: look its record up through the
   grid entry's creature slot; when its glyph (+0x2e) differs from the
   screen cell, rewrite the cell -- drawn in place when on view, otherwise
   only marked changed. */
int update_map_display_cell(int actor_context, int action_record_context,
                            int row, int column)
{
    qmajik_actor far *creature;
    register int square_row;
    register int square_column;

    square_column = column;
    square_row = row;
    creature = creature_lists[
        shared_game_state.grid[square_row][square_column].creature];
    if (creature != 0) {
        if (shared_game_state.screen_cells[square_row][square_column].glyph !=
            creature->glyph) {
            shared_game_state.screen_cells[square_row][square_column].glyph =
                creature->glyph;
            if (position_is_in_view(square_row, square_column)) {
                /* rows step across the screen, columns step down */
                moveto(
                    (square_row - shared_game_state.view_top + 1) *
                        tile_step_across,
                    (square_column - shared_game_state.view_left + 1) *
                        tile_step_down);
                shared_game_state.glyph_echo.bytes[0] =
                    shared_game_state.screen_cells[square_row][square_column]
                        .glyph;
                draw_game_text(0, shared_game_state.glyph_echo.bytes);
            } else {
                shared_game_state.screen_cells[square_row][square_column]
                    .flags |= QMAJIK_TERRAIN_CHANGED;
            }
        }
    }
    return 0;
}
/* ===== End inlined source: tileupd.c ===== */
#undef map_cell
#undef display_cell

/* ===== Begin inlined source: objcell.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Topmost lying-object glyph selection and redraw recovered from MAJIK.EXE. */

enum object_cell_rule {
    OBJECT_REVEAL_LEVEL_MULTIPLIER = 5,
    OBJECT_DRAW_STYLE = 0,
    OBJECT_VIEW_COORDINATE_BIAS = 1
};

#define object_cell_shared shared_game_state
extern unsigned char floor_list_table;
/* &floor_list_table anchors the list-table region: +0 is the pointer to
   the floor-list table (0x40ACA), whose slots head each square's chain of
   lying records. */
#define object_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)
extern unsigned char item_definition_data;
/* Per-class tables of 11-byte kind-glyph entries (pointer table at
   item_definition_data+16765, just past the terrain glyph entries at item_definition_data+16578). */
#define object_cell_definitions \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Entries 4, 5, 9 and 6 of the glyph-entry table at item_definition_data+16578: things
   whose glyph entry is one of these are never drawn by this pass. */
#define undrawn_cell_entry_four \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FOUR_DATA_OFFSET))
#define undrawn_cell_entry_five \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FIVE_DATA_OFFSET))
#define undrawn_cell_entry_nine \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_UNDRAWN_KIND_NINE_DATA_OFFSET))
#define undrawn_cell_entry_six \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_SIX_DATA_OFFSET))
extern unsigned char video_class;
#define object_cell_screen \
    (*(qmajik_display_runtime far *) \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))

/* Pick the square's topmost drawable lying record and draw its glyph.
   Skipped: records in a pile (flags & 0x10), records carrying a kind-0x56
   child, and the four undrawn glyph entries.  A record concealed by a
   kind-0x55 child (catalog: the concealment kind) needs a reveal roll
   against five times the perceiver's level; revealed, the concealment is
   detached and freed.  The chosen glyph lands in the screen cell, blinks
   in place when on view, and the cell is marked changed. */
int refresh_object_cell(qmajik_pool_record far *actor,
                        register int row, register int column)
{
    qmajik_item far *object;
    qmajik_pool_record far *record;
    int actor_level;

    actor_level = actor->magnitude;
    object = object_cell_heads[
        object_cell_shared.grid[row][column].floor_list];
    while (object != 0) {
        if ((object->flags & QMAJIK_ITEM_IN_PILE) == 0 &&
            find_record_by_kind(object->effects, QMAJIK_EFFECT_HAZARD) == 0) {
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_four)
                return 0;
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_five)
                return 0;
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_nine)
                return 0;
            if (&object_cell_definitions[object->item_class][object->kind] ==
                &undrawn_cell_entry_six)
                return 0;

            /* A sufficiently strong reveal roll strips concealment. */
            if ((record = find_record_by_kind(
                     object->effects, QMAJIK_EFFECT_CONCEALED_ITEM)) !=
                0) {
                if (random_below(QMAJIK_PERCENT_ROLL_FACES) >=
                    actor_level * OBJECT_REVEAL_LEVEL_MULTIPLIER)
                    return 0;
                detach_and_free_object_run(object, record);
            }

            object_cell_shared.screen_cells[row][column].glyph =
                object_cell_definitions[object->item_class][object->kind].glyph;
            object_cell_shared.screen_cells[row][column].flags |=
                QMAJIK_TERRAIN_CHANGED;
            if (position_is_in_view(row, column) != 0) {
                object_cell_shared.glyph_echo.bytes[0] =
                    object_cell_shared.screen_cells[row][column].glyph;
                blink_map_position(object_cell_shared.glyph_echo.word,
                                         row, column);
                draw_game_text_at(
                    OBJECT_DRAW_STYLE,
                    (row - object_cell_shared.view_top +
                     OBJECT_VIEW_COORDINATE_BIAS) *
                        object_cell_screen.cell_width,
                    (column - object_cell_shared.view_left +
                     OBJECT_VIEW_COORDINATE_BIAS) *
                        object_cell_screen.cell_height,
                    &object_cell_shared.glyph_echo.bytes[0]);
            } else {
                object_cell_shared.screen_cells[row][column].flags |=
                    QMAJIK_TERRAIN_CHANGED;
            }
            return 0;
        }

        /* Skip one full fastened run, then advance to the next pile item. */
        while ((object->flags & QMAJIK_ITEM_CHAINED) != 0) {
            object = object->next;
        }
        if (object != 0)
            object = object->next;
    }
    return 0;
}
/* ===== End inlined source: objcell.c ===== */
/* ===== Begin inlined source: objglyph.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Master-variant-marked object glyph refresh recovered from MAJIK.EXE. */

#define glyph_shared shared_game_state
extern unsigned char video_class;
/* video_class is the video-class byte at flat 0x522B1; the setup block
   starts 2417 bytes before it (0x51940). */
#define glyph_screen \
    (*(qmajik_display_runtime far *) \
      ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
extern unsigned char floor_list_table;
/* &floor_list_table anchors the list-table region: +0 is the pointer to
   the floor-list table (0x40ACA), whose slots head each square's chain of
   lying records. */
#define glyph_object_groups \
    (*(qmajik_item far * far * far *)&floor_list_table)
extern unsigned char item_definition_data;
/* Per-class tables of 11-byte kind-glyph entries (pointer table at
   item_definition_data+16765, just past the terrain glyph entries at item_definition_data+16578). */
#define glyph_variant_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Entries 4, 5, 6 and 15 of the glyph-entry table at item_definition_data+16578: things
   whose glyph entry is one of these are never drawn by this pass. */
#define undrawn_glyph_entry_four \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FOUR_DATA_OFFSET))
#define undrawn_glyph_entry_five \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FIVE_DATA_OFFSET))
#define undrawn_glyph_entry_six \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_SIX_DATA_OFFSET))
#define undrawn_glyph_entry_fifteen \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_UNDRAWN_KIND_FIFTEEN_DATA_OFFSET))

/* Draw the first lying record on the square that carries an effect whose
   kind word has the top bit set (a master-variant effect), skipping the
   four undrawn glyph entries.  Its kind glyph lands in the screen cell,
   blinks in place when on view (drawn in the ring colour), and the cell
   is marked changed. */
int refresh_object_glyph(int actor_context, int action_record_context,
                         int row_argument, int column_argument)
{
    qmajik_item far *object;
    qmajik_pool_record far *record;
    register int row;
    register int column;

    (void)actor_context;
    (void)action_record_context;
    column = column_argument;
    row = row_argument;
    object = glyph_object_groups[
        glyph_shared.grid[row][column].floor_list];
    while (object != 0) {
        if (glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_four &&
            glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_five &&
            glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_six &&
            glyph_variant_groups[object->item_class] + object->kind !=
                &undrawn_glyph_entry_fifteen) {
            record = object->effects;
            while (record != 0) {
                if ((record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0) {
                    glyph_shared.screen_cells[row][column].glyph =
                        glyph_variant_groups[object->item_class]
                            [object->kind].glyph;
                    glyph_shared.screen_cells[row][column].flags |=
                        QMAJIK_TERRAIN_CHANGED;
                    if (position_is_in_view(row, column) != 0) {
                        glyph_shared.glyph_echo.bytes[0] =
                            glyph_shared.screen_cells[row][column].glyph;
                        blink_map_position(glyph_shared.glyph_echo.word,
                                             row, column);
                        draw_game_text_at(
                            glyph_screen.effect_glyph_colour,
                            (row - glyph_shared.view_top + 1) *
                                glyph_screen.cell_width,
                            (column - glyph_shared.view_left + 1) *
                                glyph_screen.cell_height,
                            &glyph_shared.glyph_echo.bytes[0]);
                    }
                    else
                        glyph_shared.screen_cells[row][column].flags |=
                            QMAJIK_TERRAIN_CHANGED;
                    return 0;
                }
                record = record->next;
            }
        }
        object = object->next;
    }
    return 0;
}
/* ===== End inlined source: objglyph.c ===== */
#define age_resistance count_effect_amount
#define choose_age_displacement offset_position
/* ===== Begin inlined source: agefx.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Gripping damage and shield-scaled throw effect recovered from MAJIK.EXE. */

enum age_layout {
    AGE_DGROUP_PREFIX_BYTES = 10,
    AGE_DIRECTION_TABLE_TAIL_BYTES = 40,
    AGE_GLYPH_HELP_PREFIX_BYTES = 11
};

enum age_rule {
    AGE_NONHERO_RESISTANCE_MULTIPLIER = 3,
    AGE_MAXIMUM_RESISTANCE_PERCENT = 90,
    AGE_PERCENT_SCALE = 100,
    AGE_FORCE_DIVISOR = 4,
    AGE_LIGHT_WEIGHT_LIMIT = 20,
    AGE_MEDIUM_WEIGHT_LIMIT = 50,
    AGE_HEAVY_WEIGHT_LIMIT = 100,
    AGE_VERY_HEAVY_WEIGHT_LIMIT = 175,
    AGE_MAXIMUM_WEIGHT = 250,
    AGE_DISPLACEMENT_SCALE = 20,
    AGE_HEAVY_DISPLACEMENT_PENALTY = 20,
    AGE_VERY_HEAVY_DISPLACEMENT_PENALTY = 40,
    AGE_EXTREME_DISPLACEMENT_PENALTY = 60,
    AGE_MAP_DISTANCE_DIVISOR = 10,
    AGE_DESTINATION_ROW_SHIFT = 8
};

#define AGE_FLIGHT_RECORD_ACTIVE 0x0001

typedef int age_grip_force;
typedef int age_resistance_percent;

extern unsigned char master_variant_table_end;
extern char spellcast_interrupted[];
/* Where the current area effect was centred (master_variant_table_end+2368/2370,
   flat 0x4E431/0x4E433); victims are flung directly away from it. */
#define blast_origin_row \
    (*(int far *)(&master_variant_table_end + 2368U))
#define blast_origin_column \
    (*(int far *)(&master_variant_table_end + 2370U))

static char focus_age_damage_message[] = "you are seized tightly!";
#define initialized_age_actor_message focus_age_damage_message
static char displaced_age_actor_message[] =
    "an unseen hand throws you across the room!";
static char stationary_age_actor_message[] =
    "an unseen hand shakes you around";

/* An unseen grip seizes the victim: its force, less the victim's grip
   resistance (tripled for anything that is not the hero, capped at 90%),
   comes off the hit points and interrupts a spellcast.  A survivor may then
   be thrown away from the blast origin: the throw distance falls off in
   bands of the shield byte, and travel runs as an item-flight effect
   with a flight-destination child.  The position is captured before
   move_actor_along_line runs, so the "thrown across the room" line can
   never be chosen (as recovered).  Answers 1 only when the victim dies. */
int apply_age_displacement(qmajik_actor far *actor,
                           qmajik_pool_record far *source)
{
    unsigned int far *row_address;
    unsigned int far *column_address;
    unsigned int destination_row;
    unsigned int destination_column;
    age_grip_force quarter_force;
    qmajik_pool_record far *effect;
    void far *destination;
    int direction;
    age_resistance_percent resistance;
    register int displacement;
    register int damage;

    if (shared_game_state.hero == actor)
        write_message_line(focus_age_damage_message);

    damage = source->magnitude;
    resistance = age_resistance(actor, QMAJIK_EFFECT_GRIP_RESISTANCE);
    if (shared_game_state.hero != actor)
        resistance *= AGE_NONHERO_RESISTANCE_MULTIPLIER;
    resistance = resistance > AGE_MAXIMUM_RESISTANCE_PERCENT
                     ? AGE_MAXIMUM_RESISTANCE_PERCENT
                     : resistance;
    damage -= damage * resistance / AGE_PERCENT_SCALE;
    damage = damage < 0 ? 0 : damage;
    actor->stats->hit_points -= damage;
    if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
        set_record_state(actor, QMAJIK_CREATURE_HUNTING);
        write_message_line(spellcast_interrupted);
    }
    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }

    quarter_force = source->magnitude / AGE_FORCE_DIVISOR;
    if (actor->shield < AGE_LIGHT_WEIGHT_LIMIT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE +
                       AGE_DISPLACEMENT_SCALE;
    else if (actor->shield < AGE_MEDIUM_WEIGHT_LIMIT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE;
    else if (actor->shield < AGE_HEAVY_WEIGHT_LIMIT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE -
                       AGE_HEAVY_DISPLACEMENT_PENALTY;
    else if (actor->shield < AGE_VERY_HEAVY_WEIGHT_LIMIT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE -
                       AGE_VERY_HEAVY_DISPLACEMENT_PENALTY;
    else if (actor->shield < AGE_MAXIMUM_WEIGHT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE -
                       AGE_EXTREME_DISPLACEMENT_PENALTY;
    else
        displacement = 0;

    if (displacement > 0) {
        effect = prepend_effect_record(actor, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
                                       displacement, 0, 0);
        effect->flags |= AGE_FLIGHT_RECORD_ACTIVE;
        row_address = &destination_row;
        column_address = &destination_column;
        direction = direction_from_delta(actor->row - blast_origin_row,
                                  actor->column - blast_origin_column);
        choose_age_displacement(actor->row, actor->column,
                                row_address, column_address,
                                displacement / AGE_MAP_DISTANCE_DIVISOR,
                                direction);
        /* The destination record packs row and column into its magnitude. */
        destination = make_record(
            QMAJIK_EFFECT_FLIGHT_TARGET, 0,
            (destination_row << AGE_DESTINATION_ROW_SHIFT) |
                destination_column,
            0, 0);
        insert_node_after(effect, destination);
        destination_row = actor->row;
        destination_column = actor->column;
        if (shared_game_state.hero == actor) {
            if (actor->row != destination_row && actor->column != destination_column)
                write_message_line(displaced_age_actor_message);
            else
                write_message_line(stationary_age_actor_message);
        }
        move_actor_along_line(actor, effect);
    }
    return 0;
}
/* ===== End inlined source: agefx.c ===== */
#undef choose_age_displacement
#undef age_resistance

#define create_move_effect start_item_flight
#define move_actor_minimum_value pace_after_effects
/* ===== Begin inlined source: objmove.c ===== */
#include "qapi.h"
#include "gstate.h"
/* The move-object command recovered from MAJIK.EXE. */

/* Partial creature-record view of the mover (49 bytes; recomp/NAMING.md). */
typedef qmajik_actor move_actor;

/*
 * Partial item-family view of the thing being moved: grade at +0x0c, the
 * square it lies on at +0x0d/+0x0e.
 */
typedef qmajik_item movable_record;

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The grid, the acting creature at
 * +0x135 and the hero at +0x143 are read here.
 */

extern unsigned char floor_list_table;
#define move_grid ((qmajik_index_row far *)shared_game_state.grid)
/* &floor_list_table anchors the list-table region: +0 is the pointer to
   the floor-list table (0x40ACA), whose slots head each square's chain of
   lying records. */
#define move_object_lists \
    (*(movable_record far * far * far *)&floor_list_table)

static char message_what_object[] = "what object?";
static char message_aborted[] = "aborted";
static char message_no_object[] = "no object there";
char message_move_where[] = "move where?";

/* The move-object command.  A creature that is not the hero grabs a random
   object near its quarry and flings it at the quarry's square (the fling
   is start_item_flight in this unit), paying its pace into its stored
   moves.  The hero is prompted for an object square and a destination;
   the first lying record there is detached (position preserved across the
   detach) and flung likewise.  Answers 1 when a command was spent. */
int move_selected_object(void)
{
    unsigned far *row_pointer;
    unsigned far *column_pointer;
    unsigned row;
    unsigned column;
    unsigned old_row;
    unsigned old_column;
    movable_record far *record;

    row_pointer = &row;
    column_pointer = &column;

    if (shared_game_state.focus_actor != shared_game_state.hero) {
        if (shared_game_state.focus_actor->quarry == 0)
            return 0;
        *row_pointer = shared_game_state.focus_actor->quarry->row;
        *column_pointer = shared_game_state.focus_actor->quarry->column;
        record = find_random_nearby_object(row_pointer, column_pointer);
        if (record == 0)
            return 0;
        /* hold the position across the detach, which clears it */
        row = record->row;
        column = record->column;
        detach_object_chain(record);
        record->row = row;
        record->column = column;
        create_move_effect(shared_game_state.focus_actor, record,
                           shared_game_state.focus_actor->quarry->row,
                           shared_game_state.focus_actor->quarry->column);
        shared_game_state.focus_actor->stored_moves +=
            move_actor_minimum_value(shared_game_state.focus_actor);
        goto command_succeeded;
    }

    write_message_line(message_what_object);
    *row_pointer = shared_game_state.focus_actor->row;
    *column_pointer = shared_game_state.focus_actor->column;
    if (resolve_record_position(shared_game_state.focus_actor,
                              row_pointer, column_pointer) == 0)
        goto command_aborted;

    record = move_object_lists[move_grid[*row_pointer][*column_pointer]
                                   .floor_list];
    if (record == 0) {
        write_message_line(message_no_object);
        goto command_succeeded;
    }

    old_row = *row_pointer;
    old_column = *column_pointer;
    write_message_line(message_move_where);
    if (resolve_record_position(shared_game_state.focus_actor,
                              row_pointer, column_pointer) == 0) {
command_aborted:
        write_message_line(message_aborted);
        return 0;
    }

    detach_object_chain(record);
    record->row = old_row;
    record->column = old_column;
    create_move_effect(shared_game_state.focus_actor, record,
                       *row_pointer, *column_pointer);

command_succeeded:
    return 1;
}

#undef move_grid
/* ===== End inlined source: objmove.c ===== */
#undef move_actor_minimum_value
#undef create_move_effect
