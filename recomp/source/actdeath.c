#include "qapi.h"
#include "gstate.h"
/* Actor death, map removal, corpse creation, and reference cleanup. */

enum actor_death_rule {
    DEATH_PHRASE_COUNT = 7,
    DEATH_PHRASE_INDEX_ADJUSTMENT = 1,
    DEATH_SPECIAL_CREATURE_KIND = 0,
    DEATH_SPECIAL_CREATURE_VARIANT = 17,
    DEATH_MAIN_HAND_SLOT = 0,
    DEATH_OFF_HAND_SLOT = 1,
    DEATH_NEXT_EQUIPMENT_SLOT = 2,
    DEATH_HOARD_LEVEL_DIVISOR = 9,
    DEATH_HOARD_MINIMUM_SIZE = 1,
    DEATH_CORPSE_ROLL_FACES = 20,
    DEATH_CORPSE_ROLL_UNDER = 8,
    DEATH_CORPSE_ITEM_CLASS = 0,
    DEATH_CORPSE_ITEM_KIND = 0,
    DEATH_CORPSE_ITEM_VARIANT = 0,
    DEATH_CORPSE_ENCHANTMENT = 0
};

#define death_shared shared_game_state
/* These two tables are populated by the recovered game-data initializer. */
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define death_definition_groups (*(qmajik_actor_kind near (*)[1])((unsigned char near *)&bestiary_data + 12612))
#define death_phrases (*(char far * near (*)[DEATH_PHRASE_COUNT])((unsigned char near *)&bestiary_data + 13714))
#else
qmajik_actor_kind death_definition_groups[1];
char far *death_phrases[DEATH_PHRASE_COUNT];
#endif
extern char far shared_message_buffer[];
#define death_message_buffer shared_message_buffer

#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern int read_key_code(void);
#endif
#ifndef __clang__
extern void draw_six_line_panel(void);
#endif
#ifndef __clang__
extern void draw_experience(qmajik_actor far *actor);
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern void refresh_death_actor(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern char far *strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern char far *strcat(char far *destination, char far *source);
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern char far *death_actor_name(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern void detach_death_actor(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void add_object_chain_to_cell(int row, int column, void far *object);
#endif
#ifndef __clang__
extern int drop_hoard();
#endif
#ifndef __clang__
extern void far *manufacture_item();
#endif
/* Fills the prepare_record slots: kind to +0x08, strength to +0x10,
   magnitude to +0x12, tag to +0x0e, handler to +0x0a. */
#ifndef __clang__
extern void attach_item_effect(void far *record, int kind,
                                   int strength, int magnitude,
                                   int tag, int handler);
#endif
#ifndef __clang__
extern int place_on_map();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int release_name_slots();
#endif
#ifndef __clang__
extern int remove_creature_at();
#endif

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define dead_player_message ((char near *)&bestiary_data + 17272)
#define escape_key_message ((char near *)&bestiary_data + 17309)
#define pet_death_message ((char near *)&bestiary_data + 17327)
#define death_prefix ((char near *)&bestiary_data + 17356)
#define missing_record_message ((char near *)&bestiary_data + 17361)
#else
static char dead_player_message[] =
    "you are dead, hit <esc> to exit game";
static char escape_key_message[] = "press escape key!";
static char pet_death_message[] = "some way to treat your pets!";
static char death_prefix[] = "The ";
static char missing_record_message[] = "km1";
#endif

/* Kills a creature.  The hero's death loops on escape; a leaderless kill
   pays its experience to the hero; the death of a pet (a creature with a
   leader) only draws a scolding.  The victim's pack and equipment drop on
   its square (an item filling two slots is cleared from its twin), loot
   may spawn unless the template's modes bit 4 withholds it, and on a
   corpse roll a corpse item is left carrying a corpse-identity record with the
   victim's kind and variant (format_corpse_name reads it back).  Every
   survivor that had the victim as leader or quarry is unlinked, the
   follower-position, follower-duration, and bond effects are stripped, the
   victim's creature-name slot is released, and the square is redrawn.
   Returns the corpse, if one was made. */
void far *destroy_actor(qmajik_actor far *actor)
{
    void far *dropped_object;
    void far * far *slot;
    qmajik_actor far *survivor;
    void far *effect;
    qmajik_actor_template far *definition;
    register int index;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 0;

    if (death_shared.hero == actor) {
        write_message_line(dead_player_message);
        play_sound_effect(QMAJIK_SOUND_PATTERN_TONES);
        while (read_key_code() != QMAJIK_KEY_ESCAPE)
            write_message_line(escape_key_message);
        draw_six_line_panel();
    }

    if (death_shared.focus_actor == death_shared.hero &&
        actor->leader == 0) {
        death_shared.focus_actor->stats->experience +=
            actor->stats->experience;
        draw_experience(death_shared.focus_actor);
        refresh_death_actor(death_shared.focus_actor);
    }

    if (death_shared.focus_actor == death_shared.hero &&
        actor->leader != 0)
        write_message_line(pet_death_message);

    strcpy(death_message_buffer, death_prefix);
    strcat(death_message_buffer, death_actor_name(actor));
    index = random_below(DEATH_PHRASE_COUNT) -
        DEATH_PHRASE_INDEX_ADJUSTMENT;
    strcat(death_message_buffer, death_phrases[index]);
    if (find_visible_actor(death_shared.hero->row,
                           death_shared.hero->column,
                           actor->row, actor->column) != 0)
        write_message_line(death_message_buffer);

    draw_experience(death_shared.hero);

    /* Kind zero, variant 17 is the creature create_level_cell_entity
       plants; its death clears mode bit 4 on the hero. */
    if (actor->kind_index == DEATH_SPECIAL_CREATURE_KIND &&
        actor->variant == DEATH_SPECIAL_CREATURE_VARIANT)
        death_shared.hero->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;

    if (actor->inventory != 0) {
        add_object_chain_to_cell(actor->row, actor->column,
                            actor->inventory);
        actor->inventory = 0;
    }

    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            dropped_object = *slot;
            if (dropped_object != 0) {
                if (index == DEATH_MAIN_HAND_SLOT &&
                    actor->equipment_slots[DEATH_OFF_HAND_SLOT] ==
                        dropped_object)
                    actor->equipment_slots[DEATH_OFF_HAND_SLOT] = 0;
                if (index == DEATH_OFF_HAND_SLOT &&
                    actor->equipment_slots[DEATH_NEXT_EQUIPMENT_SLOT] ==
                        dropped_object)
                    actor->equipment_slots[DEATH_NEXT_EQUIPMENT_SLOT] = 0;
                add_object_chain_to_cell(actor->row, actor->column, dropped_object);
                *slot = 0;
            }
            ++slot;
        }
    }

    definition = death_definition_groups[actor->kind_index].variants;
    if ((definition[actor->variant].modes &
         QMAJIK_CREATURE_WITHHOLDS_DEATH_LOOT) == 0)
        drop_hoard(actor->level,
                   actor->level / DEATH_HOARD_LEVEL_DIVISOR +
                       DEATH_HOARD_MINIMUM_SIZE,
                             actor->row, actor->column);

    dropped_object = 0;
    if (random_below(DEATH_CORPSE_ROLL_FACES) <
        DEATH_CORPSE_ROLL_UNDER) {
        dropped_object = manufacture_item(
            DEATH_CORPSE_ITEM_CLASS, DEATH_CORPSE_ITEM_KIND,
            DEATH_CORPSE_ITEM_VARIANT, actor->level,
            DEATH_CORPSE_ENCHANTMENT,
            QMAJIK_RANDOM_CHOICE);
        if (dropped_object != 0) {
            attach_item_effect(dropped_object, QMAJIK_EFFECT_CORPSE_IDENTITY,
                               actor->kind_index, actor->variant,
                               QMAJIK_TAG_NONE, QMAJIK_HANDLER_NONE);
            place_on_map(actor->row, actor->column, dropped_object);
        }
    }

    survivor = death_shared.creature_list;
    while (survivor != 0) {
        if (survivor->quarry == actor)
            survivor->quarry = 0;
        if (survivor->leader == actor) {
            survivor->leader = 0;
            effect = find_record_by_kind(
                survivor->effects, QMAJIK_EFFECT_FOLLOWER_POSITION);
            if (effect != 0)
                detach_and_free_effect(survivor, effect);
            else
                write_message_line(missing_record_message);

            effect = find_record_by_kind(
                survivor->effects, QMAJIK_EFFECT_FOLLOWER_DURATION);
            if (effect != 0)
                detach_and_free_effect(survivor, effect);

            effect = find_record_by_kind(
                survivor->effects, QMAJIK_EFFECT_FOLLOWER_BOND);
            if (effect != 0)
                detach_and_free_effect(survivor, effect);
        }
        survivor = survivor->next;
    }

    release_name_slots(actor);
    remove_creature_at(actor->row, actor->column);
    return dropped_object;
}
