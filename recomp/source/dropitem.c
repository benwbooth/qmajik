/* Held-item selection and potion application recovered from MAJIK.EXE. */

/* First three of the sixteen equipment-slot pointers (the hands). */
struct drop_inventory {
    void far *primary;
    void far *secondary;
    void far *tertiary;
};

/* Creature record head; only the slot block at +0x1c is used. */
struct drop_actor {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 the 28-byte stats block */
    void far *carried;                    /* +0x18 carried-item list */
    struct drop_inventory far *inventory; /* +0x1c equipment-slot pointers */
};

/* The potion's effect record; only its magnitude is read. */
struct drop_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

extern int drop_choice_count;
extern unsigned char far nd005;
#define drop_choice_count (*(int far *)(&nd005 + 3780))
static char drop_nothing_message[] = "nothing in hand!";
static char drop_choice_prompt[] = "which hand? ";
static char drop_missing_message[] = "must have item in hand!";
static char drop_finished_message[] = "it explodes into fine shards";

/* Offer the items held in the hands, apply the potion effect to the
   chosen one, and give it an amount-scaled chance of shattering (the
   slot is cleared and the item's chain released). */
int apply_potion_to_held_item(struct drop_actor far *actor,
                        struct drop_source far *source)
{
    void far *item;

    clear_screen_entries();
    item = actor->inventory->primary;
    if (item != 0)
        add_text_list_entry(item, 0);

    item = actor->inventory->secondary;
    if (item != 0 && item != actor->inventory->primary &&
        item != actor->inventory->tertiary)
        add_text_list_entry(item, 0);

    if (drop_choice_count == 0) {
        write_message_line(drop_nothing_message);
    } else {
        if (drop_choice_count > 1) {
            item = select_menu_list_record(drop_choice_prompt, 1);
        } else {
            if ((item = actor->inventory->primary) == 0)
                item = actor->inventory->secondary;
        }

        if (item == 0) {
            write_message_line(drop_missing_message);
        } else if (apply_potion_effect(item, source) &&
                   random_below(100) < source->amount * 2) {
            if (actor->inventory->secondary == item)
                actor->inventory->secondary = 0;
            if (actor->inventory->primary == item)
                actor->inventory->primary = 0;
            release_item_chain(item);
            play_sound_effect(14);
            write_message_line(drop_finished_message);
        }
    }
    return 0;
}

#undef drop_choice_count
