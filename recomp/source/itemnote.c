/* Definition-filtered item notification recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). */
struct itemnote_item {
    struct itemnote_item far *next;
    struct itemnote_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned flags;             /* +0x10: 0x1 next item fastened on, 0x10 buried in a pile */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
};

/* The first three of the sixteen equipment slots; the captions at
   nd005+0x12da name them right hand, left hand, shield arm. */
struct itemnote_equipment {
    struct itemnote_item far *slots[3];
};

/* Partial view of a creature record (recomp/NAMING.md). */
struct itemnote_owner {
    struct itemnote_owner far *next;
    struct itemnote_owner far *previous;
    void far *effects;          /* +0x08 */
    void far *active_state;     /* +0x0c */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    struct itemnote_item far *pack;     /* +0x18: carried-inventory chain */
    struct itemnote_equipment far *equipment;   /* +0x1c: equipment-slot pointers */
};

/* 33-byte variant descriptor (catalog 7): the category word at +0x1d
   and the flag word at +0x1f are matched against the caller's masks. */
struct itemnote_descriptor {
    unsigned char dice_and_pointer_fields[0x1d];
    unsigned categories;        /* +0x1d */
    unsigned flags;             /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct itemnote_kind_entry {
    unsigned char undecoded[5];
    struct itemnote_descriptor far *descriptors;        /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

/* A class table is an array of kind entries. */
struct itemnote_class_table {
    struct itemnote_kind_entry kind_entries[1];
};

extern unsigned char nd003a;
#define itemnote_class_tables \
    ((struct itemnote_class_table far * far *) \
         (&nd003a + 16765U))
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
extern void clear_item_notification_context(void);
extern void notify_item(struct itemnote_item far *item, void far *context);
extern struct itemnote_item far *
    finish_item_notifications(char far *message, int mode);
#endif
extern int write_message_line(char far *message);

#ifdef QMAJIK_NATIVE_DATA_MENU
#define primary_item_context \
    (*(void far * near *)((unsigned char near *)&nd005 + 114))
#define secondary_item_context \
    (*(void far * near *)((unsigned char near *)&nd005 + 118))
#define item_notification_mode (*(int near *)((unsigned char near *)&nd005 + 3780))
#define no_item_notification_message ((char near *)&nd005 + 5537)
#define item_notification_message ((char near *)&nd005 + 5559)
#else
void far *primary_item_context;
void far *secondary_item_context;
int item_notification_mode;
char no_item_notification_message[] = "No applicable objects";
char item_notification_message[] = "Which one: ";
#endif

/* List the hands and the pack under a "Which one:" prompt and answer
   the pick. category_mask filters on the descriptor's category word
   (+0x1d), flag_mask on its flag word (+0x1f); a zero category mask
   passes everything. Hand entries carry their slot caption (the
   contexts at nd005+114/118 are the right- and left-hand captions);
   pack items buried in a pile stay hidden. */
void far *notify_matching_items(owner, category_mask, flag_mask)
struct itemnote_owner far *owner;
register unsigned category_mask;
register unsigned flag_mask;
{
    struct itemnote_descriptor far *descriptor;
    struct itemnote_kind_entry far *kind_entry;
    struct itemnote_item far *current;

    clear_item_notification_context();

    if (owner->equipment != 0) {
        if (owner->equipment->slots[0] != 0) {
            kind_entry =
                &itemnote_class_tables[
                     owner->equipment->slots[0]->item_class]
                     ->kind_entries[owner->equipment->slots[0]->kind];
            descriptor =
                &kind_entry->descriptors[
                    owner->equipment->slots[0]->variant];
            if (((category_mask != 0 &&
                  (descriptor->categories & category_mask) != 0) ||
                 category_mask == 0))
                notify_item(owner->equipment->slots[0], primary_item_context);

            if (flag_mask != 0 &&
                (descriptor->flags & flag_mask) != 0)
                notify_item(owner->equipment->slots[0], primary_item_context);
        }

        if (owner->equipment->slots[1] != 0) {
            kind_entry =
                &itemnote_class_tables[
                     owner->equipment->slots[1]->item_class]
                     ->kind_entries[owner->equipment->slots[1]->kind];
            descriptor =
                &kind_entry->descriptors[
                    owner->equipment->slots[1]->variant];
            if (((category_mask != 0 &&
                  (descriptor->categories & category_mask) != 0) ||
                 category_mask == 0) &&
                owner->equipment->slots[1] != owner->equipment->slots[2] &&
                owner->equipment->slots[1] != owner->equipment->slots[0])
                notify_item(owner->equipment->slots[1], secondary_item_context);

            if (flag_mask != 0 &&
                (descriptor->flags & flag_mask) != 0 &&
                owner->equipment->slots[1] != owner->equipment->slots[2] &&
                owner->equipment->slots[1] != owner->equipment->slots[0])
                notify_item(owner->equipment->slots[1], secondary_item_context);
        }
    }

    if (owner->pack != 0) {
        current = owner->pack;
        while (current != 0) {
            kind_entry =
                &itemnote_class_tables[current->item_class]
                     ->kind_entries[current->kind];
            descriptor =
                &kind_entry->descriptors[current->variant];
            if ((((category_mask != 0 &&
                   (descriptor->categories & category_mask) != 0) ||
                  category_mask == 0)) &&
                (current->flags & 0x10) == 0)
                notify_item(current, 0);

            if (flag_mask != 0 &&
                (descriptor->flags & flag_mask) != 0 &&
                (current->flags & 0x10) == 0)
                notify_item(current, 0);

            while (current->next != 0 && (current->flags & 1) != 0)
                current = current->next;
            if (current != 0)
                current = current->next;
        }
    }

    if (item_notification_mode == 0) {
        write_message_line(no_item_notification_message);
        return 0;
    }
    current = finish_item_notifications(item_notification_message, 0);
    return current;
}

#undef itemnote_class_tables
