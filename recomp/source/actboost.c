/* Item mending (quality boost) and wear-effect update recovered from MAJIK.EXE. */

/*
 * Item record (see recomp/NAMING.md).  The effect chain pointer at +0x14
 * is kept as its two words because the original passes them separately.
 */
struct actor_record {
    struct actor_record far *next;        /* +0x00 chain link */
    struct actor_record far *previous;    /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a quality — what mending raises */
    unsigned char appearance;             /* +0x0b copied from the descriptor */
    unsigned char grade;                  /* +0x0c copied from the descriptor */
    unsigned char row;                    /* +0x0d the square it lies on */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f variant within the kind's table */
    unsigned int flags;                   /* +0x10 item flags */
    unsigned char kind;                   /* +0x12 kind within the class table */
    unsigned char object_class;           /* +0x13 which class table */
    int effects_offset;                   /* +0x14 low word of the effect-chain pointer */
    int effects_segment;                  /* +0x16 high word of the effect-chain pointer */
};

/* Effect record; the magnitude word at +0x12 is the amount applied. */
struct effect_record {
    struct effect_record far *next;       /* +0x00 chain link */
    struct effect_record far *previous;   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Same layout as effect_record; the kind-0x8e record found on the item. */
struct linked_record {
    struct linked_record far *next;       /* +0x00 chain link */
    struct linked_record far *previous;   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

#ifndef QMAJIK_MESSAGE_BUFFER_DECLARED
extern char far message_buffer[];
#endif
extern int strcpy();
extern int strcat();
extern char far *format_item_display_name();
extern int write_message_line();
extern int random_below(int limit);
extern void far *find_record_by_key_8();
extern int detach_and_free_object_run();

char boost_prefix[] = "the";
#ifndef boost_suffix
char boost_suffix[] = " is ";
#endif
char boost_reduced_message[] = "partially ";
char boost_end_message[] = "mended";
char boost_missing_message[] = "strengthened";
char boost_reset_message[] = "but it looks too fragile!";

/* Mend an item: raise its quality, pay the applied amount off against the
   item's kind-0x8e (damage) record — removing it once it drops to one or
   below — and report.  Without a kind-0x80 record, quality past fifty
   snaps back to one ("too fragile") with a one-in-five warning. */
int apply_actor_boost(struct actor_record far *actor,
                      struct effect_record far *effect)
{
    struct linked_record far *record;

    strcpy(message_buffer, boost_prefix);
    strcat(message_buffer, format_item_display_name(actor));
    strcat(message_buffer, boost_suffix);

    actor->quality += 50 - random_below(50 - effect->amount);
    if ((record = find_record_by_key_8(actor->effects_offset, actor->effects_segment, 0x8e)) != 0) {
        record->amount -= effect->amount;
        if (record->amount <= 1)
            detach_and_free_object_run(actor, record);
        else
            strcat(message_buffer, boost_reduced_message);
        strcat(message_buffer, boost_end_message);
    } else {
        strcat(message_buffer, boost_missing_message);
    }
    write_message_line(message_buffer);

    if (find_record_by_key_8(actor->effects_offset, actor->effects_segment, 0x80) == 0 &&
        actor->quality > 50) {
        actor->quality = 1;
        if (random_below(20) < 4)
            write_message_line(boost_reset_message);
    }
    return 1;
}
