#include "qapi.h"
#include "gstate.h"
/* Equipped-shield damage interception recovered from MAJIK.EXE. */

enum shield_block_rule {
    SHIELD_BLOCK_ROLL_FACES = 100,
    SHIELD_BLOCK_SKILL_MULTIPLIER = 2,
    SHIELD_BLOCK_DURABILITY_DIVISOR = 4,
    SHIELD_BLOCK_MINIMUM_DAMAGE = 1,
    SHIELD_BROKEN_QUALITY = 1
};
extern char far shared_message_buffer[];
#define shield_message_buffer shared_message_buffer
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#ifndef __clang__
extern int total_actor_effect(void far *actor, int requested_tag,
                              int base_value);
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern char far *describe_related_owner(void far *actor);
#endif
#ifndef __clang__
extern int strcpy(char far *buffer, char far *fragment);
#endif
#ifndef __clang__
extern int sprintf(char far *destination, char far *format, ...);
#endif
#ifndef __clang__
extern int strcat(char far *buffer, char far *fragment);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern void attach_generation_record(
    qmajik_pool_record far * far *head,
    qmajik_pool_record far *effect, int zero);
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define player_shield_prefix ((char near *)2591)
#define actor_shield_prefix ((char near *)2604)
#define shield_blocks ((char near *)2621)
#define shield_deflects ((char near *)2629)
#define shield_blow ((char near *)2639)
#define broken_shield_message ((char near *)2649)
#else
static char player_shield_prefix[] = "your shield ";
static char actor_shield_prefix[] = "the %s's shield ";
static char shield_blocks[] = "blocks ";
static char shield_deflects[] = "deflects ";
static char shield_blow[] = "the blow!";
static char broken_shield_message[] = "your shield is broken!";
#endif

/* Give a readied, unbroken shield (slot 3; no kind-0x8e marker) a
   chance to soften incoming damage: under twice the dexterity total
   (tag 0x41e) it blocks (all but 1) or deflects (a random share),
   wearing the shield's quality down by a quarter of what it stopped.
   A worn-out shield gains the 0x8e broken marker, keeping its level
   as the magnitude, and is left at quality 1. Returns the damage
   that still lands. */
int intercept_damage_with_shield(qmajik_actor far *actor,
                                 register int amount)
{
    qmajik_pool_record far *broken;
    qmajik_item far *shield;
    int block_skill;         /* the dexterity total the block rolls against */
    register int absorbed;

    if (actor->equipment_slots != 0 &&
        (shield = actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT]) != 0 &&
        (broken = (qmajik_pool_record far *)
             find_record_by_kind(
                 shield->effects, QMAJIK_EFFECT_BROKEN_SHIELD)) == 0) {
        block_skill = total_actor_effect(
            actor, QMAJIK_TAG_DEXTERITY,
            actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]);
        if (random_below(SHIELD_BLOCK_ROLL_FACES) <
            block_skill * SHIELD_BLOCK_SKILL_MULTIPLIER) {
            if (shared_game_state.hero == actor) {
                strcpy(shield_message_buffer, player_shield_prefix);
            } else {
                sprintf(shield_message_buffer, actor_shield_prefix,
                        describe_related_owner(actor));
            }
            if (random_below(SHIELD_BLOCK_ROLL_FACES) <
                block_skill * SHIELD_BLOCK_SKILL_MULTIPLIER) {
                strcat(shield_message_buffer, shield_blocks);
                shield->quality -= amount / SHIELD_BLOCK_DURABILITY_DIVISOR;
                amount = SHIELD_BLOCK_MINIMUM_DAMAGE;
            } else {
                strcat(shield_message_buffer, shield_deflects);
                absorbed = amount - random_below(amount);
                shield->quality -=
                    absorbed / SHIELD_BLOCK_DURABILITY_DIVISOR;
                amount -= absorbed;
                amount = amount <= 0 ? SHIELD_BLOCK_MINIMUM_DAMAGE : amount;
            }
            strcat(shield_message_buffer, shield_blow);
            write_message_line(shield_message_buffer);

            if (shield->quality <= 0) {
                if (shared_game_state.hero == actor)
                    write_message_line(broken_shield_message);
                broken = (qmajik_pool_record far *)make_record(
                    QMAJIK_EFFECT_BROKEN_SHIELD,
                    0, shield->level, 0, 0);
                attach_generation_record(&shield->effects, broken, 0);
                shield->quality = SHIELD_BROKEN_QUALITY;
            }
        }
    }
    return amount;
}
