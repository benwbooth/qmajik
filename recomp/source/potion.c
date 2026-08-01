/* Definition-driven potion effect adjustment recovered from MAJIK.EXE. */

struct potion_effect {
    char unused_00[0x12];
    int strength;
};

struct potion_actor {
    char unused_00[0x14];
    struct potion_effect far *effects;
};

struct potion_item {
    char unused_00[8];
    unsigned int definition;
    char unused_0a[8];
    int amount;
};

struct potion_definition {
    char unused_00[9];
    unsigned int flags;
    char unused_0b[10];
    int effect_kind;
    char unused_17[4];
    char far *description;
    char unused_1f[2];
};

extern struct potion_definition far potion_definitions[];
extern char far potion_message_buffer[];
extern struct potion_effect far *find_potion_effect(
    struct potion_effect far *effect, int kind);
extern void select_potion_mode(int mode);
extern char far *potion_actor_name(struct potion_actor far *actor);
extern void start_potion_message(char far *buffer, char far *fragment);
extern void append_potion_message(char far *buffer, char far *fragment);
extern void display_potion_message(char far *message);

static char potion_is_text[] = " is ";
static char potion_the_text[] = "the";
static char potion_no_effect[] = "nothing happens!";
static char potion_fades[] = "it glows and fades!";

int apply_potion_effect(struct potion_actor far *actor,
                        struct potion_item far *item)
{
    struct potion_effect far *effect;
    register int amount;
    register unsigned int definition;

    definition = item->definition & 0x7fff;
    effect = 0;
    effect = find_potion_effect(
        actor->effects, potion_definitions[definition].effect_kind);
    if (effect == 0) {
        display_potion_message(potion_no_effect);
        return 0;
    }

    amount = item->amount;
    amount = (potion_definitions[definition].flags & 0x40) != 0
                 ? amount / 10 + 1
                 : amount;
    amount = (potion_definitions[definition].flags & 0x20) != 0
                 ? amount << 2
                 : amount;
    amount = (potion_definitions[definition].flags & 0x80) != 0
                 ? amount * -1
                 : amount;

    if (potion_definitions[definition].effect_kind == 0x9a) {
        amount /= 2;
        if (amount == 0)
            amount = 1;
        if (effect->strength + amount > 10)
            amount = 0;
    }
    if (potion_definitions[definition].effect_kind == 0x99) {
        amount *= 5;
        if (effect->strength + amount > 50)
            amount = 0;
    }
    if (potion_definitions[definition].effect_kind == 0x9b &&
        effect->strength + amount > 10)
        amount = 0;

    select_potion_mode(7);
    if (amount != 0) {
        start_potion_message(potion_message_buffer, potion_the_text);
        append_potion_message(potion_message_buffer,
                              potion_actor_name(actor));
        append_potion_message(potion_message_buffer, potion_is_text);
        append_potion_message(
            potion_message_buffer,
            potion_definitions[definition].description);
        display_potion_message(potion_message_buffer);
        effect->strength += amount;
    } else {
        display_potion_message(potion_fades);
    }
    return 1;
}
