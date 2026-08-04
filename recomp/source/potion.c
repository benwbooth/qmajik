/* Definition-driven potion effect adjustment recovered from MAJIK.EXE. */

/* Effect record already on the target item. */
struct potion_effect {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int record_strength;         /* +0x10 */
    int strength;                         /* +0x12 magnitude — what the potion adjusts */
};

/* Item record the potion is poured on; only its effect chain is used. */
struct potion_actor {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f */
    unsigned int flags;                   /* +0x10 item flags */
    unsigned char kind;                   /* +0x12 kind within the class table */
    unsigned char object_class;           /* +0x13 which class table */
    struct potion_effect far *effects;    /* +0x14 the item's effect chain */
};

/* The potion's effect record; its kind word indexes the definitions. */
struct potion_item {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low 15 bits index the definitions */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Master variant table entry (33 bytes, table at image 0x4CA50). */
struct potion_definition {
    char before_glyph[4];                 /* +0x00 leading bytes, unread here */
    unsigned char glyph;                  /* +0x04 display glyph */
    char far *name;                       /* +0x05 the definition's name */
    unsigned int flags;                   /* +0x09 behaviour flags */
    unsigned int strength;                /* +0x0b */
    unsigned int handler;                 /* +0x0d handler number */
    unsigned int map_object_handler;      /* +0x0f run while lying on the map */
    unsigned int actor_handler;           /* +0x11 run while on a creature */
    unsigned int direct_handler;          /* +0x13 always run */
    int effect_kind;                      /* +0x15 effect kind it adjusts */
    unsigned int clear_mask;              /* +0x17 state bits its expiry clears */
    unsigned int duration_scale;          /* +0x19 */
    char far *description;                /* +0x1b condition text */
    unsigned int record_handler;          /* +0x1f handler stored into created records */
};

extern unsigned char master_variant_table_end;
#define potion_definitions \
    ((struct potion_definition far *)(&master_variant_table_end - 4257U))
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

/* Pour a potion over an item: find the item's effect of the potion
   definition's kind and grow it by the scaled amount.  The item-boost
   kinds are capped — damage (0x9a, halved, up to 10), to-hit (0x99,
   times five, up to 50) and power (0x9b, up to 10) — and a capped-out
   or missing effect just glows and fades. */
int apply_potion_effect(struct potion_actor far *actor,
                        struct potion_item far *item)
{
    struct potion_effect far *effect;
    register int amount;
    register unsigned int definition;

    definition = item->definition & 0x7fff;
    effect = 0;
    effect = find_record_by_kind(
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
