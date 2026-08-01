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

extern struct shield_shared_state shield_shared;
extern char far shield_message_buffer[];
extern struct shield_effect far *find_shield_effect(
    struct shield_effect far *effect, int kind);
extern int compute_shield_strength(struct shield_actor far *actor,
                                   int kind, int quality);
extern int random_below(int limit);
extern char far *shield_actor_name(struct shield_actor far *actor);
extern void start_shield_phrase(char far *buffer, char far *fragment);
extern void format_shield_phrase(char far *buffer, char far *format,
                                 char far *name);
extern void append_shield_phrase(char far *buffer, char far *fragment);
extern void display_shield_phrase(char far *message);
extern struct shield_effect far *allocate_shield_effect(
    int kind, int first, int second, int third, int fourth);
extern void link_shield_effect(struct shield_effect far * far *head,
                               struct shield_effect far *effect, int zero);

static char player_shield_prefix[] = "your shield ";
static char actor_shield_prefix[] = "the %s's shield ";
static char shield_blocks[] = "blocks ";
static char shield_deflects[] = "deflects ";
static char shield_blow[] = "the blow!";
static char broken_shield_message[] = "your shield is broken!";

int intercept_damage_with_shield(struct shield_actor far *actor,
                                 register int amount)
{
    struct shield_effect far *replacement;
    struct shield_item far *shield;
    int strength;
    register int absorbed;

    if (actor->shield_slot != 0 &&
        (shield = actor->shield_slot->item) != 0 &&
        (replacement = find_shield_effect(shield->effects, 0x8e)) == 0) {
        strength = compute_shield_strength(
            actor, 0x41e, actor->auxiliary->quality);
        if (random_below(100) < strength * 2) {
            if (shield_shared.focus_actor == actor) {
                start_shield_phrase(shield_message_buffer,
                                    player_shield_prefix);
            } else {
                format_shield_phrase(shield_message_buffer,
                                     actor_shield_prefix,
                                     shield_actor_name(actor));
            }
            if (random_below(100) < strength * 2) {
                append_shield_phrase(shield_message_buffer, shield_blocks);
                shield->durability -= amount / 4;
                amount = 1;
            } else {
                append_shield_phrase(shield_message_buffer,
                                     shield_deflects);
                absorbed = amount - random_below(amount);
                shield->durability -= absorbed / 4;
                amount -= absorbed;
                amount = amount <= 0 ? 1 : amount;
            }
            append_shield_phrase(shield_message_buffer, shield_blow);
            display_shield_phrase(shield_message_buffer);

            if (shield->durability <= 0) {
                if (shield_shared.focus_actor == actor)
                    display_shield_phrase(broken_shield_message);
                replacement = allocate_shield_effect(
                    0x8e, 0, shield->definition, 0, 0);
                link_shield_effect(&shield->effects, replacement, 0);
                shield->durability = 1;
            }
        }
    }
    return amount;
}
