#include "gstate.h"
/* Equipped-shield damage interception recovered from MAJIK.EXE. */

struct shield_effect {
    char unused_00[8];
    unsigned int definition;
};

struct shield_item {
    char unused_00[8];
    unsigned int definition;
    unsigned char durability;
    char unused_0b[9];
    struct shield_effect far *effects;
};

struct shield_slot {
    char unused_00[8];
    struct shield_item far *item;
};

struct shield_auxiliary {
    char unused_00[7];
    unsigned char quality;
};

struct shield_actor {
    char unused_00[0x14];
    struct shield_auxiliary far *auxiliary;
    char unused_18[4];
    struct shield_slot far *shield_slot;
};

struct shield_shared_state {
    char unused_0000[0x143];
    struct shield_actor far *focus_actor;
};

#define shield_shared \
    (*(struct shield_shared_state *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define shield_message_buffer shared_message_buffer
extern void far *find_record_by_key_8(void far *records, int kind);
extern int total_actor_effect(void far *actor, int kind, int value);
extern int random_below(int limit);
extern char far *describe_related_owner(void far *actor);
extern int strcpy(char far *buffer, char far *fragment);
extern int sprintf(char far *destination, char far *format, ...);
extern int strcat(char far *buffer, char far *fragment);
extern int write_message_line(char far *message);
extern void far *create_word_record();
extern void attach_generation_record(
    struct shield_effect far * far *head,
    struct shield_effect far *effect, int zero);

#ifdef QMAJIK_NATIVE_DATA_C172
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

int intercept_damage_with_shield(struct shield_actor far *actor,
                                 register int amount)
{
    struct shield_effect far *replacement;
    struct shield_item far *shield;
    int strength;
    register int absorbed;

    if (actor->shield_slot != 0 &&
        (shield = actor->shield_slot->item) != 0 &&
        (replacement = (struct shield_effect far *)
             find_record_by_key_8(shield->effects, 0x8e)) == 0) {
        strength = total_actor_effect(
            actor, 0x41e, actor->auxiliary->quality);
        if (random_below(100) < strength * 2) {
            if (shield_shared.focus_actor == actor) {
                strcpy(shield_message_buffer, player_shield_prefix);
            } else {
                sprintf(shield_message_buffer, actor_shield_prefix,
                        describe_related_owner(actor));
            }
            if (random_below(100) < strength * 2) {
                strcat(shield_message_buffer, shield_blocks);
                shield->durability -= amount / 4;
                amount = 1;
            } else {
                strcat(shield_message_buffer, shield_deflects);
                absorbed = amount - random_below(amount);
                shield->durability -= absorbed / 4;
                amount -= absorbed;
                amount = amount <= 0 ? 1 : amount;
            }
            strcat(shield_message_buffer, shield_blow);
            write_message_line(shield_message_buffer);

            if (shield->durability <= 0) {
                if (shield_shared.focus_actor == actor)
                    write_message_line(broken_shield_message);
                replacement = (struct shield_effect far *)create_word_record(
                    0x8e, 0, shield->definition, 0, 0);
                attach_generation_record(&shield->effects, replacement, 0);
                shield->durability = 1;
            }
        }
    }
    return amount;
}
