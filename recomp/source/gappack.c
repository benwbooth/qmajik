/* Unnamed filtered pack-selection menu recovered from MAJIK.EXE. */

/* 33-byte variant descriptor (catalog 7): only the category word at
   +0x1d is matched against the caller's filter. */
struct unnamed_pack_entry {
    unsigned char dice_and_pointer_fields[0x1d];
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct unnamed_pack_definition {
    unsigned char undecoded[5];
    struct unnamed_pack_entry far *descriptors;  /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

/* Item record (recomp/NAMING.md item family). */
struct unnamed_pack_object {
    struct unnamed_pack_object far *next;
    struct unnamed_pack_object far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: 0x1 next item fastened on, 0x10 buried in a pile */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
};

/* Partial view of a creature record: only the pack chain at +0x18. */
struct unnamed_pack_owner {
    struct unnamed_pack_owner far *next;
    struct unnamed_pack_owner far *previous;
    void far *effects;          /* +0x08 */
    void far *active_state;     /* +0x0c */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    struct unnamed_pack_object far *pack;       /* +0x18: carried-inventory chain */
};

extern unsigned char nd003a;
#define pack_definition_groups \
    ((struct unnamed_pack_definition far * far *) \
         (&nd003a + 16765U))
extern int clear_screen_entries();
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record();

/* List the pack under an "In pack" prompt and let the player pick one.
   With a non-zero filter only items whose descriptor categories overlap
   it are shown; buried items (flag 0x10) stay hidden and each fastened
   run (flag 0x1 chains) counts as one entry. */
void far *select_unnamed_pack_object(struct unnamed_pack_owner far *owner,
                                     register int filter)
{
    struct unnamed_pack_entry far *descriptor;
    struct unnamed_pack_definition far *kind_entry;
    struct unnamed_pack_object far *object;

    clear_screen_entries();
    if (owner->pack != 0) {
        object = owner->pack;
        while (object != 0) {
            kind_entry = &pack_definition_groups[object->item_class]
                             [object->kind];
            descriptor = &kind_entry->descriptors[object->variant];
            if (filter != 0) {
                if ((descriptor->categories & filter) != 0)
                    goto include_object;
            }
            if (filter != 0)
                goto skip_object;
include_object:
            if ((object->flags & 0x10) == 0)
                add_text_list_entry(object, 0);
skip_object:
            while (object != 0 && (object->flags & 1) != 0)
                object = object->next;
            if (object != 0)
                object = object->next;
        }
    }
#ifdef QMAJIK_NATIVE_DATA_MENU
    return select_menu_list_record((char near *)&nd005 + 6168, 1);
#else
    return select_menu_list_record("In pack", 1);
#endif
}

#undef pack_definition_groups
