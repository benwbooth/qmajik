#include "items.h"
#include "gstate.h"
/* Actor-to-actor attack resolution recovered from MAJIK.EXE. */

/* 28-byte stats block view (catalog 4); the status panel pairs base
   stat +0x07 with effect 0x41e (dexterity) and +0x0c with 0x408 (to hit). */
struct attack_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];
    unsigned char strength_base;        /* +0x06 */
    unsigned char dexterity_base;       /* +0x07 */
    unsigned char other_bases[QMAJIK_REMAINING_BASE_STAT_COUNT];
    unsigned char to_hit;               /* +0x0c: the to-hit seed */
};

/* Item record view (recomp/NAMING.md item family). */
struct attack_item {
    struct attack_item far *next;       /* +0x00 */
    struct attack_item far *previous;   /* +0x04 */
    unsigned int level;                 /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10 */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
};

/* The first two of the sixteen equipment slots; the captions at
   menu_display_data+0x12da name them right hand and left hand. */
struct attack_equipment {
    struct attack_item far *right_hand;
    struct attack_item far *left_hand;
};

/* Creature record (recomp/NAMING.md). */
struct attack_actor {
    struct attack_actor far *next;      /* +0x00 */
    struct attack_actor far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's effect chain */
    void far *owner;                    /* +0x0c */
    struct attack_actor far *quarry;    /* +0x10: what it has fixed on */
    struct attack_stats far *stats;     /* +0x14 */
    void far *pack;                     /* +0x18 */
    struct attack_equipment far *equipment;     /* +0x1c: equipment-slot pointers */
    unsigned char allocator_cleared_bytes[QMAJIK_ALLOCATOR_CLEARED_BYTES];
    int action_count;                   /* +0x24: turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: bit 2 = asleep/banked */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: 0x10 airborne - harder to hit */
};

/* 33-byte variant descriptor (catalog 7): the dice words and the flag
   word (bit 0x100 = the weapon carries to-hit dice). */
/* Eleven-byte kind entry from a class table (catalog 7). */
/* Effect record view; only the magnitude is read. */
struct attack_effect {
    char record_header[QMAJIK_EFFECT_MAGNITUDE_OFFSET];
    int magnitude;                      /* +0x12 */
};

extern unsigned char item_definition_data;
#define attack_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
        QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define hero \
    (*(struct attack_actor far * far *)(QMAJIK_GAME_DATA_BASE + \
        QMAJIK_HERO_POINTER_OFFSET))
extern char far shared_message_buffer[];
#define attack_message_buffer shared_message_buffer

extern int roll_dice_total(int base, int dice_count, int dice_faces);
extern int find_visible_actor(int first_row, int first_column,
                              int second_row, int second_column);
extern int random_below(int upper);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *describe_related_owner(struct attack_actor far *actor);
extern void write_message_line(char far *message);
extern void set_record_state(struct attack_actor far *actor,
                               int enabled);
extern int pace_after_effects(struct attack_actor far *actor);

char attack_message_start[] = "you ";
char attack_hit_message[] = "hit the ";
char attack_miss_message[] = "try to hit the ";
char attack_hidden_target[] = "monster";
char attack_message_end[] = "!";

/* Roll the attack: a helpless target (kind 0x4b or 0x4a effect) is hit
   at 91%; otherwise chance = effective to-hit (effect 0x408 over the
   +0x0c seed) plus each held weapon's to-hit dice (descriptor flag
   0x100), plus the attacker's effective dexterity minus the target's,
   plus the target's kind-0x411 modifier, +20 when the target cannot
   see the attacker, minus a kind-0x8f penalty and 10 more when the
   target is airborne, clamped to 6..95.  The hero's swing prints its
   message, a sleeping target wakes with banked move credit, and the
   target fixes on its attacker.  Returns 1 on a hit. */
int resolve_actor_attack(struct attack_actor far *attacker,
                         struct attack_actor far *target)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_variant far *descriptors;
    struct attack_item far *item;
    struct attack_effect far *effect;
    int attack_hit;
    register int chance;
    register int effective_dexterity;

    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);

    if (find_record_by_kind(
            target->effects, QMAJIK_EFFECT_HELPLESS_PRIMARY) != 0 ||
        find_record_by_kind(
            target->effects, QMAJIK_EFFECT_HELPLESS_SECONDARY) != 0) {
        chance = QMAJIK_HELPLESS_TARGET_HIT_CHANCE;
    } else {
        chance = total_actor_effect(attacker, QMAJIK_TAG_TO_HIT_BONUS,
                                    attacker->stats->to_hit);

        if (attacker->equipment != 0) {
            if (attacker->equipment->right_hand != 0) {
                item = attacker->equipment->right_hand;
                descriptors =
                    (attack_groups[item->item_class] + item->kind)->variants;
                descriptor = descriptors + item->variant;
                if ((descriptor->flags &
                     QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) != 0)
                    chance += roll_dice_total(
                        descriptor->primary_dice_base, descriptor->primary_dice_count,
                        descriptor->primary_dice_faces);
            }

            if (attacker->equipment->left_hand != 0 &&
                attacker->equipment->left_hand !=
                    attacker->equipment->right_hand) {
                item = attacker->equipment->left_hand;
                descriptors =
                    (attack_groups[item->item_class] + item->kind)->variants;
                descriptor = descriptors + item->variant;
                if ((descriptor->flags &
                     QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) != 0)
                    chance += roll_dice_total(
                        descriptor->primary_dice_base, descriptor->primary_dice_count,
                        descriptor->primary_dice_faces);
            }
        }

        effective_dexterity = total_actor_effect(
            attacker, QMAJIK_TAG_DEXTERITY,
            attacker->stats->dexterity_base);
        chance += effective_dexterity;
        effective_dexterity = total_actor_effect(
            target, QMAJIK_TAG_DEXTERITY,
            target->stats->dexterity_base);
        chance -= effective_dexterity;
        chance += total_actor_effect(
            target, QMAJIK_TAG_TARGET_TO_HIT_MODIFIER, 0);

        if (find_visible_actor(target->row, target->column,
                               attacker->row, attacker->column) == 0)
            chance += QMAJIK_UNSEEN_ATTACKER_BONUS;

        if ((effect = find_record_by_kind(
                 target->effects,
                 QMAJIK_EFFECT_AIRBORNE_HIT_PENALTY)) != 0)
            chance -= effect->magnitude;
        if ((target->modes & QMAJIK_CREATURE_FLYING) != 0)
            chance -= QMAJIK_AIRBORNE_TARGET_PENALTY;

        chance = chance <= QMAJIK_ATTACK_CHANCE_FLOOR_TEST
                     ? QMAJIK_ATTACK_CHANCE_MINIMUM
                     : chance;
        chance = chance > QMAJIK_ATTACK_CHANCE_MAXIMUM
                     ? QMAJIK_ATTACK_CHANCE_MAXIMUM
                     : chance;
    }

    if (random_below(QMAJIK_PERCENT_ROLL_FACES) < chance)
        attack_hit = 1;
    else
        attack_hit = 0;

    if (hero == attacker) {
        strcpy(attack_message_buffer, attack_message_start);
        if (attack_hit != 0)
            strcat(attack_message_buffer, attack_hit_message);
        else
            strcat(attack_message_buffer, attack_miss_message);

        if (find_visible_actor(hero->row, hero->column,
                               target->row, target->column) != 0)
            strcat(attack_message_buffer,
                   describe_related_owner(target));
        else
            strcat(attack_message_buffer, attack_hidden_target);
        strcat(attack_message_buffer, attack_message_end);
        write_message_line(attack_message_buffer);

        if ((target->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
            set_record_state(target, 1);
            target->action_count +=
                pace_after_effects(target) /
                    QMAJIK_SLEEP_RECOVERY_PACE_DIVISOR +
                1;
        }
    }
    target->quarry = attacker;
    return attack_hit;
}
