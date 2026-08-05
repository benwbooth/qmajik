#include "qapi.h"
#include "items.h"
#include "gstate.h"
/* Thrown-item impact, damage, messaging, and breakage handling,
   recovered from MAJIK.EXE. */

/* 33-byte variant descriptor (catalog 7) with the throw-damage dice
   at +0x0a and the flag word at +0x1f (0x100: roll the dice). */
/* Eleven-byte kind entry from a class table (catalog 7). */

extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define impact_definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define impact_message_buffer shared_message_buffer

#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern long find_visible_actor(int first_row, int first_column, int second_row, int second_column);
#endif
#ifndef __clang__
extern char far *format_item_display_name(void far *item);
#endif
#ifndef __clang__
extern char far *describe_related_owner(void far *actor);
#endif
#ifndef __clang__
extern int sprintf(char far *destination, char far *format, ...);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int place_on_map();
#endif
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#ifndef __clang__
extern void detach_and_free_effect(qmajik_actor far *actor,
                                   qmajik_pool_record far *record);
#endif
#ifndef __clang__
extern int roll_dice_total(int base, int count, int sides);
#endif
#ifndef __clang__
extern int any_effect_handles(void far *records, int kind, void far *owner);
#endif
#ifndef __clang__
extern void far *find_record_by_tag();
#endif
#ifndef __clang__
extern int intercept_damage_with_shield();
#endif
#ifndef __clang__
extern int total_actor_effect(void far *actor, int requested_tag,
                              int base_value);
#endif
#ifndef __clang__
extern int apply_material_reaction(qmajik_actor far *actor,
                                   qmajik_item far *item, int amount);
#endif
#ifndef __clang__
extern int can_see_coordinate(void far *actor, int row, int column);
#endif
#ifndef __clang__
extern int set_record_state(void far *record, int mode);
#endif
#ifndef __clang__
extern void far *destroy_actor(void far *actor);
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern void far *remove_actor_record(void far *actor, void far *source);
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define other_actor_impact_format ((char near *)&command_message_data + 2503)
#define player_impact_format ((char near *)&command_message_data + 2519)
#define shattered_impact_message ((char near *)&command_message_data + 2534)
#define interrupted_impact_message ((char near *)&command_message_data + 2549)
#define waking_impact_format ((char near *)&command_message_data + 2574)
#define waking_impact_suffix ((char near *)&command_message_data + 2581)
#else
static char other_actor_impact_format[] = "the%s hits the ";
static char player_impact_format[] = "the%s hits you";
static char shattered_impact_message[] = "it shatters!!!";
static char interrupted_impact_message[] = "the spell is interrupted";
static char waking_impact_format[] = "the %s";
static char waking_impact_suffix[] = " wakes up";
#endif

/* Land a flying item on the actor's square. The victim rounds on the
   thrower (and stops never-noticing); a visible hit is announced. The
   item settles on the map and, unless flag-word 0x80 protects it, may
   shatter (11-in-20 with a 0x41c handler present) instead of hurting.
   Damage is the descriptor's dice under flag 0x100, else size/7+1,
   then runs the shield, the 0x40a armour percentage and the material
   reaction before landing on hit points. A hit interrupts the hero's
   casting, wakes a sleeper, can kill, and a small (size under 20)
   item breaks 3-in-10. */
int resolve_item_impact(qmajik_actor far *actor,
                        qmajik_item far *item)
{
    qmajik_item_variant far *definition;
    qmajik_item_variant far *variants;
    qmajik_pool_record far *record;
    register int amount;
    register int armour;     /* percent of the damage soaked */

    if ((shared_game_state.hero != actor &&
         (shared_game_state.focus_actor == shared_game_state.hero ||
          shared_game_state.focus_actor->leader != 0)) ||
        (shared_game_state.focus_actor->leader != 0 && actor->leader == 0)) {
        actor->quarry = shared_game_state.focus_actor;
        actor->modes &= QMAJIK_CREATURE_CAN_NOTICE_MASK;
    }

    play_sound_effect(QMAJIK_SOUND_CRASH_REPEATED);
    if (find_visible_actor(shared_game_state.hero->row,
                                shared_game_state.hero->column,
                                actor->row, actor->column) != 0) {
        if (shared_game_state.hero != actor) {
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

    place_on_map(actor->row, actor->column, item);
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    if ((record = find_record_by_kind(
             actor->effects, QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(actor, record);

    amount = 0;
    variants = impact_definition_groups[item->item_class][item->kind].variants;
    definition = &variants[item->variant];
    if ((definition->flags & QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) != 0) {
        amount += roll_dice_total(definition->secondary_dice_base,
                                    definition->secondary_dice_count,
                                    definition->secondary_dice_faces);
    } else {
        amount = item->appearance / QMAJIK_IMPACT_SIZE_DIVISOR +
            QMAJIK_IMPACT_BASE_DAMAGE;
    }

    any_effect_handles(item->effects, QMAJIK_TAG_ITEM_IMPACT, actor);
    if (item->flags != QMAJIK_ITEM_IMPACT_PROTECTED &&
        random_below(QMAJIK_IMPACT_SHATTER_ROLL_FACES) <
            QMAJIK_IMPACT_SHATTER_ROLL_UNDER &&
        find_record_by_tag(item->effects, QMAJIK_TAG_ITEM_SHATTER) != 0) {
        if (can_see_coordinate(shared_game_state.hero,
                                       actor->row, actor->column) != 0)
            write_message_line(shattered_impact_message);
        play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
        any_effect_handles(item->effects, QMAJIK_TAG_ITEM_SHATTER, item);
        goto damage_item;
    }

    amount = intercept_damage_with_shield(actor, amount);
    armour = total_actor_effect(actor, QMAJIK_EFFECT_ARMOUR,
                                   actor->stats->armour_base);
    amount = amount - (amount * armour) / QMAJIK_PERCENT_ROLL_FACES;
    amount = apply_material_reaction(actor, item, amount);
    actor->stats->hit_points -= amount;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        (actor->state_flags & QMAJIK_CREATURE_HUNTING) == 0) {
        if (shared_game_state.hero == actor) {
            if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
                write_message_line(interrupted_impact_message);
                set_record_state(actor, QMAJIK_STATE_START_HUNTING);
            }
        } else if ((actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
            sprintf(impact_message_buffer,
                                  waking_impact_format,
                                  describe_related_owner(actor));
            strcat(impact_message_buffer,
                                  waking_impact_suffix);
            write_message_line(impact_message_buffer);
            set_record_state(actor, QMAJIK_STATE_START_HUNTING);
        }
    }

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 && actor->stats->hit_points < 0)
        destroy_actor(actor);

    if (random_below(QMAJIK_IMPACT_WEAR_ROLL_FACES) <
            QMAJIK_IMPACT_WEAR_ROLL_UNDER &&
        item->appearance < QMAJIK_IMPACT_FRAGILE_SIZE_LIMIT &&
        item->flags != QMAJIK_ITEM_IMPACT_PROTECTED) {
damage_item:
        remove_actor_record(item, 1L);
    }
    return 1;
}

#undef impact_message_buffer
#undef impact_definition_groups
