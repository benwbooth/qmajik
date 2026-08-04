#include "gstate.h"
/* Equipped-shield damage interception recovered from MAJIK.EXE. */

/* Record header view of the broken-shield marker (kind 0x8e). */
struct shield_effect {
    struct shield_effect far *next;     /* +0x00 */
    struct shield_effect far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08: 0x8e while the shield is broken */
};

/* Item record (recomp/NAMING.md item family); blocking spends the
   quality byte as the shield's durability. */
struct shield_item {
    struct shield_item far *next;       /* +0x00 */
    struct shield_item far *previous;   /* +0x04 */
    unsigned int level;                 /* +0x08: kept as the broken marker's magnitude */
    unsigned char quality;              /* +0x0a: blocking wears it down */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10 */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
    struct shield_effect far *effects;  /* +0x14: the shield's effect chain */
};

/* The first three of the sixteen equipment slots (catalog 3): right
   hand, left hand, then the readied shield. */
struct shield_slot {
    struct shield_item far *right_hand; /* +0x00 */
    struct shield_item far *left_hand;  /* +0x04 */
    struct shield_item far *shield;     /* +0x08 */
};

/* Stats block at creature+0x14 (catalog 4). */
struct shield_auxiliary {
    unsigned char stat_copy[6]; /* +0x00: working copies of the six stats */
    unsigned char strength;     /* +0x06 */
    unsigned char dexterity;    /* +0x07: rolled with tag 0x41e to block */
};

/* Partial creature record (catalog 3). */
struct shield_actor {
    struct shield_actor far *next;      /* +0x00 */
    struct shield_actor far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    struct shield_auxiliary far *stats; /* +0x14 */
    void far *pack;                     /* +0x18: pack chain */
    struct shield_slot far *hands;      /* +0x1c: equipment-slot pointers */
};

/* Game-state block at DS 4057 (catalog 11). */
struct shield_shared_state {
    char state_before_hero[0x143];      /* game-state head, grid and screen
                                           pointers, clock, events */
    struct shield_actor far *hero;      /* +0x143: the hero pointer (0x4_06B3) */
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

/* Give a readied, unbroken shield (slot 3; no kind-0x8e marker) a
   chance to soften incoming damage: under twice the dexterity total
   (tag 0x41e) it blocks (all but 1) or deflects (a random share),
   wearing the shield's quality down by a quarter of what it stopped.
   A worn-out shield gains the 0x8e broken marker, keeping its level
   as the magnitude, and is left at quality 1. Returns the damage
   that still lands. */
int intercept_damage_with_shield(struct shield_actor far *actor,
                                 register int amount)
{
    struct shield_effect far *broken;
    struct shield_item far *shield;
    int block_skill;         /* the dexterity total the block rolls against */
    register int absorbed;

    if (actor->hands != 0 &&
        (shield = actor->hands->shield) != 0 &&
        (broken = (struct shield_effect far *)
             find_record_by_key_8(shield->effects, 0x8e)) == 0) {
        block_skill = total_actor_effect(
            actor, 0x41e, actor->stats->dexterity);
        if (random_below(100) < block_skill * 2) {
            if (shield_shared.hero == actor) {
                strcpy(shield_message_buffer, player_shield_prefix);
            } else {
                sprintf(shield_message_buffer, actor_shield_prefix,
                        describe_related_owner(actor));
            }
            if (random_below(100) < block_skill * 2) {
                strcat(shield_message_buffer, shield_blocks);
                shield->quality -= amount / 4;
                amount = 1;
            } else {
                strcat(shield_message_buffer, shield_deflects);
                absorbed = amount - random_below(amount);
                shield->quality -= absorbed / 4;
                amount -= absorbed;
                amount = amount <= 0 ? 1 : amount;
            }
            strcat(shield_message_buffer, shield_blow);
            write_message_line(shield_message_buffer);

            if (shield->quality <= 0) {
                if (shield_shared.hero == actor)
                    write_message_line(broken_shield_message);
                broken = (struct shield_effect far *)create_word_record(
                    0x8e, 0, shield->level, 0, 0);
                attach_generation_record(&shield->effects, broken, 0);
                shield->quality = 1;
            }
        }
    }
    return amount;
}
