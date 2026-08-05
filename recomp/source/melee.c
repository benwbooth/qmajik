#include "items.h"
#include "gstate.h"
/* Melee-hit damage, weapon wear, armour, and defender reactions,
   recovered from MAJIK.EXE. */

enum melee_layout {
    MELEE_STATS_AFTER_STRENGTH = 5
};

enum melee_rule {
    MELEE_STRENGTH_DAMAGE_THRESHOLD = 18,
    MELEE_STRENGTH_DAMAGE_DIVISOR = 2,
    MELEE_NONHERO_ARMOUR_MULTIPLIER = 3,
    MELEE_MAXIMUM_ARMOUR_PERCENT = 90,
    MELEE_PERCENT_SCALE = 100,
    MELEE_WEAPON_DAMAGE_ROLLED = 1,
    MELEE_HEALTH_MESSAGE_MINIMUM_TIER = 2,
    MELEE_PAIN_ROLL = 20,
    MELEE_PAIN_LIMIT = 3
};

typedef int melee_damage_points;
typedef int melee_armour_percent;

/* Partial pool-record view of an effect on a chain. */
struct melee_effect {
    struct melee_effect far *next;      /* +0x00 chain link */
    struct melee_effect far *previous;  /* +0x04 backward link */
    unsigned int kind;                  /* +0x08 record kind */
    int handler;                        /* +0x0a handler-table index */
    unsigned int flags;                 /* +0x0c attach flags */
    int tag;                            /* +0x0e second identifier */
};

/* Partial view of the 28-byte creature stats block (recomp/NAMING.md). */
struct melee_statistics {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];
                                         /* +0x00 working base stats */
    unsigned char strength;             /* +0x06 first base stat */
    unsigned char other_base_stats[MELEE_STATS_AFTER_STRENGTH];
                                         /* +0x07 remaining base stats */
    unsigned char to_hit;               /* +0x0c seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10 current hit points */
    unsigned char morale;               /* +0x12 */
    unsigned char mana;                 /* +0x13 */
    long experience;                    /* +0x14 */
    unsigned char pace_now;             /* +0x18 working pace */
    unsigned char pace;                 /* +0x19 pace trait */
    unsigned char stealth;              /* +0x1a */
    unsigned char armour_base;          /* +0x1b base the kind-0x40a armour total adds to */
};

/* Item-record view of a wielded weapon (recomp/NAMING.md). */
/* The first two of the sixteen equipment-slot pointers. */
struct melee_equipment {
    qmajik_item far *main_hand;
    qmajik_item far *off_hand;
};

/* Creature-record view of attacker and defender (recomp/NAMING.md). */
struct melee_actor {
    struct melee_actor far *next;           /* +0x00 chain link */
    struct melee_actor far *previous;       /* +0x04 backward link */
    struct melee_effect far *effects;       /* +0x08 the creature's effect chain */
    struct melee_actor far *owner;          /* +0x0c the creature it serves; null = wild */
    struct melee_actor far *quarry;         /* +0x10 what it has fixed on */
    struct melee_statistics far *stats;     /* +0x14 the stats block above */
    void far *inventory;                    /* +0x18 carried-item chain */
    struct melee_equipment far *equipment;  /* +0x1c equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];
                                             /* +0x20 allocator-cleared words */
    int stored_moves;                       /* +0x24 banked turn credit */
    unsigned char variant;                  /* +0x26 variant template; the hero's character class */
    unsigned char kind_index;               /* +0x27 creature-kind index; 0 = the hero's kind */
    unsigned char level;                    /* +0x28 */
    unsigned char armour;                   /* +0x29 */
    unsigned char shield;                   /* +0x2a */
    unsigned char row;                      /* +0x2b the square it stands on */
    unsigned char column;                   /* +0x2c */
    unsigned char state_flags;              /* +0x2d 1 hunting, 2 asleep, 4 casting, 0x80 gone */
    unsigned char glyph;                    /* +0x2e */
    unsigned char temperament;              /* +0x2f chase-ladder rank */
    unsigned char modes;                    /* +0x30 bit 1 = never notices */
};

/* 33-byte item variant descriptor (catalog 7). */
/* Eleven-byte kind entry from a class table (catalog 7). */
/* Game-state block view; only the hero pointer at +0x143 is read. */
struct melee_shared_state {
    char before_hero[QMAJIK_HERO_POINTER_OFFSET];            /* the game-state block head — unread here */
    struct melee_actor far *hero;       /* +0x143 the hero pointer */
};

#define melee_shared (*(struct melee_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char item_definition_data;
/* The per-class kind tables at 0x4_4C67 (catalog 7). */
#define melee_class_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
typedef int (far *melee_handler)(
    struct melee_actor far *actor, struct melee_effect far *record);
extern unsigned char master_variant_table_end;
/* The handler table at 0x4_E121, indexed by a record's +0x0a word. */
#define melee_handlers \
    ((melee_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
extern char far shared_message_buffer[];
#define melee_message_buffer shared_message_buffer

char health_mortally_injured_message[] = " mortally injured!";
char health_slightly_hurt_message[] = " slightly hurt!";
char health_badly_damaged_message[] = " badly damaged!";
char health_wounded_message[] = " wounded!";
char health_seriously_wounded_message[] = " seriously wounded!";
char health_severely_injured_message[] = " severely injured!";
char corrosion_message[] = "the poison corrodes the weapon";
char crumble_message[] = "the weapon crumbles!";
char damage_message_format[] = "you do %d hit points of damage.";
char health_the_message[] = "the ";
char health_monster_message[] = "monster";
char health_is_message[] = " is";
char health_you_are_message[] = "you are";
char pain_message[] = "it screams out in pain!";
char melee_interrupted_message[] = "the spellcast is interrupted!";
char wakes_message[] = "it wakes up!";
#ifndef QMAJIK_POOL_HEALTH_TABLE_DEFINED
char far *melee_health_messages[] = {
    health_mortally_injured_message,
    health_slightly_hurt_message,
    health_badly_damaged_message,
    health_wounded_message,
    health_seriously_wounded_message,
    health_severely_injured_message
};
#endif

extern int total_actor_effect(struct melee_actor far *actor,
                               int kind, int seed);
extern struct melee_effect far *find_record_by_kind(
    struct melee_effect far *effects, int kind);
extern struct melee_effect far *find_record_by_tag(
    struct melee_effect far *effects, int tag);
extern void play_sound_effect(qmajik_sound_effect sound);
extern void write_message_line(char far *message);
extern int remove_actor_record();
extern int roll_dice_total(int base, int count, int sides);
extern void any_effect_handles(struct melee_effect far *effects,
                                 int tag,
                                 struct melee_actor far *target);
extern int apply_material_reaction(struct melee_actor far *target,
                                qmajik_item far *item, int damage);
extern int resolve_actor_attack(struct melee_actor far *attacker,
                                  struct melee_actor far *defender);
extern int intercept_damage_with_shield(struct melee_actor far *actor, int damage);
extern void sprintf(char far *destination,
                                 char far *format, ...);
extern void strcpy(char far *destination, char far *source);
extern void strcat(char far *destination, char far *source);
extern char far *describe_related_owner(struct melee_actor far *actor);
extern int find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern void visible_actor_reaction(struct melee_actor far *actor);
extern int random_below(int maximum);
extern void create_actor_position_record(struct melee_actor far *actor);
extern void destroy_actor(struct melee_actor far *actor);
extern void detach_and_free_effect(struct melee_actor far *actor,
                                struct melee_effect far *record);
extern void set_record_state(struct melee_actor far *actor, int state);

/* Resolve a landed melee hit.  Damage builds from the strength total
   (the amount over 18, halved) and the damage total, plus each wielding
   hand's weapon dice; a poison effect on a weapon
   corrodes it a point per hit until it crumbles.  Only a hero of the
   listed classes with strength past 18 swings the off-hand weapon too.
   The defender's armour totals (grip resistance tripled off-hero, then armour,
   each capped at 90%) shave the damage before it lands; the hit then
   drives the health-tier message, pain squeal, possible death, waking
   or spell interruption, and finally puts the defender in hunting mode
   (hunting). */
int melee_apply_hit_damage(struct melee_actor far *attacker,
                           struct melee_actor far *defender)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_variant far *descriptors;
    qmajik_item far *item = 0;
    struct melee_effect far *run_record;
    struct melee_effect far *on_damage;
    int remaining_health;
    int health_tier;
    int strength;
    int variant;
    int weapon_rolled;
    register melee_damage_points damage = 0;
    register melee_armour_percent armour;

    strength = total_actor_effect(
        attacker, QMAJIK_TAG_STRENGTH, attacker->stats->strength);
    damage += (strength - MELEE_STRENGTH_DAMAGE_THRESHOLD) /
              MELEE_STRENGTH_DAMAGE_DIVISOR;
    damage = damage < 0 ? 0 : damage;
    damage += total_actor_effect(
        attacker, QMAJIK_TAG_DAMAGE_BONUS, attacker->stats->damage);

    armour = total_actor_effect(defender,
                                QMAJIK_EFFECT_GRIP_RESISTANCE, 0);
    if (defender != melee_shared.hero)
        armour *= MELEE_NONHERO_ARMOUR_MULTIPLIER;
    armour = armour > MELEE_MAXIMUM_ARMOUR_PERCENT
                 ? MELEE_MAXIMUM_ARMOUR_PERCENT
                 : armour;

    if (attacker->equipment == 0)
        goto apply_damage;
    weapon_rolled = 0;
    if (attacker->equipment->main_hand == 0)
        goto offhand_gate;

    item = attacker->equipment->main_hand;
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_POISON) != 0) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        if (attacker == melee_shared.hero)
            write_message_line(corrosion_message);
        --item->quality;
        if (item->quality <= 0) {
            if (attacker->equipment->main_hand ==
                attacker->equipment->off_hand)
                attacker->equipment->off_hand = 0;
            attacker->equipment->main_hand = 0;
            if (attacker == melee_shared.hero)
                write_message_line(crumble_message);
            item->row = 0;
            item->column = 0;
            remove_actor_record(item, 0);
        }
    }

    descriptors = melee_class_tables[item->item_class][item->kind].variants;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) != 0) {
        damage += roll_dice_total(descriptor->secondary_dice_base,
                                  descriptor->secondary_dice_count,
                                  descriptor->secondary_dice_faces);
        weapon_rolled = MELEE_WEAPON_DAMAGE_ROLLED;
    }
    any_effect_handles(item->effects, QMAJIK_TAG_ITEM_IMPACT, defender);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

offhand_gate:
    variant = attacker->variant;
    if (weapon_rolled != 0) {
        if (attacker->kind_index != QMAJIK_HERO_KIND)
            goto apply_damage;
        if (strength <= MELEE_STRENGTH_DAMAGE_THRESHOLD)
            goto apply_damage;
        if (variant != QMAJIK_CLASS_ROW_01 &&
            variant != QMAJIK_CLASS_ROW_21 &&
            variant != QMAJIK_CLASS_ROW_04 &&
            variant != QMAJIK_CLASS_ROW_05 &&
            variant != QMAJIK_CLASS_ROW_03 &&
            variant != QMAJIK_CLASS_ROW_13 &&
            variant != QMAJIK_CLASS_ROW_15 &&
            variant != QMAJIK_CLASS_ROW_06)
            goto apply_damage;
    }
    if (attacker->equipment->off_hand == 0)
        goto apply_damage;
    if (attacker->equipment->off_hand == attacker->equipment->main_hand)
        goto apply_damage;

    item = attacker->equipment->off_hand;
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_POISON) != 0) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        if (attacker == melee_shared.hero)
            write_message_line(corrosion_message);
        --item->quality;
        if (item->quality <= 0) {
            attacker->equipment->off_hand = 0;
            if (attacker == melee_shared.hero)
                write_message_line(crumble_message);
            item->row = 0;
            item->column = 0;
            remove_actor_record(item, 0);
        }
    }

    descriptors = melee_class_tables[item->item_class][item->kind].variants;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) == 0)
        goto apply_damage;
    if (weapon_rolled != 0) {
        if (resolve_actor_attack(attacker, defender) == 0)
            goto apply_damage;
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
    }
    damage += roll_dice_total(descriptor->secondary_dice_base,
                              descriptor->secondary_dice_count,
                              descriptor->secondary_dice_faces);
    any_effect_handles(item->effects, QMAJIK_TAG_ITEM_IMPACT, defender);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

apply_damage:
    /* A tag-0x405 record reacts to incoming damage through its handler. */
    on_damage = find_record_by_tag(defender->effects, QMAJIK_TAG_TOUCH_PRIMARY);
    if (on_damage != 0)
        melee_handlers[on_damage->handler](defender, on_damage);

    damage = intercept_damage_with_shield(defender, damage);
    armour += total_actor_effect(
        defender, QMAJIK_TAG_ARMOUR_OR_POWER, defender->stats->armour_base);
    armour = armour > MELEE_MAXIMUM_ARMOUR_PERCENT
                 ? MELEE_MAXIMUM_ARMOUR_PERCENT
                 : armour;
    damage = damage - (damage * armour) / MELEE_PERCENT_SCALE;
    damage = damage < 0 ? 0 : damage;
    defender->stats->hit_points -= damage;
    remaining_health = defender->stats->hit_points;

    if (attacker == melee_shared.hero) {
        sprintf(melee_message_buffer,
                             damage_message_format, damage);
        write_message_line(melee_message_buffer);
    }

    if (remaining_health > 0)
        health_tier = defender->stats->maximum_hit_points / remaining_health;
    else
        health_tier = 0;

    if (health_tier == 0 ||
        health_tier >= MELEE_HEALTH_MESSAGE_MINIMUM_TIER) {
        if (defender != melee_shared.hero) {
            strcpy(melee_message_buffer, health_the_message);
            if (find_visible_actor(
                    melee_shared.hero->row, melee_shared.hero->column,
                    defender->row, defender->column) != 0)
                strcat(melee_message_buffer,
                                     describe_related_owner(defender));
            else
                strcat(melee_message_buffer,
                                     health_monster_message);
            strcat(melee_message_buffer, health_is_message);
        } else {
            strcpy(melee_message_buffer,
                               health_you_are_message);
        }
        if (health_tier < QMAJIK_HEALTH_TIER_MAXIMUM_INDEX)
            strcat(melee_message_buffer,
                                 melee_health_messages[health_tier]);
        else
            strcat(melee_message_buffer,
            melee_health_messages[QMAJIK_HEALTH_TIER_MAXIMUM_INDEX]);

        if (defender == melee_shared.hero ||
            find_visible_actor(
                melee_shared.hero->row, melee_shared.hero->column,
                defender->row, defender->column) != 0)
            write_message_line(melee_message_buffer);
    }

    if (defender == melee_shared.hero) {
        visible_actor_reaction(defender);
    } else if (defender->owner == 0 &&
               random_below(MELEE_PAIN_ROLL) < MELEE_PAIN_LIMIT) {
        write_message_line(pain_message);
        create_actor_position_record(defender);
    }

    if (defender->stats->hit_points < 0)
        destroy_actor(defender);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    /* Being hit stops the defender's running effect. */
    if ((run_record = find_record_by_kind(
             defender->effects, QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(defender, run_record);

    if (defender == melee_shared.hero || defender->owner != 0) {
        if ((defender->state_flags & QMAJIK_CREATURE_HUNTING) != 0)
            return 1;
        if (find_visible_actor(
                melee_shared.hero->row, melee_shared.hero->column,
                defender->row, defender->column) != 0) {
            if ((defender->state_flags & QMAJIK_CREATURE_CASTING) != 0)
                write_message_line(melee_interrupted_message);
            else
                write_message_line(wakes_message);
        }
    } else {
        defender->modes &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
        if ((defender->state_flags & QMAJIK_CREATURE_ASLEEP) != 0 &&
            find_visible_actor(
                melee_shared.hero->row, melee_shared.hero->column,
                defender->row, defender->column) != 0)
            write_message_line(wakes_message);
    }
    set_record_state(defender, QMAJIK_CREATURE_HUNTING);
    return 1;
}
