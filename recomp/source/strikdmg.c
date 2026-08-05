#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Definition-driven strike damage and actor cleanup recovered from MAJIK.EXE. */

enum strike_data_offset {
    STRIKE_BURNABLE_VARIANTS_OFFSET = 9846,
    STRIKE_BURSTABLE_VARIANTS_OFFSET = 10869
};

/* The word at +25 is the flat damage bonus for strike definitions. */
#define strike_roll_bonus(definition) \
    (*(int far *)((definition)->expiry_parameters))

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#define strike_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define strike_item_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define burnable_kind_variants \
    ((qmajik_item_variant far *)(&item_definition_data + \
                                 STRIKE_BURNABLE_VARIANTS_OFFSET))
#define burstable_kind_variants \
    ((qmajik_item_variant far *)(&item_definition_data + \
                                 STRIKE_BURSTABLE_VARIANTS_OFFSET))
#else
extern qmajik_action_definition far strike_definitions[];
extern qmajik_item_kind far *strike_item_groups[];
extern qmajik_item_variant far burnable_kind_variants[];
extern qmajik_item_variant far burstable_kind_variants[];
#endif
#ifndef strike_message_buffer
extern char far strike_message_buffer[];
#endif
#ifndef __clang__
extern int count_effect_amount();
#endif
#ifndef __clang__
extern int roll_dice_total();
#endif
#ifndef __clang__
extern int draw_hit_points();
#endif
#ifdef QMAJIK_STRIKE_ITEM_TRANSLATION_UNIT
#define unlink_strike_item(actor, item, status)                         \
    unlink_inventory_node((actor), (item), (status))
#else
#ifndef __clang__
extern int unlink_strike_item(qmajik_actor far *actor,
                              qmajik_item far *item,
                              char far *status_text);
#endif
#endif
#ifndef __clang__
extern int visible_actor_reaction();
#endif

static char strike_message_prefix[] = "a";
static char strike_player_suffix[] = " hits you!";
static char strike_observer_separator[] = " hits the ";
#ifndef strike_message_suffix
static char strike_message_suffix[] = "!";
#endif
#ifndef strike_observer_prefix
static char strike_observer_prefix[] = "the ";
#endif
static char strike_player_resisted[] = "you resist the effect!";
static char strike_observer_resisted[] = " resists the effect!";
static char burned_item_status[] = "burned";
static char burst_item_status[] = "burst";
static char strike_wake_message[] = "it wakes up....";

/* Resolve an elemental strike on a creature: report the hit (sound 15)
   when the hero is the victim or can see it, turn a struck bystander
   against an acting hero, then roll damage — d(amount/7+1) plus the
   definition's bonus plus two — cut by the victim's resistance_kind
   effects (tripled for non-heroes, capped at 90%).  A struck hero may
   have a burnable pack item burned (definitions 0x26/0x4f/0x12/0x38/
   0x3e) or a burstable one burst (0x51/0x14/0x37/0x3d), each 34% per
   candidate.  Victims below zero hits die; sleepers wake; any kind-0x1a
   record is cleared. */
int resolve_strike_damage(qmajik_actor far *actor,
                          qmajik_pool_record far *source)
{
    qmajik_pool_record far *record;
    qmajik_item far *item;
    int resistance;
    register unsigned int definition;
    register int damage;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    shared_game_state.screen_cells[actor->row][actor->column].flags |=
        QMAJIK_TERRAIN_CHANGED;

    if (shared_game_state.hero == actor) {
        play_sound_effect(QMAJIK_SOUND_CRACKLE_RISING);
        strcpy(strike_message_buffer, strike_message_prefix);
        strcat(strike_message_buffer,
               strike_definitions[definition].name);
        strcat(strike_message_buffer, strike_player_suffix);
        write_message_line(strike_message_buffer);
        goto strike_message_done;
    }
    if (find_visible_actor(
                   shared_game_state.hero->row,
                   shared_game_state.hero->column,
                   actor->row, actor->column) != 0) {
        play_sound_effect(QMAJIK_SOUND_CRACKLE_RISING);
        strcpy(strike_message_buffer, strike_message_prefix);
        strcat(strike_message_buffer,
               strike_definitions[definition].name);
        strcat(strike_message_buffer, strike_observer_separator);
        strcat(strike_message_buffer, describe_related_owner(actor));
        strcat(strike_message_buffer, strike_message_suffix);
        write_message_line(strike_message_buffer);
    }

    if (shared_game_state.focus_actor != actor && actor->leader == 0 &&
        shared_game_state.focus_actor == shared_game_state.hero)
        actor->quarry = shared_game_state.focus_actor;

strike_message_done:
    resistance = count_effect_amount(
        actor, strike_definitions[definition].effect_kind);
    if (shared_game_state.hero != actor)
        resistance = resistance *
            QMAJIK_STRIKE_NONHERO_RESISTANCE_MULTIPLIER;
    resistance = resistance > QMAJIK_STRIKE_MAXIMUM_RESISTANCE_PERCENT
                     ? QMAJIK_STRIKE_MAXIMUM_RESISTANCE_PERCENT : resistance;

    damage = roll_dice_total(
        1, source->magnitude / QMAJIK_STRIKE_DAMAGE_DIE_DIVISOR + 1,
        strike_roll_bonus(&strike_definitions[definition]));
    damage += QMAJIK_STRIKE_BASE_DAMAGE;
    damage -= (damage * resistance) / QMAJIK_PERCENT_SCALE;
    damage = damage < 0 ? 0 : damage;

    if (damage == 0) {
        if (shared_game_state.hero == actor) {
            write_message_line(strike_player_resisted);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       actor->row, actor->column) != 0) {
            strcpy(strike_message_buffer, strike_observer_prefix);
            strcat(strike_message_buffer, describe_related_owner(actor));
            strcat(strike_message_buffer, strike_observer_resisted);
            write_message_line(strike_message_buffer);
        }
    }

    actor->stats->hit_points -= damage;
    if (shared_game_state.hero == actor)
        draw_hit_points(actor);

    if (shared_game_state.hero == actor) {
        if ((definition == QMAJIK_BURN_INVENTORY_STRIKE_A ||
             definition == QMAJIK_BURN_INVENTORY_STRIKE_B ||
             definition == QMAJIK_BURN_INVENTORY_STRIKE_C ||
             definition == QMAJIK_BURN_INVENTORY_STRIKE_D ||
             definition == QMAJIK_BURN_INVENTORY_STRIKE_E) &&
            random_below(QMAJIK_PERCENT_SCALE) < source->magnitude) {
            item = actor->inventory;
            while (item != 0) {
                if (strike_item_groups[item->item_class][item->kind].variants ==
                        burnable_kind_variants &&
                    random_below(QMAJIK_PERCENT_SCALE) <
                        QMAJIK_STRIKE_ITEM_DAMAGE_CHANCE) {
                    unlink_strike_item(actor, item, burned_item_status);
                    break;
                }
                item = item->next;
            }
        }

        if ((definition == QMAJIK_BURST_INVENTORY_STRIKE_A ||
             definition == QMAJIK_BURST_INVENTORY_STRIKE_B ||
             definition == QMAJIK_BURST_INVENTORY_STRIKE_C ||
             definition == QMAJIK_BURST_INVENTORY_STRIKE_D) &&
            random_below(QMAJIK_PERCENT_SCALE) < source->magnitude) {
            item = actor->inventory;
            while (item != 0) {
                if (strike_item_groups[item->item_class][item->kind].variants ==
                        burstable_kind_variants &&
                    random_below(QMAJIK_PERCENT_SCALE) <
                        QMAJIK_STRIKE_ITEM_DAMAGE_CHANCE) {
                    unlink_strike_item(actor, item, burst_item_status);
                    break;
                }
                item = item->next;
            }
        }
    }

    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }

    if ((actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
        set_record_state(actor, QMAJIK_CREATURE_HUNTING);
        if (find_visible_actor(
                shared_game_state.hero->row,
                shared_game_state.hero->column,
                actor->row, actor->column) != 0)
            write_message_line(strike_wake_message);
    }

    visible_actor_reaction(actor);
    if ((record = find_record_by_kind(
             actor->effects, QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(actor, record);
    return 0;
}

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#undef burstable_kind_variants
#undef burnable_kind_variants
#undef strike_item_groups
#undef strike_definitions
#endif

#undef strike_roll_bonus
