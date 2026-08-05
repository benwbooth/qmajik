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
#ifndef __clang__
extern qmajik_item far *manufacture_item(
    int item_class, int kind, int variant_index, int level,
    int enchantment_index, int property_group);
#endif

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
