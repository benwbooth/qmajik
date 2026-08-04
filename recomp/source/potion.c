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

extern unsigned char type_data_tail;
#define potion_definitions \
    ((struct potion_definition far *)(&type_data_tail - 4257U))
#ifndef potion_message_buffer
extern char far shared_message_buffer[];
#define potion_message_buffer shared_message_buffer
#endif

#ifndef potion_is_text
static char potion_is_text[] = " is ";
#endif
#ifndef potion_the_text
static char potion_the_text[] = "the";
#endif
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
    effect = find_record_by_key_8(
        actor->effects, potion_definitions[definition].effect_kind);
    if (effect == 0) {
        write_message_line(potion_no_effect);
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

    play_sound_effect(7);
    if (amount != 0) {
        strcpy(potion_message_buffer, potion_the_text);
        strcat(potion_message_buffer, format_item_display_name(actor));
        strcat(potion_message_buffer, potion_is_text);
        strcat(
            potion_message_buffer,
            potion_definitions[definition].description);
        write_message_line(potion_message_buffer);
        effect->strength += amount;
    } else {
        write_message_line(potion_fades);
    }
    return 1;
}


#undef potion_definitions
