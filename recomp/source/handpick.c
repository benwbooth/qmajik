/* In-hand item selector recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). */
struct hand_item {
    struct hand_item far *next;
    struct hand_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
};

/* The first two of the sixteen equipment slots; the captions at
   nd005+0x12da name them right hand and left hand. */
struct hand_equipment {
    struct hand_item far *right_hand;
    struct hand_item far *left_hand;
};

/* Partial view of a creature record: only the slot pointer at +0x1c. */
struct hand_actor {
    struct hand_actor far *next;
    struct hand_actor far *previous;
    void far *effects;          /* +0x08 */
    void far *active_state;     /* +0x0c */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    void far *pack;             /* +0x18 */
    struct hand_equipment far *hands;   /* +0x1c: equipment-slot pointers */
};

/* 33-byte variant descriptor (catalog 7): only the category word at
   +0x1d is matched against the caller's mask. */
struct hand_descriptor {
    unsigned char dice_and_pointer_fields[0x1d];
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct hand_definition {
    unsigned char undecoded[5];
    struct hand_descriptor far *descriptors;    /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

extern unsigned char nd003a;
#define definition_groups \
    ((struct hand_definition far * far *)(&nd003a + 16765U))
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define hand_prompt ((char near *)&nd005 + 5571)
#else
static char hand_prompt[] = "In hand: ";
#endif

/* Offer the items held in the hands, keeping only those whose descriptor
   categories overlap the mask (a zero mask passes everything). With one
   qualifying hand the item is returned outright; with two, both are
   listed under the "In hand:" prompt. */
void far *select_held_item_by_category(actor, mask)
struct hand_actor far *actor;
unsigned int mask;
{
    struct hand_descriptor far *descriptor;
    struct hand_definition far *kind_entry;

    clear_screen_entries();
    if (actor->hands != 0) {
        if (actor->hands->right_hand != 0) {
            kind_entry = &definition_groups[actor->hands->right_hand->item_class]
                                           [actor->hands->right_hand->kind];
            descriptor = &kind_entry->descriptors[
                actor->hands->right_hand->variant];
            if ((mask != 0 &&
                 (descriptor->categories & mask) != 0) ||
                mask == 0) {
                if (actor->hands->left_hand == 0 ||
                    actor->hands->left_hand == actor->hands->right_hand)
                    return actor->hands->right_hand;
                add_text_list_entry(actor->hands->right_hand, 0);
            }
        }
        if (actor->hands->left_hand != 0) {
            kind_entry = &definition_groups[actor->hands->left_hand->item_class]
                                           [actor->hands->left_hand->kind];
            descriptor = &kind_entry->descriptors[
                actor->hands->left_hand->variant];
            if ((mask != 0 &&
                 (descriptor->categories & mask) != 0) ||
                mask == 0) {
                if (actor->hands->right_hand == 0 ||
                    actor->hands->left_hand == actor->hands->right_hand)
                    return actor->hands->left_hand;
                add_text_list_entry(actor->hands->left_hand, 0);
            }
        }
    }
    return select_menu_list_record(hand_prompt, 1);
}

#undef definition_groups
