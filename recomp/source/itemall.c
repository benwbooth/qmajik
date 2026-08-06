#define QMAJIK_TURBO_CALL_HEADER "itmcall.h"
#include "qapi.h"
#include "qconst.h"
#include "gstate.h"
#include "legacyio.h"
/* Original item, effect, projectile, and line-movement translation unit. */


extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
enum item_shared_data_address {
    QMAJIK_ITEM_MESSAGE_BUFFER_DGROUP_ADDRESS = 20239
};


#include "crftkind.h"

extern char message_move_where[];
#define craft_location_prompt (message_move_where + 5)
int craft_kind_types[QMAJIK_CRAFT_KIND_COUNT] =
    QMAJIK_CRAFT_KIND_INITIALIZER;

/* ===== Begin inlined source: strkitem.c ===== */
/* Original inventory unlink and strike-damage translation unit. */

/* ===== Begin inlined source: itemdrop.c ===== */
#include "qapi.h"
#include "actors.h"
#include "itemfar.h"
#include "itemshr.h"
/* Inventory-node unlink and status report recovered from MAJIK.EXE. */

#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
                                    QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))

char inventory_status_format[] = "A %s in your pack is %s";

/* Unlink an item from its owner's pack, report what happened to it
   ("A <kind> in your pack is <status>"), clear its position, and hand
   it to remove_actor_record. */
int unlink_inventory_node(qmajik_actor far *owner,
                          qmajik_item far *node,
                          char far *status_text)
{
    if (owner->inventory == node)
        owner->inventory = node->next;
    if (node->previous != 0)
        node->previous->next = node->next;
    if (node->next != 0)
        node->next->previous = node->previous;

    node->previous = 0;
    node->next = 0;
    sprintf(shared_message_buffer, inventory_status_format,
            definition_groups[node->item_class][node->kind].name,
            status_text);
    write_message_line(shared_message_buffer);
    node->row = 0;
    node->column = 0;
    remove_actor_record(node, 0);
    return 0;
}

#undef definition_groups
/* ===== End inlined source: itemdrop.c ===== */
/* ===== Begin inlined source: strikdmg.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "itemshr.h"
#include "itemfar.h"
/* Definition-driven strike damage and actor cleanup recovered from MAJIK.EXE. */

enum strike_data_offset {
    STRIKE_BURNABLE_VARIANTS_OFFSET = 9846,
    STRIKE_BURSTABLE_VARIANTS_OFFSET = 10869
};

/* The word at +25 is the flat damage bonus for strike definitions. */
#define strike_roll_bonus(definition) \
    (*(int far *)((definition)->expiry_parameters))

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
#define unlink_strike_item(actor, item, status)                         \
    unlink_inventory_node((actor), (item), (status))

char strike_message_prefix[] = "a";
char strike_player_suffix[] = " hits you!";
char strike_observer_separator[] = " hits the ";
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
        strcpy(shared_message_buffer, strike_message_prefix);
        strcat(shared_message_buffer,
               strike_definitions[definition].name);
        strcat(shared_message_buffer, strike_player_suffix);
        write_message_line(shared_message_buffer);
        goto strike_message_done;
    }
    if (find_visible_actor(
                   shared_game_state.hero->row,
                   shared_game_state.hero->column,
                   actor->row, actor->column) != 0) {
        play_sound_effect(QMAJIK_SOUND_CRACKLE_RISING);
        strcpy(shared_message_buffer, strike_message_prefix);
        strcat(shared_message_buffer,
               strike_definitions[definition].name);
        strcat(shared_message_buffer, strike_observer_separator);
        strcat(shared_message_buffer, describe_related_owner(actor));
        strcat(shared_message_buffer, strike_player_suffix + 9);
        write_message_line(shared_message_buffer);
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
            strcpy(shared_message_buffer, strike_observer_separator + 6);
            strcat(shared_message_buffer, describe_related_owner(actor));
            strcat(shared_message_buffer, strike_observer_resisted);
            write_message_line(shared_message_buffer);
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

#undef burstable_kind_variants
#undef burnable_kind_variants
#undef strike_item_groups
#undef strike_definitions

#undef strike_roll_bonus
/* ===== End inlined source: strikdmg.c ===== */
/* ===== End inlined source: strkitem.c ===== */

/* ===== Begin inlined source: applydef.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "itemshr.h"
/* Definition-driven actor-effect application recovered from MAJIK.EXE. */

enum definition_event_kind {
    DEFINITION_COUNTDOWN_EVENT = 174,
    DEFINITION_REMOVAL_EVENT = 142
};

extern unsigned char master_variant_table_end;
#define apply_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - \
                                      QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))

char apply_player_prefix[] = "you are ";
char apply_observer_suffix[] = " is ";

/* Apply an effect definition to a creature: stack the amount onto an
   existing record of the same kind, or create a fresh one (with a
   kind-0x49 companion carrying the definition index) — flag-style
   definitions (0x4000/0x8000) set state or mode bits instead of a
   magnitude.  Unless suppressed (bit 8), an expiry event is scheduled
   at duration_scale * amount ticks (0xae repeats, 0x8e removes), and
   the condition text is reported to whoever can see it. */
int apply_definition_effect(qmajik_actor far *actor,
                            qmajik_pool_record far *source)
{
    qmajik_actor far *cursor;
    qmajik_pool_record far *record;
    qmajik_pool_record far *secondary;
    int record_strength;
    int tag_value;
    register unsigned int definition;
    register int amount;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0 || source->flags == QMAJIK_RECORD_FREED)
        return 1;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    record = 0;

    if ((apply_definitions[definition].flags &
         QMAJIK_DEFINITION_UNIQUE) != 0) {
        record = find_record_by_kind(
            actor->effects, apply_definitions[definition].effect_kind);
        if (record != 0)
            return 0;
    }

    if ((apply_definitions[definition].flags &
         QMAJIK_DEFINITION_INVALIDATES_ACTORS) != 0) {
        cursor = shared_game_state.creature_list;
        while (cursor != 0) {
            shared_game_state.screen_cells[cursor->row][cursor->column]
                .flags |= QMAJIK_TERRAIN_CHANGED;
            cursor = cursor->next;
        }
    }

    if ((apply_definitions[definition].flags &
         QMAJIK_DEFINITION_STACKS_AMOUNT) != 0)
        record = find_record_by_kind(
            actor->effects, apply_definitions[definition].effect_kind);

    amount = source->magnitude;
    amount = (apply_definitions[definition].flags &
              QMAJIK_DEFINITION_REDUCES_AMOUNT) != 0
                 ? amount / QMAJIK_DEFINITION_REDUCTION_DIVISOR +
                       QMAJIK_DEFINITION_REDUCTION_BASE
                 : amount;
    amount = (apply_definitions[definition].flags &
              QMAJIK_DEFINITION_QUADRUPLES_AMOUNT) != 0
                 ? amount * QMAJIK_DEFINITION_QUADRUPLE_MULTIPLIER
                 : amount;
    amount = (apply_definitions[definition].flags &
              QMAJIK_DEFINITION_NEGATES_AMOUNT) != 0
                 ? amount * -1
                 : amount;

    if (record != 0) {
        record->magnitude += amount;
    } else {
        if ((apply_definitions[definition].flags &
             QMAJIK_DEFINITION_MODIFIES_STATE) != 0) {
            actor->state_flags |= apply_definitions[definition].clear_mask;
            tag_value = 0;
        } else if ((apply_definitions[definition].flags & QMAJIK_DEFINITION_MODIFIES_MODES) != 0) {
            actor->modes |= apply_definitions[definition].clear_mask;
            tag_value = 0;
        } else {
            tag_value = apply_definitions[definition].clear_mask;
        }

        record_strength =
            (apply_definitions[definition].flags &
             QMAJIK_DEFINITION_ZEROES_STRENGTH) == 0
                ? apply_definitions[definition].strength
                : 0;

        record = prepend_effect_record(
            actor, apply_definitions[definition].effect_kind,
            record_strength, amount, tag_value,
            QMAJIK_ACTION_CREATED_RECORD_HANDLER(
                &apply_definitions[definition]));
        secondary = make_record(
            QMAJIK_EFFECT_TIMED_HERO_MARKER, 0, definition, 0, 0);
        insert_node_after(record, secondary);
        record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
    }

    if ((source->flags & QMAJIK_RECORD_SUPPRESSES_EVENT) == 0 &&
        (apply_definitions[definition].flags &
         QMAJIK_DEFINITION_SUPPRESSES_EVENT) == 0) {
        if ((apply_definitions[definition].flags &
             QMAJIK_DEFINITION_STACKS_AMOUNT) != 0) {
            create_event_record(
                0, actor, (void far *)0, record,
                QMAJIK_ACTION_DURATION_SCALE(
                    &apply_definitions[definition]) *
                    source->magnitude,
                DEFINITION_COUNTDOWN_EVENT, amount);
        } else {
            create_event_record(
                0, actor, (void far *)0, record,
                QMAJIK_ACTION_DURATION_SCALE(
                    &apply_definitions[definition]) *
                    source->magnitude,
                DEFINITION_REMOVAL_EVENT, 0);
        }
    }

    if (shared_game_state.hero == actor) {
        if (apply_definitions[definition].gone_text != 0) {
            strcpy(shared_message_buffer, apply_player_prefix);
            strcat(shared_message_buffer,
                   apply_definitions[definition].gone_text);
            write_message_line(shared_message_buffer);
        }
    } else if (apply_definitions[definition].gone_text != 0 &&
               find_visible_actor(
                   shared_game_state.hero->row,
                   shared_game_state.hero->column,
                   actor->row, actor->column) != 0) {
        strcpy(shared_message_buffer, strike_observer_separator + 6);
        strcat(shared_message_buffer, describe_related_owner(actor));
        strcat(shared_message_buffer, apply_observer_suffix);
        strcat(shared_message_buffer,
               apply_definitions[definition].gone_text);
        write_message_line(shared_message_buffer);
    }
    return 0;
}

#undef apply_definitions
/* ===== End inlined source: applydef.c ===== */
#undef hero

/* ===== Begin inlined source: effecttm.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "itemshr.h"
/* Timed-effect countdown recovered from MAJIK.EXE. */

/* Game-state block view; only the hero pointer is used. */
#define actor_state_record \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table[];

char no_longer_message[] = "you are no longer as ";

/* Count a timed effect down by the given amount.  While it still runs
   on the hero and its companion record is a hero effect (kind 0x49),
   reprint the fading condition from the master variant table (+0x1b of
   the 33-byte entry); at exactly zero remove the effect.  Freed records
   (flags 0x80) and gone actors are skipped. */
int update_timed_effect(qmajik_actor far *actor,
                        qmajik_pool_record far *effect, int amount)
{
    qmajik_pool_record far *companion;

    if (effect->flags != QMAJIK_RECORD_FREED) {
        if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0) {
            effect->magnitude -= amount;
            if (effect->magnitude != 0 &&
                actor_state_record.hero == actor) {
                if ((companion = effect->next) != 0 &&
                    companion->kind == QMAJIK_EFFECT_TIMED_HERO_MARKER) {
                    strcpy(shared_message_buffer, no_longer_message);
                    strcat(
                        shared_message_buffer,
                        *(char far * far *)(
                            master_variant_table +
                            companion->magnitude *
                                QMAJIK_ACTION_DEFINITION_BYTES +
                            QMAJIK_ACTION_GONE_TEXT_OFFSET));
                    write_message_line(shared_message_buffer);
                }
            }
            if (effect->magnitude == 0)
                detach_and_free_effect(actor, effect);
        }
    }
    return 1;
}

#undef actor_state_record
/* ===== End inlined source: effecttm.c ===== */

#define effect_message_buffer \
    ((char near *)QMAJIK_ITEM_MESSAGE_BUFFER_DGROUP_ADDRESS)
/* ===== Begin inlined source: effapply.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "itemshr.h"
/* Definition-driven actor effect removal recovered from MAJIK.EXE. */

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
#define effect_actor_groups \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))
#define effect_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - \
                                      QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))


/* Unwind an applied definition from the creature standing on the
   source's square: countdown definitions (flag 2) pay the amount off
   and report the fading condition; exact-match effects are removed
   along with their flagged group.  Once no record of the kind remains,
   flag 0x4000 definitions repair the state byte and flag 0x8000 ones
   the mode byte through the actor flag mask. */
int apply_actor_effect(qmajik_item far *source,
                       qmajik_pool_record far *action)
{
    qmajik_pool_record far *effect;
    qmajik_actor far *actor;
    qmajik_actor far *cursor;
    register unsigned int definition;
    register int amount;

    if (action->flags == QMAJIK_RECORD_FREED)
        return 1;

    actor = effect_actor_groups[
        shared_game_state.grid[source->row][source->column].creature];
    if (actor == 0)
        return 1;
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    amount = action->magnitude;
    amount = (effect_definitions[definition].flags &
              QMAJIK_DEFINITION_REDUCES_AMOUNT) != 0
                 ? amount / QMAJIK_DEFINITION_REDUCTION_DIVISOR +
                       QMAJIK_DEFINITION_REDUCTION_BASE
                 : amount;
    amount = (effect_definitions[definition].flags &
              QMAJIK_DEFINITION_QUADRUPLES_AMOUNT) != 0
                 ? amount << QMAJIK_DEFINITION_QUADRUPLE_SHIFT
                 : amount;
    amount = (effect_definitions[definition].flags &
              QMAJIK_DEFINITION_NEGATES_AMOUNT) != 0
                 ? amount * -1
                 : amount;

    if ((effect_definitions[definition].flags &
         QMAJIK_DEFINITION_INVALIDATES_ACTORS) != 0) {
        cursor = shared_game_state.creature_list;
        while (cursor != 0) {
            shared_game_state.screen_cells[cursor->row][cursor->column]
                .flags |= QMAJIK_TERRAIN_CHANGED;
            cursor = cursor->next;
        }
    }
    if ((effect_definitions[definition].flags &
         QMAJIK_DEFINITION_INVALIDATES_TERRAIN) != 0)
        mark_terrain_grid();

    effect = find_record_by_kind(
        actor->effects, effect_definitions[definition].effect_kind);
    while (effect != 0) {
        if ((effect_definitions[definition].flags &
             QMAJIK_DEFINITION_STACKS_AMOUNT) != 0) {
            effect->magnitude -= amount;
            if (effect->magnitude == 0)
                goto remove_effect;
            if (shared_game_state.hero == actor) {
                strcpy(shared_message_buffer, no_longer_message);
                strcat(shared_message_buffer,
                       effect_definitions[definition].gone_text);
                write_message_line(shared_message_buffer);
            }
            goto repair_actor_flags;
        }

        if (effect->magnitude == amount) {
            while (effect->previous != 0 &&
                   (effect->previous->flags &
                    QMAJIK_RECORD_RUN_CONTINUES) != 0)
                effect = effect->previous;
remove_effect:
            detach_and_free_effect(actor, effect);
            goto repair_actor_flags;
        }
        effect = find_record_by_kind(
            effect->next, effect_definitions[definition].effect_kind);
    }
    return 0;

repair_actor_flags:
    if ((effect_definitions[definition].flags &
         QMAJIK_DEFINITION_MODIFIES_STATE) != 0 &&
        find_record_by_kind(
            actor->effects,
            effect_definitions[definition].effect_kind) == 0)
        actor->state_flags &=
            ~(unsigned char)effect_definitions[definition].clear_mask;

    if ((effect_definitions[definition].flags & QMAJIK_DEFINITION_MODIFIES_MODES) != 0 &&
        find_record_by_kind(
            actor->effects,
            effect_definitions[definition].effect_kind) == 0)
        actor->modes &=
            ~(unsigned char)effect_definitions[definition].clear_mask;
    return 0;
}


#undef effect_definitions
#undef effect_actor_groups
/* ===== End inlined source: effapply.c ===== */
#undef effect_message_buffer

#define attach_record_to_actor apply_definition_effect
/* ===== Begin inlined source: actatt.c ===== */
#include "qapi.h"
#include "actors.h"
/* Actor attachment creation recovered from MAJIK.EXE. */


/* Build a bare effect record of the given kind whose magnitude is the
   creature's level, apply it to the creature (attach_record_to_actor is
   apply_definition_effect in the item TU), then free it again.  Gone
   creatures (state 0x80) are skipped. */
int create_actor_attachment(qmajik_actor far *actor, int kind)
{
    void far *record;

    if (actor->state_flags & QMAJIK_CREATURE_GONE)
        return 1;

    record = make_record(kind, 0,
                                actor->level, 0, 0);
    attach_record_to_actor(actor, record);
    free_record_chain(record);
    return 0;
}
/* ===== End inlined source: actatt.c ===== */
#undef attach_record_to_actor

/* ===== Begin inlined source: hazrevl.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Hidden-hazard glyph reveal recovered from MAJIK.EXE. */

enum hazard_reveal_display_rule {
    HAZARD_REVEAL_VIEW_BORDER = 1
};

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
#define reveal_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define reveal_definitions \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
                                    QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define reveal_row_scale \
    (*(unsigned int far *)(&video_class + QMAJIK_DISPLAY_ROW_SCALE_OFFSET))
#define reveal_column_scale \
    (*(unsigned int far *)(&video_class + \
                           QMAJIK_DISPLAY_COLUMN_SCALE_OFFSET))

/* Reveal a hidden hazard on the square: find the floor record with a
   kind-0x8085 effect but no kind-0x55 concealment, put its kind's
   ground glyph on the screen grid, and draw it when the square is in
   view (otherwise mark the cell changed).  The record far pointer in
   the first two words is unused. */
int reveal_hidden_hazard(int record_offset, int record_segment,
                         register int row, register int column)
{
    qmajik_item far *record;

    record = reveal_cell_heads[
        shared_game_state.grid[row][column].floor_list];
    while (record != 0) {
        if (find_record_by_kind(
                record->effects, QMAJIK_EFFECT_CONCEALED_ITEM) == 0 &&
            find_record_by_kind(
                record->effects, QMAJIK_HIDDEN_HAZARD_MARKER) != 0) {
            shared_game_state.screen_cells[row][column].glyph =
                reveal_definitions[record->item_class][record->kind].glyph;
            if (position_is_in_view(row, column) != 0) {
                moveto(
                    (row - shared_game_state.view_top +
                     HAZARD_REVEAL_VIEW_BORDER) *
                        reveal_row_scale,
                    (column - shared_game_state.view_left +
                     HAZARD_REVEAL_VIEW_BORDER) *
                        reveal_column_scale);
                shared_game_state.glyph_echo.bytes[0] =
                    shared_game_state.screen_cells[row][column].glyph;
                draw_game_text(0, shared_game_state.glyph_echo.bytes);
            } else {
                shared_game_state.screen_cells[row][column].flags |=
                    QMAJIK_TERRAIN_CHANGED;
            }
            return 0;
        }
        record = record->next;
    }
    return 1;
}


#undef reveal_column_scale
#undef reveal_row_scale
#undef reveal_definitions
#undef reveal_cell_heads
/* ===== End inlined source: hazrevl.c ===== */
/* ===== Begin inlined source: hazclear.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Hazard-record neutralization and cell redraw recovered from MAJIK.EXE. */

enum hazard_display_rule {
    HAZARD_VIEW_BORDER = 1
};

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
#define hazard_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define hazard_definitions \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
                                    QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define hazard_row_scale \
    (*(unsigned int far *)(&video_class + QMAJIK_DISPLAY_ROW_SCALE_OFFSET))
#define hazard_column_scale \
    (*(unsigned int far *)(&video_class + \
                           QMAJIK_DISPLAY_COLUMN_SCALE_OFFSET))

/* Disarm the hazard on the square: find the floor record whose kind
   glyph is '^' or that carries a kind-0x56 effect, retarget its
   kind-0x42 record's handler to 0x79, wipe its kind-0x55 concealment
   record, then redraw the square (immediately when in view, otherwise
   just marked changed).  The record far pointer in the first two words
   is unused. */
int clear_map_hazard(int record_offset, int record_segment,
                     register int row, register int column)
{
    qmajik_item far *record;
    qmajik_pool_record far *found;

    record = hazard_cell_heads[
        shared_game_state.grid[row][column].floor_list];
    while (record != 0) {
        if (hazard_definitions[record->item_class][record->kind].glyph == '^' ||
            find_record_by_kind(record->effects, QMAJIK_EFFECT_HAZARD) != 0) {
            if ((found = find_record_by_kind(
                     record->effects, QMAJIK_EFFECT_HAZARD_TRIGGER)) != 0)
                found->handler = QMAJIK_HAZARD_DISARMED_HANDLER;

            found = find_record_by_kind(
                record->effects, QMAJIK_EFFECT_CONCEALED_ITEM);
            if (found != 0) {
                found->kind = QMAJIK_EFFECT_NONE;
                found->tag = QMAJIK_TAG_NONE;
            }

            shared_game_state.screen_cells[row][column].glyph =
                map_cell_glyph(row, column) & QMAJIK_LOW_BYTE_MASK;
            if (position_is_in_view(row, column) != 0) {
                moveto(
                    (row - shared_game_state.view_top + HAZARD_VIEW_BORDER) *
                        hazard_row_scale,
                    (column - shared_game_state.view_left +
                     HAZARD_VIEW_BORDER) *
                        hazard_column_scale);
                shared_game_state.glyph_echo.bytes[0] =
                    shared_game_state.screen_cells[row][column].glyph;
                draw_game_text(0, shared_game_state.glyph_echo.bytes);
            }
            shared_game_state.screen_cells[row][column].flags |=
                QMAJIK_TERRAIN_CHANGED;
            return 0;
        }
        record = record->next;
    }
    return 1;
}


#undef hazard_column_scale
#undef hazard_row_scale
#undef hazard_definitions
#undef hazard_cell_heads
/* ===== End inlined source: hazclear.c ===== */
/* ===== Begin inlined source: splitrec.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Definition-scaled record splitting recovered from MAJIK.EXE. */

extern unsigned char master_variant_table_end;
#define split_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - \
                                      QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))

/* Burst a source record into several bounded areas at the square: the
   main burst (kind 0x803e for source 0x804f, 0x803d for 0x8051, else
   0x803f) covers amount/divisor squares, then half-sized 0x802a and
   0x801f bursts follow, plus a kind-specific extra (0x8020 for 0x804f,
   0x8014 for 0x8051).  The scratch record is freed and the view around
   the hero refreshed. */
int split_source_records(qmajik_pool_record far *source,
                         int row, int column)
{
    qmajik_pool_record far *record;
    register int count;
    register unsigned int source_kind;

    play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
    source_kind = source->kind;
    count = source->magnitude /
            split_definitions[
                source_kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                .amount_divisor;

    if (source_kind == QMAJIK_AREA_BURST_KIND(
                           QMAJIK_AREA_BURST_SOURCE_A_INDEX))
        record = make_record(
            QMAJIK_AREA_BURST_KIND(QMAJIK_AREA_BURST_PRIMARY_A_INDEX),
            0, source->magnitude, 0, 0);
    else if (source_kind == QMAJIK_AREA_BURST_KIND(
                                QMAJIK_AREA_BURST_SOURCE_B_INDEX))
        record = make_record(
            QMAJIK_AREA_BURST_KIND(QMAJIK_AREA_BURST_PRIMARY_B_INDEX),
            0, source->magnitude, 0, 0);
    else
        record = make_record(
            QMAJIK_AREA_BURST_KIND(QMAJIK_AREA_BURST_PRIMARY_C_INDEX),
            0, source->magnitude, 0, 0);

    apply_bounded_area(record, count, row, column);
    record->magnitude =
        source->magnitude / QMAJIK_AREA_BURST_HALF_DIVISOR +
        QMAJIK_AREA_BURST_BASE_MAGNITUDE;
    record->kind = QMAJIK_AREA_BURST_KIND(
        QMAJIK_AREA_BURST_SECONDARY_A_INDEX);
    apply_bounded_area(
        record, count / QMAJIK_AREA_BURST_HALF_DIVISOR +
                    QMAJIK_AREA_BURST_BASE_MAGNITUDE,
        row, column);
    record->kind = QMAJIK_AREA_BURST_KIND(
        QMAJIK_AREA_BURST_SECONDARY_B_INDEX);
    apply_bounded_area(
        record, count / QMAJIK_AREA_BURST_HALF_DIVISOR +
                    QMAJIK_AREA_BURST_BASE_MAGNITUDE,
        row, column);

    if (source_kind == QMAJIK_AREA_BURST_KIND(
                           QMAJIK_AREA_BURST_SOURCE_A_INDEX)) {
        record->kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_EXTRA_A_INDEX);
        apply_bounded_area(
            record, count / QMAJIK_AREA_BURST_SMALL_DIVISOR +
                        QMAJIK_AREA_BURST_BASE_MAGNITUDE,
            row, column);
    } else if (source_kind == QMAJIK_AREA_BURST_KIND(
                                QMAJIK_AREA_BURST_SOURCE_B_INDEX)) {
        record->kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_EXTRA_B_INDEX);
        apply_bounded_area(
            record, count / QMAJIK_AREA_BURST_HALF_DIVISOR +
                        QMAJIK_AREA_BURST_BASE_MAGNITUDE,
            row, column);
    }

    free_record_chain(record);
    refresh_actor_view_edges(shared_game_state.hero);
    return 1;
}


#undef split_definitions
/* ===== End inlined source: splitrec.c ===== */

/* ===== Begin inlined source: leveluse.c ===== */
#include "qapi.h"
#include "items.h"
#include "itemshr.h"
/* Level-gated item identification recovered from MAJIK.EXE. */

enum item_identification_rule {
    ITEM_IDENTIFICATION_LEVEL_MARGIN = 1
};

static char level_rejected_text[] = "item is too high level";

/* Identify an item when the effect's level reaches one below the
   item's level: set the identified flag (0x2) and name the item;
   otherwise report it as too high level. */
int identify_item_by_level(qmajik_item far *item,
                           qmajik_pool_record far *source)
{
    if (source->magnitude >=
        item->level - ITEM_IDENTIFICATION_LEVEL_MARGIN) {
        item->flags |= QMAJIK_ITEM_IDENTIFIED;
        strcpy(shared_message_buffer, strike_message_prefix);
        strcat(shared_message_buffer, format_item_display_name(item));
        write_message_line(shared_message_buffer);
    } else {
        write_message_line(level_rejected_text);
    }
    return 1;
}
/* ===== End inlined source: leveluse.c ===== */

#define positioned_record item_positioned_record
#define allocated_words item_allocated_words
#define target_detail item_target_detail
#define targeted_record item_targeted_record
#define value_record item_value_record
#define guarded_record item_guarded_record
/* ===== Begin inlined source: itemfail.c ===== */
/* Item-action dispatch that reports failure to its definition handler. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_ITEM_SYSTEM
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
/* ===== End inlined source: itemfail.c ===== */
#undef guarded_record
#undef value_record
#undef targeted_record
#undef target_detail
#undef allocated_words
#undef positioned_record

/* ===== Begin inlined source: cellscan.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor-cell linked-object scan recovered from MAJIK.EXE. */

/* Creature record (49 bytes, see recomp/NAMING.md). */
extern unsigned char floor_list_table;
#define object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)

/* Scan the items lying on the creature's square: a kind-0x82 effect
   fires accumulate_record_value, a kind-0x93 effect fires
   update_active_record_value; with neither present the creature's 0x40
   mode bit is cleared. */
int scan_actor_cell_objects(qmajik_actor far *actor)
{
    qmajik_item far *node;

    node = object_lists[
        shared_game_state.grid[actor->row][actor->column].floor_list];
    while (node != 0) {
        if (find_record_by_kind(
                node->effects, QMAJIK_EFFECT_CELL_VALUE) != 0) {
            accumulate_record_value(actor, (void far *)0);
            return 0;
        }
        if (find_record_by_kind(
                node->effects, QMAJIK_EFFECT_ACTIVE_CELL_VALUE) != 0) {
            update_active_record_value(actor, (void far *)0);
            return 0;
        }
        node = node->next;
    }
    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_6_MASK;
    return 1;
}


#undef object_lists
/* ===== End inlined source: cellscan.c ===== */

/* ===== Begin inlined source: pitturn.c ===== */
/* Segment-0x2f51 copy of the shared far-call helpers (gamewrap.c), recovered from MAJIK.EXE. */
/* Pit-turn handler that charges the held actor a move. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_ITEM_SYSTEM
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
/* ===== End inlined source: pitturn.c ===== */

#define apply_combat_record apply_definition_effect
/* ===== Begin inlined source: combatfx.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Escalating pit-trap damage and reinforcement recovered from MAJIK.EXE. */

extern unsigned char floor_list_table;
#define floor_record_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)


char pit_avoided_message[] = "you avoid a pit trap";
char pit_fall_message[] = "you fall into a pit!";
char pit_spikes_message[] = "you hit spikes at the bottom!";
char pit_stun_message[] = "you are stunned";
char pit_poison_message[] = "the spikes were poisoned!";
char pit_boulder_message[] = "a boulder falls on your head!";
char pit_keeper_message[] = "the trapkeeper arrives!";

/* Resolve a pit trap: an avoidance roll (percentile plus the source's
   amount against the dexterity-adjusting effect total) may skip it all;
   otherwise the trap record's level word deals escalating harm — the
   fall, then threshold-gated spikes, stun, poison, and boulder damage;
   past the final threshold a trapkeeper spawns beside the victim,
   fixed on the hero and linked into the creature list. */
int apply_pit_trap(qmajik_actor far *victim,
                   qmajik_pool_record far *source_effect)
{
    qmajik_actor far *trapkeeper_chain_tail;
    qmajik_actor far *trapkeeper;
    qmajik_item far *pit_trap;
    qmajik_pool_record far *stun_effect;
    int far *spawn_row_pointer;
    int far *spawn_column_pointer;
    int spawn_row;
    int spawn_column;
    register int trap_level;

    if (rand() % QMAJIK_PERCENT_ROLL_FACES + source_effect->magnitude <
        total_actor_effect(victim, QMAJIK_TAG_DEXTERITY,
                           victim->stats->base_stats[
                               QMAJIK_AGILITY_BASE_STAT_INDEX])) {
        write_message_line(pit_avoided_message);
        return 0;
    }

    pit_trap = floor_record_heads[
        shared_game_state.grid[victim->row][victim->column].floor_list];
    trap_level = pit_trap->level;
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    write_message_line(pit_fall_message);
    victim->stats->hit_points -= trap_level;

    if (victim->stats->hit_points < 0) {
        destroy_actor(victim);
        return 0;
    }

    victim->modes |= QMAJIK_CREATURE_HELD;
    create_event_record(0, victim, (void far *)0, (void far *)0,
                        trap_level * QMAJIK_PIT_HOLD_TURNS_PER_LEVEL,
                        QMAJIK_PIT_RELEASE_HANDLER,
                        QMAJIK_CREATURE_HELD);

    if (trap_level < QMAJIK_PIT_SPIKE_THRESHOLD)
        return 1;
    if (trap_level > QMAJIK_PIT_SPIKE_THRESHOLD) {
        write_message_line(pit_spikes_message);
        victim->stats->hit_points -= trap_level;
        if (victim->stats->hit_points < 0) {
            destroy_actor(victim);
            return 1;
        }
    }

    if (trap_level > QMAJIK_PIT_STUN_THRESHOLD) {
        write_message_line(pit_stun_message);
        stun_effect = make_record(
            QMAJIK_MASTER_VARIANT_MARK | QMAJIK_PIT_STUN_DEFINITION,
            0, trap_level, 0, 0);
        apply_combat_record(victim, stun_effect);
        free_record_chain(stun_effect);
    }

    if (trap_level > QMAJIK_PIT_POISON_THRESHOLD) {
        write_message_line(pit_poison_message);
        apply_poison(victim, source_effect);
    }

    if (trap_level > QMAJIK_PIT_BOULDER_THRESHOLD) {
        write_message_line(pit_boulder_message);
        victim->stats->hit_points -= trap_level;
        if (victim->stats->hit_points < 0) {
            destroy_actor(victim);
            return 0;
        }
    }

    if (trap_level <= QMAJIK_PIT_KEEPER_THRESHOLD)
        return 0;

    write_message_line(pit_keeper_message);
    spawn_row_pointer = &spawn_row;
    spawn_column_pointer = &spawn_column;
    *spawn_row_pointer = victim->row;
    *spawn_column_pointer = victim->column;

    trapkeeper = 0;
    while (trapkeeper == 0) {
        trapkeeper = create_creature(
            random_below(QMAJIK_CREATURE_KIND_COUNT) -
                QMAJIK_RANDOM_RESULT_BASE,
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE, trap_level);
    }

    trapkeeper->quarry = shared_game_state.hero;
    set_record_state(trapkeeper, QMAJIK_STATE_START_HUNTING);
    trapkeeper->stored_moves =
        shared_game_state.game_clock + QMAJIK_SCHEDULE_NEXT_TURN;
    find_open_position(spawn_row_pointer, spawn_column_pointer);
    place_cell_payload(*spawn_row_pointer, *spawn_column_pointer,
                       trapkeeper);

    trapkeeper_chain_tail = trapkeeper;
    while (trapkeeper_chain_tail->next != 0)
        trapkeeper_chain_tail = trapkeeper_chain_tail->next;
    trapkeeper_chain_tail->next = shared_game_state.creature_list;
    if (shared_game_state.creature_list != 0)
        trapkeeper_chain_tail->next->previous = trapkeeper_chain_tail;
    shared_game_state.creature_list = trapkeeper;
    return 0;
}

#undef floor_record_heads
/* ===== End inlined source: combatfx.c ===== */
#undef apply_combat_record
#undef hero

/* ===== Begin inlined source: webturn.c ===== */
/* Segment-0x2f51 copy of the shared action/selection routines (actutil.c), recovered from MAJIK.EXE. */
/* Webbed-turn handler and movement charge. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_ITEM_SYSTEM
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
/* ===== End inlined source: webturn.c ===== */

/* ===== Begin inlined source: webtrap.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "itemshr.h"
/* Actor interaction with a web field recovered from MAJIK.EXE. */

enum web_escape_rule {
    WEB_STRENGTH_AMOUNT_DIVISOR = 6,
    WEB_ESCAPE_THRESHOLD = 17,
    WEB_HOLD_TICKS_PER_LEVEL = 50,
    WEB_RELEASE_EVENT_KIND = 150
};

extern unsigned char floor_list_table;
#define web_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)

char web_escape_self[] = "you rip through the web!";
char web_escape_actor[] = " it rips through the web!";
char web_stuck_self[] = "you stick to the web!";
char web_stuck_format[] = "the %s is stuck to the web";

/* Entangle a creature in a web: the 0x406-boosted first base stat,
   less amount/6, over 17 rips through; otherwise the creature is held
   (mode 0x40) for the web record's level times fifty ticks (an event
   of kind 0x96 releases it).  Messages go to the hero or a watching
   hero. */
int apply_web_to_actor(qmajik_actor far *actor,
                       qmajik_pool_record far *source)
{
    qmajik_item far *web;

    if (total_actor_effect(
            actor, QMAJIK_TAG_STRENGTH,
            actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]) -
            source->magnitude / WEB_STRENGTH_AMOUNT_DIVISOR >
        WEB_ESCAPE_THRESHOLD) {
        if (shared_game_state.hero == actor) {
            write_message_line(web_escape_self);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       actor->row, actor->column) != 0L) {
            write_message_line(web_escape_actor);
        }
    } else {
        web = web_cell_heads[
            shared_game_state.grid[actor->row][actor->column].floor_list];
        if (shared_game_state.hero == actor) {
            write_message_line(web_stuck_self);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       actor->row, actor->column) != 0L) {
            sprintf(shared_message_buffer, web_stuck_format,
                    describe_related_owner(actor));
            write_message_line(shared_message_buffer);
        }
        actor->modes |= QMAJIK_CREATURE_HELD;
        create_event_record(0, actor, (void far *)0, (void far *)0,
                            web->level * WEB_HOLD_TICKS_PER_LEVEL,
                            WEB_RELEASE_EVENT_KIND,
                            QMAJIK_CREATURE_HELD);
    }
    return 0;
}


#undef web_cell_heads
/* ===== End inlined source: webtrap.c ===== */
/* ===== Begin inlined source: cellmake.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Empty-cell item creation and occupant notification recovered from MAJIK.EXE. */

enum empty_cell_item_rule {
    EMPTY_CELL_ITEM_CLASS = 8,
    EMPTY_CELL_ITEM_KIND = 0,
    EMPTY_CELL_ITEM_VARIANT = 1,
    EMPTY_CELL_HERO_LIST_SLOT = 24,
    EMPTY_CELL_OTHER_LIST_SLOT = 21
};

extern unsigned char floor_list_table;
#define cellmake_item_groups \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define cellmake_actor_groups \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))

/* Create a class-8 item at the square unless one carrying a kind-0x93
   effect already lies there (list index 0x18 when the hero is acting,
   0x15 otherwise), then run the new item's 0x45e records for an acting
   occupant and its 0x3f1 (arrival) records for any occupant. */
int create_item_in_empty_cell(qmajik_pool_record far *source,
                              int row, int column)
{
    qmajik_item far *item;
    qmajik_actor far *actor;

    item = cellmake_item_groups[
        shared_game_state.grid[row][column].floor_list];
    while (item != 0) {
        if (find_record_by_kind(
                item->effects, QMAJIK_EFFECT_ACTIVE_CELL_VALUE) != 0)
            return 0;
        item = item->next;
    }

    if (shared_game_state.focus_actor == shared_game_state.hero) {
        item = manufacture_item(
            EMPTY_CELL_ITEM_CLASS, EMPTY_CELL_ITEM_KIND,
            EMPTY_CELL_ITEM_VARIANT, source->magnitude,
            QMAJIK_RANDOM_CHOICE, EMPTY_CELL_HERO_LIST_SLOT);
    } else {
        item = manufacture_item(
            EMPTY_CELL_ITEM_CLASS, EMPTY_CELL_ITEM_KIND,
            EMPTY_CELL_ITEM_VARIANT, source->magnitude,
            QMAJIK_RANDOM_CHOICE, EMPTY_CELL_OTHER_LIST_SLOT);
    }
    add_object_chain_to_cell(row, column, item);

    actor = cellmake_actor_groups[
        shared_game_state.grid[row][column].creature];
    if (actor != 0 && shared_game_state.hero == actor)
        any_effect_handles(item->effects, QMAJIK_TAG_MAP_FIELD, actor);
    if (actor != 0)
        any_effect_handles(item->effects, QMAJIK_TAG_ARRIVAL, actor);
    return 1;
}


#undef cellmake_actor_groups
#undef cellmake_item_groups
/* ===== End inlined source: cellmake.c ===== */

#define craft_message_buffer \
    ((char near *)QMAJIK_ITEM_MESSAGE_BUFFER_DGROUP_ADDRESS)
/* ===== Begin inlined source: itemcrft.c ===== */
#include "qapi.h"
#include "actors.h"
#include "effects.h"
/* Menu-driven spell weaving onto a gem recovered from MAJIK.EXE. */

enum gem_weaving_rule {
    GEM_WEAVING_ATTEMPT_DIVISOR = 5,
    GEM_WEAVING_BASE_ATTEMPT = 1,
    GEM_SHATTER_ROLL_MULTIPLIER = 3,
    GEM_SHATTER_ROLL_BASE = 1,
    GEM_ATTACHMENT_LEVEL_DIVISOR = 2,
    GEM_PICKUP_ATTACHMENT_HANDLER = 110,
    GEM_FASTENED_ATTACHMENT_HANDLER = 123
};

extern unsigned char master_variant_table_end;
extern unsigned char item_definition_data;
extern unsigned char far menu_display_data;
extern char far shared_message_buffer[];
#define craft_definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define craft_gem_variants ((char far *)(&item_definition_data + 12816U))
#define craft_item_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define craft_menu_count (*(int far *)(&menu_display_data + 3780))

#include "crftkind.h"

char craft_no_tool_message[] = "no gem in hand!";
char craft_tool_prompt[] = "which gem? ";
char craft_tool_null_message[] = "neither";
char craft_used_tool_message[] = "gem has spells on it already ";
char craft_no_source_message[] = "no spellbook in pack";
char craft_source_prompt[] = "which book?";
char craft_null_message[] = "none";
char craft_no_owner_message[] = "no pages in spellbook!";
char craft_owner_prompt[] = "Which page?";
char craft_item_prompt[] = "which spell?";
char craft_destroyed_message[] = "the gem explodes into fine shards!";
char craft_message_prefix[] = "adding";
char craft_message_suffix[] = " to gem";
char craft_bad_kind_message[] = "cannot weave this spell!";


/* Weave spells onto a gem held in hand: pick the gem (its kind's
   variant table must be the gem table, and it must not be woven
   already, flag 0x20), then for attempts/5+1 rounds pick a spellbook,
   a page, and a master-variant spell whose craft_kind_types class is
   nonzero.  Class 1 spells attach a tag-0x3ec/handler-0x6e record plus
   a tag-0x3eb/handler-0x7b one; class 2 a tag-0x417 record with the
   definition's own handler — magnitude is half the actor's level.
   Each round risks shattering the gem; the gem's 0x3ec effects run on
   the way out. */
int craft_item_attachment(qmajik_actor far *actor,
                          qmajik_pool_record far *action)
{
    qmajik_item far *owner;
    qmajik_item far *tool;
    qmajik_pool_record far *attachment;
    qmajik_pool_record far *record;
    int attempt_count;
    register int attempt;
    register int scale;

    if (actor->equipment_slots == 0)
        return 0;

    tool = 0;
    clear_message_area();
    clear_screen_entries();

    owner = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
    if (owner != 0) {
        if (craft_definition_groups[owner->item_class][owner->kind]
                .variants == (qmajik_item_variant far *)craft_gem_variants) {
            add_text_list_entry(owner, (char far *)0);
            tool = owner;
        }
    }

    owner = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
    if (owner != 0) {
        if (craft_definition_groups[owner->item_class][owner->kind]
                .variants == (qmajik_item_variant far *)craft_gem_variants) {
            add_text_list_entry(owner, (char far *)0);
            tool = owner;
        }
    }

    if (craft_menu_count == 0) {
        write_message_line(craft_no_tool_message);
        return 0;
    }
    if (craft_menu_count > 1)
        tool = select_menu_list_record(craft_tool_prompt, 1);
    if (tool == 0) {
        write_message_line(craft_tool_null_message);
        return 0;
    }
    if ((tool->flags & QMAJIK_ITEM_SPELL_WOVEN) != 0) {
        write_message_line(craft_used_tool_message);
        return 0;
    }

    attempt_count = action->magnitude / GEM_WEAVING_ATTEMPT_DIVISOR +
                    GEM_WEAVING_BASE_ATTEMPT;
    for (attempt = 0; attempt < attempt_count; ++attempt) {
        clear_screen_entries();
        owner = list_pack_spellbooks(actor);
        if (craft_menu_count == 0) {
            write_message_line(craft_no_source_message);
            return 0;
        }
        if (craft_menu_count > 1)
            owner = select_menu_list_record(craft_source_prompt, 0);
        if (owner == 0) {
            write_message_line(craft_null_message);
            walk_mutating_effects(tool, QMAJIK_TAG_ON_PICK_UP);
            return 0;
        }

        clear_screen_entries();
        owner = list_spellbook_pages(owner);
        if (craft_menu_count == 0) {
            write_message_line(craft_no_owner_message);
            walk_mutating_effects(tool, QMAJIK_TAG_ON_PICK_UP);
            return 0;
        }
        if (craft_menu_count > 1)
            owner = select_menu_list_record(craft_owner_prompt, 0);
        if (owner == 0) {
            write_message_line(craft_null_message);
            walk_mutating_effects(tool, QMAJIK_TAG_ON_PICK_UP);
            return 0;
        }

        clear_screen_entries();
        record = QMAJIK_ITEM_CONTENTS(owner);
        while (record != 0) {
            if ((record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
                craft_kind_types[record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK] != 0)
                add_text_list_entry(record, (char far *)0);
            while ((record->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                record = record->next;
            record = record->next;
        }

        record = select_ability_from_menu(craft_item_prompt, 0);
        if (record == 0) {
            write_message_line(craft_null_message);
            --attempt;
            continue;
        }

        if (random_below(attempt_count * GEM_SHATTER_ROLL_MULTIPLIER) <=
            attempt + GEM_SHATTER_ROLL_BASE) {
            if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == tool)
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == tool)
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
            release_item_chain(tool);
            play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
            write_message_line(craft_destroyed_message);
            return 1;
        }

        scale = actor->level / GEM_ATTACHMENT_LEVEL_DIVISOR;
        switch (craft_kind_types[record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]) {
        case QMAJIK_CRAFT_PAIRED_ATTACHMENT:
            attachment = (qmajik_pool_record far *)make_record(
                record->kind, record->strength, scale,
                QMAJIK_TAG_ON_PICK_UP, GEM_PICKUP_ATTACHMENT_HANDLER);
            attach_generation_record(
                &QMAJIK_ITEM_CONTENTS(tool), attachment,
                QMAJIK_RECORD_RUN_CONTINUES);
            attachment = (qmajik_pool_record far *)make_record(
                record->kind, record->strength, scale,
                QMAJIK_TAG_FASTENED_ITEM,
                GEM_FASTENED_ATTACHMENT_HANDLER);
            break;
        case QMAJIK_CRAFT_SINGLE_ATTACHMENT:
            attachment = (qmajik_pool_record far *)make_record(
                record->kind, record->strength, scale,
                QMAJIK_TAG_TAUGHT_SPELL,
                craft_item_definitions[
                    record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                    .handler);
            break;
        default:
            goto bad_craft_kind;
        }

        attach_generation_record(&QMAJIK_ITEM_CONTENTS(tool), attachment, 0);
        tool->flags |= QMAJIK_ITEM_SPELL_WOVEN;
        strcpy(shared_message_buffer, craft_message_prefix);
        strcat(shared_message_buffer,
               craft_item_definitions[record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].name);
        strcat(shared_message_buffer, craft_message_suffix);
        write_message_line(shared_message_buffer);
        goto craft_attempt_done;

bad_craft_kind:
        write_message_line(craft_bad_kind_message);
craft_attempt_done:
        ;
    }

    walk_mutating_effects(tool, QMAJIK_TAG_ON_PICK_UP);
    return 1;
}

#undef craft_menu_count
#undef craft_item_definitions
#undef craft_gem_variants
#undef craft_definition_groups
/* ===== End inlined source: itemcrft.c ===== */
#undef craft_message_buffer
/* ===== Begin inlined source: effwalk.c ===== */
#include "qapi.h"
#include "items.h"
/* Mutating linked-effect callback walk recovered from MAJIK.EXE. */

typedef int (far *effect_handler)(qmajik_item far *owner,
                                  qmajik_pool_record far *effect);

/* The handler table at image 0x4E121, four bytes a slot. */
extern unsigned char master_variant_table_end;
#define effect_handlers \
    ((effect_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

/* Run the handler of every effect of the given kind on each record of
   the owner's flagged chain.  Handlers may mutate the chain: bit 3
   guards against re-entry, and the walk resumes from the saved next
   record — or past the effect's flagged group when that record was
   freed (flags 0x80) meanwhile. */
int walk_mutating_effects(qmajik_item far *owner, qmajik_effect_tag tag)
{
    qmajik_pool_record far *effect;
    qmajik_pool_record far *original_next;
    qmajik_pool_record far *scan;

    while (owner != 0) {
        effect = find_record_by_tag(owner->effects, tag);
        while (effect != 0) {
            original_next = effect->next;
            scan = original_next;
            while (scan != 0 &&
                   (scan->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                scan = scan->next;
            if (scan != 0)
                scan = scan->next;

            if (effect->handler != 0) {
                effect->flags |= QMAJIK_RECORD_HANDLER_RUNNING;
                effect_handlers[effect->handler](owner, effect);
                effect->flags &= QMAJIK_CLEAR_WORD_BIT_3_MASK;
            }

            if (original_next != 0 && original_next->flags != QMAJIK_RECORD_FREED)
                effect = original_next;
            else
                effect = scan;
            effect = find_record_by_tag(effect, tag);
        }

        if ((owner->flags & QMAJIK_ITEM_CHAINED) != 0)
            owner = owner->next;
        else
            owner = 0;
    }
    return 0;
}


#undef effect_handlers
/* ===== End inlined source: effwalk.c ===== */

/* ===== Begin inlined source: actcast.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "itemshr.h"
/* Actor-to-actor effect casting and damage resolution recovered from MAJIK.EXE. */

enum actor_cast_rule {
    ACTOR_CAST_NONHERO_RESISTANCE_MULTIPLIER = 3,
    ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT = 90,
    ACTOR_CAST_TURN_BASE_COST = 1
};

#define cast_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))


static char self_target_debug[] = "ph1";
static char cast_hidden_prefix[] = "it ";
static char cast_attempt_text[] = "tries to ";
static char cast_interrupted_text[] = "the spellcast is interrupted";
static char cast_no_hits_text[] = "no hits!";

/* Resolve one creature casting a spell at its target: confused casters
   (kind-0x89 record) step randomly instead; on a hit the target wakes,
   damage rolls off the caster's power plus 0x409 boosts, then shield,
   kind-0x1d resistance (tripled for non-heroes, capped at 90%) and
   armour-based 0x40a resistance whittle it down.  Messages are shown
   only when the hero can see the caster.  The caster pays turn credit
   scaled by its attack tier; a target below zero hits is destroyed. */
int resolve_actor_cast(qmajik_actor far *actor,
                       qmajik_pool_record far *source)
{
    int secondary_resistance;
    int resistance;
    int interrupted;
    qmajik_actor far *target;
    qmajik_pool_record far *record;
    register int damage;
    register int cast_working_state;

    if (actor->quarry == actor)
        write_message_line(self_target_debug);
    if (actor->quarry == 0)
        return 1;

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        while ((cast_working_state =
                    random_below(QMAJIK_DIRECTION_ROLL_FACES)) ==
               QMAJIK_DIRECTION_CENTER)
            ;
        cast_working_state = object_attempt_step(actor, cast_working_state);
        return cast_working_state;
    }

    target = actor->quarry;
    interrupted = 0;
    if ((record = find_record_by_kind(
             target->effects, QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(target, record);

    if ((cast_working_state =
             actor->state_flags & QMAJIK_CREATURE_HIDDEN) == 0 ||
        (cast_working_state != 0 &&
         (target->state_flags & QMAJIK_CREATURE_SEES_HIDDEN) != 0)) {
        strcpy(shared_message_buffer, strike_observer_separator + 6);
        strcat(shared_message_buffer, describe_related_owner(actor));
        strcat(shared_message_buffer, strike_observer_separator + 9);
    } else {
        strcpy(shared_message_buffer, cast_hidden_prefix);
    }

    damage = 0;
    if ((target->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    if (resolve_actor_attack(actor, target) != 0) {
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
        if ((target->state_flags & QMAJIK_CREATURE_CASTING) != 0 ||
            (target->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
            set_record_state(target, QMAJIK_CREATURE_HUNTING);
            target->stored_moves =
                shared_game_state.game_clock + ACTOR_CAST_TURN_BASE_COST;
            interrupted = 1;
        }
        strcat(
            shared_message_buffer,
            cast_definitions[source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                .name);
        strcat(shared_message_buffer, inventory_status_format + 22);
        damage = total_actor_effect(actor, QMAJIK_TAG_DAMAGE_BONUS,
                                    actor->stats->damage);
    } else {
        strcat(shared_message_buffer, cast_attempt_text);
        strcat(
            shared_message_buffer,
            cast_definitions[source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                .name);
    }

    if (shared_game_state.hero == target) {
        strcat(shared_message_buffer, strike_player_suffix + 5);
    } else {
        strcat(shared_message_buffer, strike_observer_separator + 5);
        strcat(shared_message_buffer, describe_related_owner(target));
    }

    if (find_visible_actor(shared_game_state.hero->row,
                           shared_game_state.hero->column,
                           actor->row, actor->column) != 0)
        write_message_line(shared_message_buffer);

    if (damage != 0) {
        damage = intercept_damage_with_shield(target, damage);
        resistance = count_effect_amount(
            target, QMAJIK_EFFECT_GRIP_RESISTANCE);
        if (shared_game_state.hero != target)
            resistance =
                resistance * ACTOR_CAST_NONHERO_RESISTANCE_MULTIPLIER;
        resistance = resistance > ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT
                         ? ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT
                         : resistance;
        damage -= (damage * resistance) / QMAJIK_PERCENT_SCALE;

        secondary_resistance = total_actor_effect(
            target, QMAJIK_TAG_ARMOUR_OR_POWER,
            target->stats->armour_base);
        secondary_resistance =
            secondary_resistance > ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT
                                   ? ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT
                                   : secondary_resistance;
        damage = damage -
                 (damage * secondary_resistance) / QMAJIK_PERCENT_SCALE;
        target->stats->hit_points -= damage;
        if (target->stats->hit_points > target->stats->maximum_hit_points)
            target->stats->hit_points = target->stats->maximum_hit_points;

        if ((target->leader != 0 || shared_game_state.hero == target) &&
            interrupted != 0)
            write_message_line(cast_interrupted_text);
    }

    cast_working_state = attack_speed_tier(actor);
    if (cast_working_state == 0)
        write_message_line(cast_no_hits_text);
    actor->stored_moves += pace_after_effects(actor) / cast_working_state +
                           ACTOR_CAST_TURN_BASE_COST;
    if (actor->quarry->stats->hit_points < 0)
        destroy_actor(target);
    return 1;
}

#undef cast_definitions
/* ===== End inlined source: actcast.c ===== */

/* ===== Begin inlined source: actboost.c ===== */
#include "qapi.h"
#include "items.h"
#include "itemshr.h"
/* Item mending (quality boost) and wear-effect update recovered from MAJIK.EXE. */

enum item_mending_rule {
    ITEM_MENDING_QUALITY_RANGE = 50,
    ITEM_MENDING_MAXIMUM_QUALITY = 50,
    ITEM_MENDING_RESET_QUALITY = 1,
    ITEM_MENDING_WARNING_ROLL = 20,
    ITEM_MENDING_WARNING_LIMIT = 4,
    ITEM_DAMAGE_REMOVAL_THRESHOLD = 1
};


char boost_prefix[] = "the";
char boost_reduced_message[] = "partially ";
char boost_end_message[] = "mended";
char boost_missing_message[] = "strengthened";
char boost_reset_message[] = "but it looks too fragile!";

/* Mend an item: raise its quality, pay the applied amount off against the
   item's kind-0x8e (damage) record — removing it once it drops to one or
   below — and report.  Without a kind-0x80 record, quality past fifty
   snaps back to one ("too fragile") with a one-in-five warning. */
int apply_actor_boost(qmajik_item far *item,
                      qmajik_pool_record far *effect)
{
    qmajik_pool_record far *record;

    strcpy(shared_message_buffer, boost_prefix);
    strcat(shared_message_buffer, format_item_display_name(item));
    strcat(shared_message_buffer, apply_observer_suffix);

    item->quality += ITEM_MENDING_QUALITY_RANGE -
                     random_below(ITEM_MENDING_QUALITY_RANGE -
                                  effect->magnitude);
    if ((record = find_record_by_kind(
             item->effects, QMAJIK_EFFECT_BROKEN_SHIELD)) != 0) {
        record->magnitude -= effect->magnitude;
        if (record->magnitude <= ITEM_DAMAGE_REMOVAL_THRESHOLD)
            detach_and_free_object_run(item, record);
        else
            strcat(shared_message_buffer, boost_reduced_message);
        strcat(shared_message_buffer, boost_end_message);
    } else {
        strcat(shared_message_buffer, boost_missing_message);
    }
    write_message_line(shared_message_buffer);

    if (find_record_by_kind(
            item->effects, QMAJIK_EFFECT_CURSE_INVERSION) == 0 &&
        item->quality > ITEM_MENDING_MAXIMUM_QUALITY) {
        item->quality = ITEM_MENDING_RESET_QUALITY;
        if (random_below(ITEM_MENDING_WARNING_ROLL) <
            ITEM_MENDING_WARNING_LIMIT)
            write_message_line(boost_reset_message);
    }
    return 1;
}
/* ===== End inlined source: actboost.c ===== */

/* ===== Begin inlined source: celltrig.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Triggered map-cell transition recovered from MAJIK.EXE. */

enum cell_transition_rule {
    CELL_TRANSITION_DROP_ROLL_FACES = 10,
    CELL_TRANSITION_DROP_ROLL_UNDER = 4,
    CELL_TRANSITION_ITEM_CLASS = 9,
    CELL_TRANSITION_ITEM_KIND = 9,
    CELL_TRANSITION_ITEM_LEVEL = 1
};

char cell_transition_message[] = "the wall collapses!";

/* Collapse a wall square (terrain 3 becomes 2), with a four-in-ten
   chance of dropping a freshly made class-9 variant-9 object on it,
   mark the screen cell changed, and announce it when the acting
   creature is the hero and can see the square.  The transition mode
   identifies the caller but does not affect the collapse itself. */
int trigger_cell_transition(long unused_transition_mode,
                            int row, int column)
{
    void far *record;

    if (shared_game_state.grid[row][column].terrain ==
        QMAJIK_TERRAIN_WALLED) {
        shared_game_state.grid[row][column].terrain =
            QMAJIK_TERRAIN_OCCUPIED;
        if (random_below(CELL_TRANSITION_DROP_ROLL_FACES) <
            CELL_TRANSITION_DROP_ROLL_UNDER) {
            record = manufacture_item(
                CELL_TRANSITION_ITEM_CLASS, CELL_TRANSITION_ITEM_KIND,
                QMAJIK_RANDOM_CHOICE, CELL_TRANSITION_ITEM_LEVEL,
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
            place_on_map(row, column, record);
        }
        shared_game_state.screen_cells[row][column].flags |=
            QMAJIK_TERRAIN_CHANGED;
        if (shared_game_state.focus_actor == shared_game_state.hero &&
            can_see_coordinate(
                shared_game_state.focus_actor, row, column) != 0)
            write_message_line(cell_transition_message);
    }
    return 0;
}
/* ===== End inlined source: celltrig.c ===== */

/* ===== Begin inlined source: cellmark.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Wall-cell state update recovered from MAJIK.EXE. */

static char wall_message[] = "a wall appears!";

/* Turn an open square (terrain 2) into a wall (terrain 3), mark its
   screen cell changed, and announce it when the acting creature is the
   hero and can see the square. */
int mark_wall_cell(void far *record, int row, int column)
{
    if (shared_game_state.grid[row][column].terrain ==
        QMAJIK_TERRAIN_OCCUPIED) {
        shared_game_state.grid[row][column].terrain = QMAJIK_TERRAIN_WALLED;
        shared_game_state.screen_cells[row][column].flags |=
            QMAJIK_TERRAIN_CHANGED;
        if (shared_game_state.focus_actor == shared_game_state.hero &&
            can_see_coordinate(
                shared_game_state.focus_actor, row, column) != 0)
            write_message_line(wall_message);
    }
    return 0;
}
/* ===== End inlined source: cellmark.c ===== */

/* ===== Begin inlined source: manachrg.c ===== */
/* Mana-restoration half of auraops.c, recovered from MAJIK.EXE. */
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: auraops.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Small record-effect routines recovered from MAJIK.EXE. */


#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
char energies_swell_message[] = "your magical energies swell";
#endif
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
char aura_fades_message[] = "the magical aura fades away";
#endif
#include "auradef.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Restore mana: add a maximum-scaled share (magnitude/30) to the current
   mana, clamped at the ceiling, and tell the hero. */
int add_scaled_charge(qmajik_actor far *actor,
                      qmajik_pool_record far *effect)
{
    actor->stats->mana +=
        actor->stats->maximum_mana * effect->magnitude /
        MANA_RESTORE_SCALE;
    actor->stats->mana =
        actor->stats->mana > actor->stats->maximum_mana
            ? actor->stats->maximum_mana
            : actor->stats->mana;
    if (shared_game_state.hero == actor)
        write_message_line(energies_swell_message);
    return 0;
}
#endif
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Remove the first master-variant effect (kind bit 0x8000) whose
   magnitude is within the threshold, announcing the fading aura. */
int consume_eligible_effect(qmajik_pool_record far *owner,
                            qmajik_pool_record far *threshold)
{
    qmajik_pool_record far *effect;

    effect = owner->contents;
    while (effect != 0) {
        if ((effect->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
            effect->magnitude <= threshold->magnitude) {
            detach_and_free_object_run(owner, effect);
            write_message_line(aura_fades_message);
            break;
        }
        effect = effect->next;
    }
    return 1;
}
#endif
/* ===== End inlined source: auraops.c ===== */
#undef QMAJIK_PART
/* ===== End inlined source: manachrg.c ===== */
/* ===== Begin inlined source: wandfx.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Charged wand flare and explosion handling recovered from MAJIK.EXE. */

enum charged_wand_rule {
    WAND_CHARGE_DIVISOR = 6,
    WAND_BASE_CHARGE = 1,
    WAND_OVERLOAD_CHARGE = 6,
    WAND_FUMBLE_ROLL = 20,
    WAND_FUMBLE_LIMIT = 2,
    WAND_EXPLOSION_CHANCE = 51,
    WAND_REMOVAL_ANNOUNCED = 1
};

static char wand_explosion_message[] =
    "it explodes in multi-colored fire!!";
static char wand_missing_message[] = "no wand";
static char wand_glow_message[] = "it glows for a while";

extern unsigned char floor_list_table;
#define wand_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)

/* Charge a wand: add amount/6+1 to its kind-0xc charge record; past
   six charges (or a one-in-ten fumble) it may explode (51%) — cleared
   out of the acting creature's hand or verified on its square's floor
   list, dropped there if it was held, and destroyed.  Otherwise it
   just glows and its flag bit 1 is cleared. */
int process_charged_wand(qmajik_item far *wand,
                         qmajik_pool_record far *source)
{
    qmajik_pool_record far *charge;
    qmajik_item far *current;

    if ((charge = find_record_by_kind(
             wand->effects, QMAJIK_EFFECT_ITEM_CHARGES)) != 0) {
        charge->magnitude +=
            source->magnitude / WAND_CHARGE_DIVISOR + WAND_BASE_CHARGE;
        if (charge->magnitude > WAND_OVERLOAD_CHARGE ||
            random_below(WAND_FUMBLE_ROLL) < WAND_FUMBLE_LIMIT) {
            if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                WAND_EXPLOSION_CHANCE) {
                play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
                write_message_line(wand_explosion_message);

                current = wand_cell_heads[
                    shared_game_state.grid[wand->row][wand->column]
                        .floor_list];
                while (current != 0 && current != wand)
                    current = current->next;

                if (current == 0) {
                    current = shared_game_state.focus_actor
                                  ->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
                    if (wand == current) {
                        shared_game_state.focus_actor
                            ->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                    } else {
                        current = shared_game_state.focus_actor
                                      ->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
                        if (current == wand)
                            shared_game_state.focus_actor
                                ->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
                        else
                            write_message_line(wand_missing_message);
                    }
                    add_object_chain_to_cell(shared_game_state.focus_actor->row,
                                             shared_game_state.focus_actor->column,
                                             wand);
                }
                remove_actor_record(wand, WAND_REMOVAL_ANNOUNCED);
                return 0;
            }
        }
    }
    write_message_line(wand_glow_message);
    wand->flags &= ~QMAJIK_ITEM_IDENTIFIED;
    return 0;
}


#undef wand_cell_heads
/* ===== End inlined source: wandfx.c ===== */
/* ===== Begin inlined source: projfly.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Projectile flight, animation, and impact recovery from MAJIK.EXE. */

#include <stdlib.h>

enum projectile_rule {
    PROJECTILE_RANGE_COST_PER_SQUARE = 10,
    PROJECTILE_TARGET_ROW_SHIFT = 8,
    PROJECTILE_BLOCKING_APPEARANCE = 50,
    PROJECTILE_VIEW_COORDINATE_BIAS = 1,
    PROJECTILE_STEP_ACROSS_OFFSET = 26,
    PROJECTILE_DRAW_STYLE_OFFSET = 40,
    PROJECTILE_STEP_DOWN_OFFSET = 50,
    PROJECTILE_DEFAULT_DRAW_STYLE = 0,
    PROJECTILE_COPY_IMAGE_OPERATION = 0
};

#define PROJECTILE_SCREEN_CELL_CHANGED 0x01U

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
extern int option_dwell_rate;
#define projectile_runtime shared_game_state
#define projectile_glyph_groups \
    ((qmajik_item_kind far * far * far)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define hit_floor_heads \
    (*(volatile unsigned long far * far * far *)&floor_list_table)
#define hit_creature_heads \
    (*(volatile unsigned long far * far * far *)(&floor_list_table + 4U))
#define projectile_row_scale \
    (*(unsigned int far *)(&video_class + PROJECTILE_STEP_ACROSS_OFFSET))
#define projectile_style \
    (*(int far *)(&video_class + PROJECTILE_DRAW_STYLE_OFFSET))
#define projectile_column_scale \
    (*(unsigned int far *)(&video_class + PROJECTILE_STEP_DOWN_OFFSET))

/* Fly a projectile along the line to the destination packed in the
   record after the flight record (row<<8|column), pacing itself to
   value/10 steps.  A refusing square ends the flight: a creature there
   takes the dispatched impact, a floor occupant with appearance 50+
   the mode-four action, anything else drops the projectile short.  In
   view, each step draws the projectile's kind glyph, dwells for the
   option_dwell_rate spin loop, then restores the square from the wipe
   image.  The flight record is freed on the way out. */
int projectile_fly_to_target(qmajik_item far *projectile,
                             qmajik_pool_record far *flight)
{
    int count;
    int glyph;
    unsigned long hit_object_address;
    unsigned long hit_feature_address;
    qmajik_pool_record far *target_record;
    int previous_row;
    int previous_column;
    int target_row;
    int target_column;
    int delay;
    int under_glyph;
    int delta_row;
    int delta_column;
    int absolute_row;
    int absolute_column;
    int row_step;
    int column_step;
    int determinant;
    int selector;
    register int row;
    register int column;

    if (can_see_coordinate(
            projectile_runtime.hero,
            projectile->row, projectile->column) != 0)
        play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

    if (flight != 0) {
        if (flight->magnitude == 0) {
            place_on_map(projectile->row, projectile->column,
                             projectile);
            goto release;
        }
        count = flight->magnitude / PROJECTILE_RANGE_COST_PER_SQUARE;
    }

    target_record = flight->next;
    if (target_record != 0) {
        target_row = target_record->magnitude >> PROJECTILE_TARGET_ROW_SHIFT;
        target_column = target_record->magnitude & QMAJIK_LOW_BYTE_MASK;
    }

    glyph = projectile_glyph_groups[projectile->item_class]
                [projectile->kind].glyph;
    row = projectile->row;
    column = projectile->column;
    delta_row = target_row - row;
    delta_column = target_column - column;
    absolute_row = abs(delta_row);
    absolute_column = abs(delta_column);
    row_step = delta_row > 0 ? 1 : -1;
    column_step = delta_column > 0 ? 1 : -1;
    determinant = delta_column * row * -1 + delta_row * column;

    if (absolute_row == absolute_column)
        selector = QMAJIK_LINE_DIAGONAL;
    if (absolute_column > absolute_row)
        selector = QMAJIK_LINE_COLUMN_MAJOR;
    if (absolute_row > absolute_column)
        selector = QMAJIK_LINE_ROW_MAJOR;
    if (absolute_row == 0)
        selector = QMAJIK_LINE_VERTICAL;
    if (absolute_column == 0)
        selector = QMAJIK_LINE_HORIZONTAL;

    absolute_row = delta_row;
    absolute_column = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        previous_row = row;
        previous_column = column;
        switch (selector) {
        case QMAJIK_LINE_DIAGONAL:
            row += row_step;
            column += column_step;
            break;
        case QMAJIK_LINE_VERTICAL:
            column += column_step;
            break;
        case QMAJIK_LINE_HORIZONTAL:
            row += row_step;
            break;
        case QMAJIK_LINE_COLUMN_MAJOR:
            column += column_step;
            row = (determinant - absolute_row * column) /
                  (absolute_column * -1);
            break;
        case QMAJIK_LINE_ROW_MAJOR:
            row += row_step;
            column = (absolute_column * row + determinant) /
                     absolute_row;
            break;
        }

        if (cell_accepts_object(row, column) == 0) {
            if ((hit_object_address = hit_creature_heads[
                    projectile_runtime.grid[row][column].creature]) != 0 &&
                run_to_hit_handlers(
                    (void far *)hit_object_address, projectile, 0) != 0) {
                resolve_item_impact(
                    (void far *)hit_object_address, projectile);
                goto retire;
            }

            if ((hit_feature_address = hit_floor_heads[
                    projectile_runtime.grid[row][column].floor_list]) != 0 &&
                ((qmajik_item far *)hit_feature_address)->appearance >=
                    PROJECTILE_BLOCKING_APPEARANCE) {
                apply_mode_four_action(
                    projectile,
                    (qmajik_item far *)hit_feature_address);
                goto retire;
            }

            place_on_map(previous_row, previous_column, projectile);
            goto retire;
        }

        if (projectile == 0 || projectile->flags == QMAJIK_RECORD_FREED)
            return 0;

        if (position_is_in_view(row, column) != 0 &&
            can_see_coordinate(
                projectile_runtime.hero, row, column) != 0) {
            moveto(
                (row - projectile_runtime.view_top +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_row_scale,
                (column - projectile_runtime.view_left +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_column_scale);
            projectile_runtime.glyph_echo.bytes[0] = (unsigned char)glyph;
            draw_game_text(
                projectile_style,
                &projectile_runtime.glyph_echo.bytes[0]);

            under_glyph = projectile_runtime.screen_cells[row][column].glyph;
            for (delay = 0; delay < option_dwell_rate; ++delay)
                ;

            moveto(
                (row - projectile_runtime.view_top +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_row_scale,
                (column - projectile_runtime.view_left +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_column_scale);
            projectile_runtime.glyph_echo.bytes[0] =
                (unsigned char)under_glyph;
            putimage(
                (row - projectile_runtime.view_top +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_row_scale,
                (column - projectile_runtime.view_left +
                    PROJECTILE_VIEW_COORDINATE_BIAS) *
                    projectile_column_scale,
                projectile_runtime.view_wipe_image,
                PROJECTILE_COPY_IMAGE_OPERATION);

            projectile_runtime.screen_cells[row][column].glyph =
                projectile_runtime.glyph_echo.bytes[0];
            if (projectile_runtime.glyph_echo.bytes[0] != ' ')
                draw_game_text(PROJECTILE_DEFAULT_DRAW_STYLE,
                               &projectile_runtime.glyph_echo.bytes[0]);
            projectile_runtime.screen_cells[row][column].flags |=
                PROJECTILE_SCREEN_CELL_CHANGED;
        }

        if (count-- <= 0)
            break;
        delta_row = target_row - row;
        delta_column = target_column - column;
    }

    place_on_map(row, column, projectile);

retire:
    if (projectile->flags == QMAJIK_RECORD_FREED)
        return 0;
release:
    detach_and_free_object_run(projectile, flight);
    return 0;
}


#undef projectile_column_scale
#undef projectile_style
#undef projectile_row_scale
#undef hit_creature_heads
#undef hit_floor_heads
#undef projectile_glyph_groups
#undef projectile_runtime
/* ===== End inlined source: projfly.c ===== */

#define finish_special_line_actor scan_actor_cell_objects
/* ===== Begin inlined source: linemove.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Grid-line actor movement and collision dispatch recovered from MAJIK.EXE. */

enum line_movement_rule {
    LINE_MOVEMENT_STEP_DIVISOR = 10,
    LINE_COLLISION_APPEARANCE = 50,
    LINE_DIRECTION_DIAGONAL = 1,
    LINE_DIRECTION_HORIZONTAL = 2,
    LINE_DIRECTION_VERTICAL = 4,
    LINE_DIRECTION_COLUMN_DOMINANT = 8,
    LINE_DIRECTION_ROW_DOMINANT = 16,
    LINE_SCROLL_MARGIN = 4
};

extern unsigned char floor_list_table;
#define line_object_groups \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define line_actor_groups \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))


/* Walk a creature along the Bresenham-style line to the destination
   packed in the record after this one (row<<8|column), one square at a
   time.  A square that refuses the mover ends the flight: a creature
   there gets resolve_actor_collision, a floor occupant with appearance
   50+ gets apply_position_damage.  Kind-11 records pace the walk to
   amount/10 steps.  Afterwards the mover is re-seated, the record
   removed, the view rescrolled for the hero, and mode 0x40 hands off
   to the cell scan. */
int move_actor_along_line(qmajik_actor far *actor,
                          qmajik_pool_record far *record)
{
    int remaining;
    qmajik_actor far *cell_actor;
    qmajik_item far *cell_object;
    qmajik_pool_record far *target;
    int target_row;
    int target_column;
    int saved_row;
    int saved_column;
    int row_difference;
    int column_difference;
    int absolute_row;
    int absolute_column;
    int row_step;
    int column_step;
    int line_constant;
    int direction_mode;
    int original_row;
    int original_column;
    register int row;
    register int column;

    row = actor->row;
    original_row = saved_row = row;
    column = actor->column;
    original_column = saved_column = column;

    if (record->kind == QMAJIK_EFFECT_ITEM_FLIGHT) {
        if (record->magnitude == 0)
            return 0;
        remaining = record->magnitude / LINE_MOVEMENT_STEP_DIVISOR;
    }

    if (find_visible_actor(
            shared_game_state.hero->row, shared_game_state.hero->column,
            actor->row, actor->column) != 0)
        play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

    target = record->next;
    target_row = target->magnitude >> QMAJIK_FLIGHT_TARGET_ROW_SHIFT;
    target_column = target->magnitude & QMAJIK_LOW_BYTE_MASK;
    row_difference = target_row - row;
    column_difference = target_column - column;
    absolute_row = __abs__(row_difference);
    absolute_column = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    line_constant = column_difference * row * -1 +
                    row_difference * column;

    if (absolute_row == absolute_column)
        direction_mode = LINE_DIRECTION_DIAGONAL;
    if (absolute_column > absolute_row)
        direction_mode = LINE_DIRECTION_COLUMN_DOMINANT;
    if (absolute_row > absolute_column)
        direction_mode = LINE_DIRECTION_ROW_DOMINANT;
    if (absolute_row == 0)
        direction_mode = LINE_DIRECTION_HORIZONTAL;
    if (absolute_column == 0)
        direction_mode = LINE_DIRECTION_VERTICAL;

    absolute_row = row_difference;
    absolute_column = column_difference;

    while (row_difference != 0 || column_difference != 0) {
        switch (direction_mode) {
    case LINE_DIRECTION_DIAGONAL:
        row += row_step;
    case LINE_DIRECTION_HORIZONTAL:
        column += column_step;
        break;
    case LINE_DIRECTION_VERTICAL:
        row += row_step;
        break;
    case LINE_DIRECTION_COLUMN_DOMINANT:
        column += column_step;
        row = (line_constant - absolute_row * column) /
              (absolute_column * -1);
        break;
    case LINE_DIRECTION_ROW_DOMINANT:
        row += row_step;
        column = (absolute_column * row + line_constant) /
                 absolute_row;
        break;
        }

        if (cell_accepts_object(row, column) == 0) {
            if (original_row != saved_row ||
                original_column != saved_column) {
                detach_actor_from_cell(actor);
                add_actor_to_cell(saved_row, saved_column, actor);
            }

            if ((cell_actor = line_actor_groups[
                     shared_game_state.grid[row][column].creature]) != 0) {
                resolve_actor_collision(actor, cell_actor);
                goto collision_complete;
            }

            if ((cell_object = line_object_groups[
                     shared_game_state.grid[row][column].floor_list]) != 0 &&
                cell_object->appearance >= LINE_COLLISION_APPEARANCE) {
                apply_position_damage(actor, cell_object);
collision_complete:
                if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
                    return 0;
            }

            detach_and_free_effect(actor, record);
            return 0;
        }

        saved_row = row;
        saved_column = column;
        if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
            return 0;
        if (remaining-- <= 0)
            break;
        row_difference = target_row - row;
        column_difference = target_column - column;
    }

    if (original_row != row || original_column != column) {
        detach_actor_from_cell(actor);
        add_actor_to_cell(row, column, actor);
    }
    detach_and_free_effect(actor, record);

    if (shared_game_state.hero == actor) {
        if (record_is_in_view(actor) == 0)
            adjust_scrolling_view(actor->row, actor->column, 0,
                                  LINE_SCROLL_MARGIN,
                                  actor->glyph);
        refresh_actor_view_edges(actor);
    }
    if ((actor->modes & QMAJIK_CREATURE_SCANS_FLOOR) != 0)
        finish_special_line_actor(actor);
    return 0;
}


#undef line_actor_groups
#undef line_object_groups
/* ===== End inlined source: linemove.c ===== */
#undef finish_special_line_actor

/* ===== Begin inlined source: aurafade.c ===== */
/* Aura-consumption half of auraops.c, recovered from MAJIK.EXE. */
#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: auraops.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Small record-effect routines recovered from MAJIK.EXE. */


#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
char energies_swell_message[] = "your magical energies swell";
#endif
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
char aura_fades_message[] = "the magical aura fades away";
#endif
#include "auradef.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Restore mana: add a maximum-scaled share (magnitude/30) to the current
   mana, clamped at the ceiling, and tell the hero. */
int add_scaled_charge(qmajik_actor far *actor,
                      qmajik_pool_record far *effect)
{
    actor->stats->mana +=
        actor->stats->maximum_mana * effect->magnitude /
        MANA_RESTORE_SCALE;
    actor->stats->mana =
        actor->stats->mana > actor->stats->maximum_mana
            ? actor->stats->maximum_mana
            : actor->stats->mana;
    if (shared_game_state.hero == actor)
        write_message_line(energies_swell_message);
    return 0;
}
#endif
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Remove the first master-variant effect (kind bit 0x8000) whose
   magnitude is within the threshold, announcing the fading aura. */
int consume_eligible_effect(qmajik_pool_record far *owner,
                            qmajik_pool_record far *threshold)
{
    qmajik_pool_record far *effect;

    effect = owner->contents;
    while (effect != 0) {
        if ((effect->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
            effect->magnitude <= threshold->magnitude) {
            detach_and_free_object_run(owner, effect);
            write_message_line(aura_fades_message);
            break;
        }
        effect = effect->next;
    }
    return 1;
}
#endif
/* ===== End inlined source: auraops.c ===== */
#undef QMAJIK_PART
/* ===== End inlined source: aurafade.c ===== */

/* ===== Begin inlined source: itemxfer.c ===== */
#include "qapi.h"
#include "bestaddr.h"
#include "actors.h"
#include "effects.h"
#include "itemshr.h"
/* Menu-driven spell transcription between spellbooks recovered from MAJIK.EXE. */

#define name_group_table_base \
    ((unsigned char far *)&bestiary_data + QMAJIK_BESTIARY_KIND_TABLE_OFFSET)
extern unsigned char master_variant_table_end;
#define transfer_definition_groups \
    ((qmajik_actor_kind far *)name_group_table_base)
#define transfer_item_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
extern int far transfer_menu_count;
extern unsigned char far menu_display_data;
#define transfer_menu_count (*(int far *)(&menu_display_data + 3780))


char transfer_first_source_missing[] = "no spellbook in pack";
char transfer_source_prompt[] = "copy from which book?";
char transfer_bad_target[] = "cannot read this spellbook!";
char transfer_owner_prompt[] = "which page?";
char transfer_second_source_missing[] = "no spellbook to copy to";
char transfer_target_prompt[] = "copy to which book?";
char transfer_same_target[] = "cannot copy a spell onto itself";
char transfer_complete[] = "spell transcribed";
char transfer_duplicate_kind[] = "cannot copy spell onto itself";

/* Transcribe a spell between spellbooks: the actor's kind template
   (trait bit 8) decides which book class it can read (item flag 0x40
   or 0x80); pick a source book, a page, and a master-variant spell,
   then a distinct target book — stepping past the spell's depth worth
   of books — and splice the spell into the target's pages in ascending
   kind order, refusing duplicates. */
int transfer_selected_item(qmajik_actor far *actor,
                           qmajik_pool_record far *item)
{
    qmajik_item far *chosen;
    qmajik_item far *target;
    qmajik_item far *source;
    qmajik_pool_record far *insertion;
    qmajik_actor_template far *definition;
    register int index;
    register int count;

    definition = transfer_definition_groups[actor->kind_index].variants;
    definition += actor->variant;
    clear_screen_entries();
    chosen = list_pack_spellbooks(actor);
    if (transfer_menu_count == 0) {
        write_message_line(transfer_first_source_missing);
        return 0;
    }
    if (transfer_menu_count > 1)
        chosen = select_menu_list_record(transfer_source_prompt, 0);
    if (chosen == 0) {
        write_message_line(craft_null_message);
        return 0;
    }
    if ((definition->traits & QMAJIK_ACTOR_TRAIT_DIVINE_LIBRARY) != 0) {
        if ((chosen->flags & QMAJIK_ITEM_BOOK_TRADITION_ONE) == 0) {
            write_message_line(transfer_bad_target);
            return 0;
        }
    } else if ((chosen->flags & QMAJIK_ITEM_BOOK_TRADITION_TWO) == 0) {
        write_message_line(transfer_bad_target);
        return 0;
    }

    clear_screen_entries();
    source = list_spellbook_pages(chosen);
    if (transfer_menu_count == 0) {
        write_message_line(craft_no_owner_message);
        return 0;
    }
    if (transfer_menu_count > 1)
        source = select_menu_list_record(transfer_owner_prompt, 0);
    if (source == 0) {
        write_message_line(craft_null_message);
        return 0;
    }

    clear_screen_entries();
    item = QMAJIK_ITEM_CONTENTS(source);
    while (item != 0) {
        if ((item->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
            add_text_list_entry(item, (char far *)0);
        item = item->next;
    }
    item = select_ability_from_menu(craft_item_prompt, 0);
    if (item == 0) {
        write_message_line(craft_null_message);
        return 0;
    }

    clear_screen_entries();
    target = list_pack_spellbooks(actor);
    if (transfer_menu_count == 0) {
        write_message_line(craft_no_source_message);
        return 0;
    }
    if (transfer_menu_count == 1) {
        write_message_line(transfer_second_source_missing);
        return 0;
    }
    target = select_menu_list_record(transfer_target_prompt, 0);
    if (target == 0) {
        write_message_line(craft_null_message);
        return 0;
    }
    if ((definition->traits & QMAJIK_ACTOR_TRAIT_DIVINE_LIBRARY) != 0) {
        if ((target->flags & QMAJIK_ITEM_BOOK_TRADITION_ONE) == 0) {
            write_message_line(transfer_bad_target);
            return 0;
        }
    } else if ((target->flags & QMAJIK_ITEM_BOOK_TRADITION_TWO) == 0) {
        write_message_line(transfer_bad_target);
        return 0;
    }

    if (target == chosen) {
        write_message_line(transfer_same_target);
        return 1;
    }

    count = transfer_item_definitions[
                item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                .definition_parameters[
                    QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX];
    for (index = 0; index < count; ++index)
        target = target->next;

    insertion = QMAJIK_ITEM_CONTENTS(target);
    while (insertion != 0) {
        if ((insertion->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
            (int)insertion->kind >= (int)item->kind)
            break;
        insertion = insertion->next;
    }

    if (QMAJIK_ITEM_CONTENTS(source) == item)
        QMAJIK_ITEM_CONTENTS(source) = item->next;
    if (item->previous != 0)
        item->previous->next = item->next;
    if (item->next != 0)
        item->next->previous = item->previous;
    item->previous = 0;
    item->next = 0;

    if (insertion == 0) {
        attach_generation_record(&QMAJIK_ITEM_CONTENTS(target), item, 0);
    } else {
        if (insertion->kind == item->kind) {
            write_message_line(transfer_duplicate_kind);
            free_record_chain(item);
            return 1;
        }
        if (QMAJIK_ITEM_CONTENTS(target) == insertion)
            QMAJIK_ITEM_CONTENTS(target) = item;
        item->previous = insertion->previous;
        if (insertion->previous != 0)
            insertion->previous->next = item;
        item->next = insertion;
        insertion->previous = item;
    }
    write_message_line(transfer_complete);
    return 1;
}

#undef transfer_menu_count
#undef transfer_item_definitions
#undef transfer_definition_groups
/* ===== End inlined source: itemxfer.c ===== */
/* ===== Begin inlined source: dropitem.c ===== */
#include "qapi.h"
#include "actors.h"
/* Held-item selection and potion application recovered from MAJIK.EXE. */

enum held_item_potion_rule {
    HELD_ITEM_SHATTER_CHANCE_SCALE = 2
};

/* The potion's effect record; only its magnitude is read. */
extern int drop_choice_count;
extern unsigned char far menu_display_data;
#define drop_choice_count (*(int far *)(&menu_display_data + 3780))
static char drop_nothing_message[] = "nothing in hand!";
static char drop_choice_prompt[] = "which hand? ";
static char drop_missing_message[] = "must have item in hand!";
static char drop_finished_message[] = "it explodes into fine shards";

/* Offer the items held in the hands, apply the potion effect to the
   chosen one, and give it an amount-scaled chance of shattering (the
   slot is cleared and the item's chain released). */
int apply_potion_to_held_item(qmajik_actor far *actor,
                              qmajik_pool_record far *source)
{
    qmajik_item far *item;

    clear_screen_entries();
    item = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
    if (item != 0)
        add_text_list_entry(item, (char far *)0);

    item = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
    if (item != 0 &&
        item != actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] &&
        item != actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT])
        add_text_list_entry(item, (char far *)0);

    if (drop_choice_count == 0) {
        write_message_line(drop_nothing_message);
    } else {
        if (drop_choice_count > 1) {
            item = select_menu_list_record(drop_choice_prompt, 1);
        } else {
            if ((item = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]) == 0)
                item = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        }

        if (item == 0) {
            write_message_line(drop_missing_message);
        } else if (apply_potion_effect(item, source) &&
                   random_below(QMAJIK_PERCENT_ROLL_FACES) <
                       source->magnitude * HELD_ITEM_SHATTER_CHANCE_SCALE) {
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
            if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
            release_item_chain(item);
            play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
            write_message_line(drop_finished_message);
        }
    }
    return 0;
}

#undef drop_choice_count
/* ===== End inlined source: dropitem.c ===== */

/* ===== Begin inlined source: potion.c ===== */
#include "qapi.h"
#include "items.h"
#include "effects.h"
#include "itemshr.h"
/* Definition-driven potion effect adjustment recovered from MAJIK.EXE. */

enum potion_adjustment_rule {
    POTION_DAMAGE_DIVISOR = 2,
    POTION_DAMAGE_MAXIMUM = 10,
    POTION_TO_HIT_MULTIPLIER = 5,
    POTION_TO_HIT_MAXIMUM = 50,
    POTION_POWER_MAXIMUM = 10
};

extern unsigned char master_variant_table_end;
#define potion_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))

static char potion_no_effect[] = "nothing happens!";
static char potion_fades[] = "it glows and fades!";

/* Pour a potion over an item: find the item's effect of the potion
   definition's kind and grow it by the scaled amount.  The item-boost
   kinds are capped — damage (0x9a, halved, up to 10), to-hit (0x99,
   times five, up to 50) and power (0x9b, up to 10) — and a capped-out
   or missing effect just glows and fades. */
int apply_potion_effect(qmajik_item far *item,
                        qmajik_pool_record far *potion)
{
    qmajik_pool_record far *effect;
    register int amount;
    register unsigned int definition;

    definition = potion->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    effect = 0;
    effect = find_record_by_kind(
        item->effects, potion_definitions[definition].effect_kind);
    if (effect == 0) {
        write_message_line(potion_no_effect);
        return 0;
    }

    amount = potion->magnitude;
    amount = (potion_definitions[definition].flags &
              QMAJIK_DEFINITION_REDUCES_AMOUNT) != 0
                 ? amount / QMAJIK_DEFINITION_REDUCTION_DIVISOR +
                       QMAJIK_DEFINITION_REDUCTION_BASE
                 : amount;
    amount = (potion_definitions[definition].flags &
              QMAJIK_DEFINITION_QUADRUPLES_AMOUNT) != 0
                 ? amount << QMAJIK_DEFINITION_QUADRUPLE_SHIFT
                 : amount;
    amount = (potion_definitions[definition].flags &
              QMAJIK_DEFINITION_NEGATES_AMOUNT) != 0
                 ? amount * -1
                 : amount;

    if (potion_definitions[definition].effect_kind ==
        QMAJIK_EFFECT_DAMAGE_BONUS) {
        amount /= POTION_DAMAGE_DIVISOR;
        if (amount == 0)
            amount = QMAJIK_DEFINITION_REDUCTION_BASE;
        if (effect->magnitude + amount > POTION_DAMAGE_MAXIMUM)
            amount = 0;
    }
    if (potion_definitions[definition].effect_kind ==
        QMAJIK_EFFECT_TO_HIT_BONUS) {
        amount *= POTION_TO_HIT_MULTIPLIER;
        if (effect->magnitude + amount > POTION_TO_HIT_MAXIMUM)
            amount = 0;
    }
    if (potion_definitions[definition].effect_kind ==
            QMAJIK_EFFECT_POWER_BONUS &&
        effect->magnitude + amount > POTION_POWER_MAXIMUM)
        amount = 0;

    play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
    if (amount != 0) {
        strcpy(shared_message_buffer, boost_prefix);
        strcat(shared_message_buffer, format_item_display_name(item));
        strcat(shared_message_buffer, apply_observer_suffix);
        strcat(
            shared_message_buffer,
            potion_definitions[definition].gone_text);
        write_message_line(shared_message_buffer);
        effect->magnitude += amount;
    } else {
        write_message_line(potion_fades);
    }
    return 1;
}


#undef potion_definitions
/* ===== End inlined source: potion.c ===== */

/* ===== Begin inlined source: spawnone.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Random single-record map spawning recovered from MAJIK.EXE. */

enum random_area_burst_rule {
    RANDOM_AREA_BURST_ROLL = 10,
    RANDOM_AREA_BURST_PRIMARY_A_LIMIT = 4,
    RANDOM_AREA_BURST_PRIMARY_B_LIMIT = 6,
    RANDOM_AREA_BURST_VIEW_ADJUSTMENT = 1
};

extern unsigned char master_variant_table_end;
#define effect_variants \
    ((qmajik_action_definition far *)(&master_variant_table_end - \
                                      QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))

/* Spawn one area record on a random open square of the visible screen:
   pick kind 0x803e (4 in 10), else 0x803d (6 in 10 of the rest), else
   0x803f, with magnitude level/4+1, spread it over an area scaled down
   by the variant's divisor, then free the template record. */
int spawn_random_single_record(void)
{
    int scaled_value;
    int column;
    qmajik_pool_record far *record;
    register unsigned int kind;
    register int row;

    play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
    if (random_below(RANDOM_AREA_BURST_ROLL) <
        RANDOM_AREA_BURST_PRIMARY_A_LIMIT)
        kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_PRIMARY_A_INDEX);
    else if (random_below(RANDOM_AREA_BURST_ROLL) <
             RANDOM_AREA_BURST_PRIMARY_B_LIMIT)
        kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_PRIMARY_B_INDEX);
    else
        kind = QMAJIK_AREA_BURST_KIND(
            QMAJIK_AREA_BURST_PRIMARY_C_INDEX);

    scaled_value =
        (shared_game_state.dungeon_level /
             QMAJIK_AREA_BURST_LEVEL_DIVISOR +
         QMAJIK_AREA_BURST_BASE_MAGNITUDE) /
        effect_variants[kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
            .amount_divisor;
    record = make_record(kind, 0,
                         shared_game_state.dungeon_level /
                             QMAJIK_AREA_BURST_LEVEL_DIVISOR +
                             QMAJIK_AREA_BURST_BASE_MAGNITUDE,
                         0, 0);

    do {
        row = random_below(QMAJIK_VIEW_ROWS) + shared_game_state.view_top -
              RANDOM_AREA_BURST_VIEW_ADJUSTMENT;
        column = random_below(QMAJIK_VIEW_COLUMNS) +
                 shared_game_state.view_left -
                 RANDOM_AREA_BURST_VIEW_ADJUSTMENT;
    } while (shared_game_state.grid[row][column].terrain !=
             QMAJIK_TERRAIN_OCCUPIED);

    apply_bounded_area(record, scaled_value, row, column);
    free_record_chain(record);
    return 0;
}


#undef effect_variants
/* ===== End inlined source: spawnone.c ===== */

/* ===== Begin inlined source: mismode.c ===== */
#include "qapi.h"
#include "actors.h"
#include "gstate.h"

/* Select one of the three mutually exclusive low state bits, clearing
   the other two (image 0x33709; catalog SET_STATE). */
int set_record_state(qmajik_actor far *record, int mode)
{
    switch (mode) {
    case 1:
        record->state_flags |= 1;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
        break;
    case 2:
        record->state_flags |= 2;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
        break;
    case 4:
        record->state_flags |= 4;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
        break;
    default:
        return 0;
    }
    return 0;
}
/* ===== End inlined source: mismode.c ===== */

/* ===== Begin inlined source: modeclr.c ===== */
/* Segment-0x2f51 copy of the shared leaf routines (coreutil.c), recovered from MAJIK.EXE. */
/* Clear selected mode bits on a live creature. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_ITEM_SYSTEM
/* ===== Begin inlined source: coreutil.c ===== */
#if !defined(QMAJIK_SEGMENT) || \
        QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
#define QMAJIK_FAR_STRING_IMPLEMENTATION 1
#endif
#include "qapi.h"
#include "gstate.h"
#include "records.h"
/* Small game-owned leaf routines recovered directly from MAJIK.EXE. */

#include "coredef.h"

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clamp a panel coordinate to the 0..34 band (shims: 0x56B0). */
int clamp_panel_row(int panel_row)
{
    panel_row = panel_row < 0 ? 0 : panel_row;
    panel_row = panel_row > CORE_PANEL_ROW_MAXIMUM
        ? CORE_PANEL_ROW_MAXIMUM
        : panel_row;
    return panel_row;
}

/* Clamp a panel coordinate to the 0..76 band (shims: 0x56DD). */
int clamp_panel_column(int panel_column)
{
    panel_column = panel_column < 0 ? 0 : panel_column;
    panel_column = panel_column > CORE_PANEL_COLUMN_MAXIMUM
        ? CORE_PANEL_COLUMN_MAXIMUM
        : panel_column;
    return panel_column;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* The item factory's byte clear (image 0xD5D1; catalog 17). */
int clear_bytes(char far *where, int count)
{
    int index;

    for (index = 0; index < count; ++index) {
        *where = 0;
        ++where;
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Clamp a map row to the 0..99 grid. */
int clamp_map_row(int map_row)
{
    map_row = map_row < 0 ? 0 : map_row;
    map_row = map_row > QMAJIK_LAST_MAP_ROW ? QMAJIK_LAST_MAP_ROW : map_row;
    return map_row;
}

/* Clamp a map column to the 0..49 grid. */
int clamp_map_column(int map_column)
{
    map_column = map_column < 0 ? 0 : map_column;
    map_column = map_column > QMAJIK_LAST_MAP_COLUMN
                     ? QMAJIK_LAST_MAP_COLUMN : map_column;
    return map_column;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* The runtime's own far string copy (image 0x1D058; catalog COPY_TO). */
int strcpy(char far *destination, char far *source)
{
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}

/* Far string append (image 0x1D08A; catalog APPEND_TO). */
int strcat(char far *destination, char far *source)
{
    while (*destination != 0)
        ++destination;
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Effect-total callback (image 0x21C84): add the record's magnitude to
   the running total.  The candidate the total is being computed for
   arrives as a far-pointer word pair and is not read. */
int record_value_plus(int candidate_offset, int candidate_segment,
                      qmajik_pool_record far *record, int amount)
{
    return record->magnitude + amount;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* Far string length (image 0x1D0CA; catalog MEASURE_STRING). */
int strlen(char far *text)
{
    int length;

    length = 0;
    while (*text != 0) {
        ++length;
        ++text;
    }
    return length;
}

/* Far string comparison: zero when equal, one otherwise. */
int text_different(char far *left, char far *right)
{
    while (*left != 0) {
        if (*left != *right)
            goto different;
        ++left;
        ++right;
    }
    if (*right == 0)
        return 0;
different:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
/* True inside the playable map area, rows 1..98 and columns 1..48
   (image 0x9854; catalog IN_BOUNDS). */
int position_in_bounds(int row, int column)
{
    return column <= CORE_INTERIOR_COLUMN_MAXIMUM && column >= 1 &&
           row <= CORE_INTERIOR_ROW_MAXIMUM && row >= 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_CELL_LISTS
#define core_map_grid \
    (*(qmajik_map_grid_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Set a square's kind word to 2 (image 0xB980; catalog MARK_SQUARE).  Every
   recovered caller also supplies a level/context word, which this operation
   does not need. */
int mark_square(int row, int column, int ignored_level)
{
    core_map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
    return 0;
}

#undef core_map_grid
#endif

/* Creature-record view (catalog 3). */
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Clear mode bits on a creature, unless it is no longer there. */
int clear_other_flags(qmajik_actor far *record, unsigned char mask)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) == 0)
        record->modes &= ~mask;
    return 1;
}
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Roll `rolls` dice of `sides` faces onto a base (image 0x5923;
   catalog ROLL_DICE_POOL); zero faces returns the base alone. */
int roll_dice_total(int base, int rolls, int sides)
{
    int index;
    int total;

    total = 0;
    if (sides == 0)
        return base;
    for (index = 0; index < rolls; ++index)
        total += random_below(sides);
    return base + total;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_DISPLAY
/* Sweep the speaker from one frequency toward another in fixed steps. */
int play_tone_sweep(qmajik_speaker_frequency frequency,
                    qmajik_speaker_frequency end,
                    qmajik_tone_delay duration, int step)
{
    for (; frequency < end; frequency = frequency + step) {
        sound(frequency);
        delay(duration);
    }
    nosound();
    return 0;
}

/* Alternate two speaker tones a fixed number of times. */
int play_alternating_tones(qmajik_speaker_frequency first_frequency,
                           qmajik_speaker_frequency second_frequency,
                           qmajik_tone_delay duration, int repeats)
{
    int index;

    for (index = 0; index < repeats; ++index) {
        sound(first_frequency);
        delay(duration);
        sound(second_frequency);
        delay(duration);
    }
    nosound();
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Replace every character of a string with a random one from the
   58-character run starting at '@' (image 0xDECF). */
int randomize_text(char far *text)
{
    int index;

    for (index = 0; text[index] != 0; ++index) {
        text[index] = (char)random_below(CORE_RANDOM_TEXT_CHARACTER_COUNT) +
            '@';
    }
    return 0;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Decay a record's magnitude by a tenth each tick; unlink and recycle
   it from its square once the magnitude runs out. */
int decay_record(qmajik_pool_record far *owner,
                 qmajik_pool_record far *record)
{
    record->magnitude -= record->magnitude / CORE_RECORD_DECAY_DIVISOR;
    if (record->magnitude <= 0)
        unlink_and_recycle_record(owner);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* A record holding three far pointers and a trailing word from +0x0e
   on; not matched to a catalog family, so it remains private here. */
struct pointer_flags {
    char before_pointers[CORE_POINTER_RECORD_PREFIX_BYTES];
    void far *large;           /* +0x0e */
    void far *medium;          /* +0x12 */
    void far *small;           /* +0x16 */
    int extra;                 /* +0x1a */
};

/* Build a nibble-spaced mask of which of the record's three pointers
   and trailing word are set. */
unsigned pointer_flag_mask(struct pointer_flags far *record)
{
    unsigned pointer_mask;

    pointer_mask = 0;
    if (record->small != 0)
        pointer_mask |= CORE_POINTER_SMALL_PRESENT;
    if (record->medium != 0)
        pointer_mask |= CORE_POINTER_MEDIUM_PRESENT;
    if (record->large != 0)
        pointer_mask |= CORE_POINTER_LARGE_PRESENT;
    if (record->extra != 0)
        pointer_mask |= CORE_POINTER_EXTRA_PRESENT;
    return pointer_mask;
}
#endif
#endif
/* ===== End inlined source: coreutil.c ===== */
/* ===== End inlined source: modeclr.c ===== */

/* ===== Begin inlined source: fogwarn.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Fog-warning predicate recovered from MAJIK.EXE. */

enum fog_warning_rule {
    FOG_WARNING_SKIP_ROLL = 4,
    FOG_MESSAGE_ROLL = 10,
    FOG_FIRST_MESSAGE_LIMIT = 6
};

/* Game-state block view; only the hero pointer is used. */
#define shared_actor_state \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)

/* Warn the hero about fog: skipped for gone actors and freed records;
   three times in four one of two fog messages is printed. */
int warn_about_fog(qmajik_actor far *actor,
                   qmajik_pool_record far *condition)
{
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0 || condition->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(FOG_WARNING_SKIP_ROLL) - 1 &&
        shared_actor_state.hero == actor) {
        if (random_below(FOG_MESSAGE_ROLL) < FOG_FIRST_MESSAGE_LIMIT)
            write_message_line("the fog obscures your vision!");
        else
            write_message_line("a deep fog rises up!");
    }
    return 0;
}
/* ===== End inlined source: fogwarn.c ===== */
