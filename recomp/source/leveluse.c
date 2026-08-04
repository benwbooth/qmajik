/* Level-gated item identification recovered from MAJIK.EXE. */

/* Item record; level and flags are used. */
struct item_record {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f */
    unsigned int flags;                   /* +0x10 item flags; 0x2 = identified */
};

/* The triggering effect record; its magnitude is the user's level. */
struct level_record {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int value;                            /* +0x12 magnitude */
};

#ifndef QMAJIK_MESSAGE_BUFFER_DECLARED
extern char far message_buffer[];
#endif
#ifndef level_text
static char level_text[] = "a";
#endif
static char level_rejected_text[] = "item is too high level";

/* Identify an item when the effect's level reaches one below the
   item's level: set the identified flag (0x2) and name the item;
   otherwise report it as too high level. */
int identify_item_by_level(struct item_record far *item,
                        struct level_record far *level)
{
    if (level->value >= item->level - 1) {
        item->flags |= 2;
        strcpy(message_buffer, level_text);
        strcat(message_buffer, format_item_display_name(item));
        write_message_line(message_buffer);
    } else {
        write_message_line(level_rejected_text);
    }
    return 1;
}
