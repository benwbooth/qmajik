#include "gstate.h"
/* Melee-hit damage, weapon wear, armour, and defender reactions,
   recovered from MAJIK.EXE. */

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
    unsigned char stat_copy[6];         /* +0x00 working copies of the six stats */
    unsigned char strength;             /* +0x06 first base stat */
    unsigned char other_base_stats[5];  /* +0x07 the remaining base stats */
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
struct melee_item {
    struct melee_item far *next;        /* +0x00 chain link */
    struct melee_item far *previous;    /* +0x04 backward link */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a quality doubles as durability: corrosion counts it down */
    unsigned char appearance;           /* +0x0b copied from the descriptor */
    unsigned char grade;                /* +0x0c copied from the descriptor */
    unsigned char row;                  /* +0x0d the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f variant within the kind table */
    unsigned int flags;                 /* +0x10 item flags */
    unsigned char kind;                 /* +0x12 kind within the class table */
    unsigned char object_class;         /* +0x13 which class table */
    struct melee_effect far *effects;   /* +0x14 the item's effect chain */
};

/* The first two of the sixteen equipment-slot pointers. */
struct melee_equipment {
    struct melee_item far *main_hand;
    struct melee_item far *off_hand;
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
    void far *spare_pointer;                /* +0x20 cleared on reuse; no reader found */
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
struct melee_damage_descriptor {
    unsigned char undecoded_head[4];    /* +0x00 not yet decoded */
    int armour_count;                   /* +0x04 armour dice */
    int armour_faces;                   /* +0x06 */
    int armour_base;                    /* +0x08 */
    int damage_count;                   /* +0x0a damage dice */
    int damage_faces;                   /* +0x0c */
    int damage_base;                    /* +0x0e */
    int value;                          /* +0x10 monetary value */
    unsigned char rank;                 /* +0x12 entry rank */
    unsigned char grade;                /* +0x13 */
    unsigned char appearance;           /* +0x14 */
    void far *enchantments;             /* +0x15 enchantment list, or null */
    void far *properties;               /* +0x19 property list; zero word ends it */
    unsigned int categories;            /* +0x1d category bits */
    unsigned int flags;                 /* +0x1f 0x100 = has damage dice */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct melee_item_definition {
    unsigned char undecoded_head[5];    /* +0x00 not yet decoded */
    struct melee_damage_descriptor far *descriptors; /* +0x05 the kind's variant table */
    unsigned int rank_flags;            /* +0x09 */
};

/* Game-state block view; only the hero pointer at +0x143 is read. */
struct melee_shared_state {
    char before_hero[0x143];            /* the game-state block head — unread here */
    struct melee_actor far *hero;       /* +0x143 the hero pointer */
};

#define melee_shared (*(struct melee_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd003a;
/* The per-class kind tables at 0x4_4C67 (catalog 7). */
#define melee_class_tables \
    ((struct melee_item_definition far * far *)(&nd003a + 16765U))
typedef int (far *melee_handler)(
    struct melee_actor far *actor, struct melee_effect far *record);
extern unsigned char type_data_tail;
/* The handler table at 0x4_E121, indexed by a record's +0x0a word. */
#define melee_handlers \
    ((melee_handler far *)(&type_data_tail + 1584U))
extern char far shared_message_buffer[];
#define melee_message_buffer shared_message_buffer

char health_tier_message_0[] = " mortally injured!";
char health_tier_message_1[] = " slightly hurt!";
char health_tier_message_2[] = " badly damaged!";
char health_tier_message_3[] = " wounded!";
char health_tier_message_4[] = " seriously wounded!";
char health_tier_message_5[] = " severely injured!";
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
#ifndef QMAJIK_C337_HEALTH_TABLE_DEFINED
char far *melee_health_messages[] = {
    health_tier_message_0,
    health_tier_message_1,
    health_tier_message_2,
    health_tier_message_3,
    health_tier_message_4,
    health_tier_message_5
};
#endif

extern int total_actor_effect(struct melee_actor far *actor,
                               int kind, int seed);
extern struct melee_effect far *find_record_by_key_8(
    struct melee_effect far *effects, int kind);
extern struct melee_effect far *find_record_by_key_14(
    struct melee_effect far *effects, int tag);
extern void play_sound_effect(int sound);
extern void write_message_line(char far *message);
extern int remove_actor_record();
extern int add_random_rolls(int base, int count, int sides);
extern void visit_action_nodes(struct melee_effect far *effects,
                                 int tag,
                                 struct melee_actor far *target);
extern int apply_material_reaction(struct melee_actor far *target,
                                struct melee_item far *item, int damage);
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
extern void remove_actor_effect_chain(struct melee_actor far *actor,
                                struct melee_effect far *record);
extern void select_record_mode(struct melee_actor far *actor, int state);

/* Resolve a landed melee hit.  Damage builds from the strength total
   (kind 0x406, (str-18)/2 over 18) and the damage total (0x409), plus
   each wielding hand's weapon dice; a kind-0x4c effect on a weapon
   corrodes it a point per hit until it crumbles.  Only a hero of the
   listed classes with strength past 18 swings the off-hand weapon too.
   The defender's armour totals (0x1d tripled off-hero, then 0x40a,
   each capped at 90%) shave the damage before it lands; the hit then
   drives the health-tier message, pain squeal, possible death, waking
   or spell interruption, and finally puts the defender on mode 1
   (hunting). */
int melee_apply_hit_damage(struct melee_actor far *attacker,
                           struct melee_actor far *defender)
{
    struct melee_damage_descriptor far *descriptor;
    struct melee_damage_descriptor far *descriptors;
    struct melee_item far *item = 0;
    struct melee_effect far *run_record;
    struct melee_effect far *on_damage;
    int remaining_health;
    int health_tier;
    int strength;
    int variant;
    int weapon_rolled;
    register int damage = 0;
    register int armour;

    strength = total_actor_effect(
        attacker, 0x406, attacker->stats->strength);
    damage += (strength - 18) / 2;
    damage = damage < 0 ? 0 : damage;
    damage += total_actor_effect(
        attacker, 0x409, attacker->stats->damage);

    armour = total_actor_effect(defender, 0x1d, 0);
    if (defender != melee_shared.hero)
        armour *= 3;
    armour = armour > 90 ? 90 : armour;

    if (attacker->equipment == 0)
        goto apply_damage;
    weapon_rolled = 0;
    if (attacker->equipment->main_hand == 0)
        goto offhand_gate;

    item = attacker->equipment->main_hand;
    if (find_record_by_key_8(item->effects, 0x4c) != 0) {
        play_sound_effect(0x13);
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

    descriptors = melee_class_tables[item->object_class][item->kind].descriptors;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & 0x100) != 0) {
        damage += add_random_rolls(descriptor->damage_base,
                                  descriptor->damage_count,
                                  descriptor->damage_faces);
        weapon_rolled = 1;
    }
    visit_action_nodes(item->effects, 0x402, defender);
    if ((defender->state_flags & 0x80) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->state_flags & 0x80) != 0)
        return 1;

offhand_gate:
    variant = attacker->variant;
    if (weapon_rolled != 0) {
        if (attacker->kind_index != 0)
            goto apply_damage;
        if (strength <= 18)
            goto apply_damage;
        if (variant != 1 && variant != 0x15 && variant != 4 &&
            variant != 5 && variant != 3 && variant != 0x0d &&
            variant != 0x0f && variant != 6)
            goto apply_damage;
    }
    if (attacker->equipment->off_hand == 0)
        goto apply_damage;
    if (attacker->equipment->off_hand == attacker->equipment->main_hand)
        goto apply_damage;

    item = attacker->equipment->off_hand;
    if (find_record_by_key_8(item->effects, 0x4c) != 0) {
        play_sound_effect(0x13);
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

    descriptors = melee_class_tables[item->object_class][item->kind].descriptors;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & 0x100) == 0)
        goto apply_damage;
    if (weapon_rolled != 0) {
        if (resolve_actor_attack(attacker, defender) == 0)
            goto apply_damage;
        play_sound_effect(1);
    }
    damage += add_random_rolls(descriptor->damage_base,
                              descriptor->damage_count,
                              descriptor->damage_faces);
    visit_action_nodes(item->effects, 0x402, defender);
    if ((defender->state_flags & 0x80) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->state_flags & 0x80) != 0)
        return 1;

apply_damage:
    /* A tag-0x405 record reacts to incoming damage through its handler. */
    on_damage = find_record_by_key_14(defender->effects, 0x405);
    if (on_damage != 0)
        melee_handlers[on_damage->handler](defender, on_damage);

    damage = intercept_damage_with_shield(defender, damage);
    armour += total_actor_effect(
        defender, 0x40a, defender->stats->armour_base);
    armour = armour > 90 ? 90 : armour;
    damage = damage - (damage * armour) / 100;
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

    if (health_tier == 0 || health_tier >= 2) {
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
        if (health_tier < 5)
            strcat(melee_message_buffer,
                                 melee_health_messages[health_tier]);
        else
            strcat(melee_message_buffer,
                                 melee_health_messages[5]);

        if (defender == melee_shared.hero ||
            find_visible_actor(
                melee_shared.hero->row, melee_shared.hero->column,
                defender->row, defender->column) != 0)
            write_message_line(melee_message_buffer);
    }

    if (defender == melee_shared.hero) {
        visible_actor_reaction(defender);
    } else if (defender->owner == 0 && random_below(20) < 3) {
        write_message_line(pain_message);
        create_actor_position_record(defender);
    }

    if (defender->stats->hit_points < 0)
        destroy_actor(defender);
    if ((defender->state_flags & 0x80) != 0)
        return 1;
    /* Being hit stops the defender's kind-0x1a running effect. */
    if ((run_record = find_record_by_key_8(defender->effects, 0x1a)) != 0)
        remove_actor_effect_chain(defender, run_record);

    if (defender == melee_shared.hero || defender->owner != 0) {
        if ((defender->state_flags & 1) != 0)
            return 1;
        if (find_visible_actor(
                melee_shared.hero->row, melee_shared.hero->column,
                defender->row, defender->column) != 0) {
            if ((defender->state_flags & 4) != 0)
                write_message_line(melee_interrupted_message);
            else
                write_message_line(wakes_message);
        }
    } else {
        defender->modes &= 0xfe;
        if ((defender->state_flags & 2) != 0 &&
            find_visible_actor(
                melee_shared.hero->row, melee_shared.hero->column,
                defender->row, defender->column) != 0)
            write_message_line(wakes_message);
    }
    select_record_mode(defender, 1);
    return 1;
}
