/* Applicable carried-object selector recovered from MAJIK.EXE. */

/* Item record (catalog 6): the walk needs the chain link and the flag
   word. */
struct selectable_item {
    struct selectable_item far *next;
    struct selectable_item far *previous;
    unsigned int level;             /* +0x08 the clamped level the factory fills */
    unsigned char quality;          /* +0x0a */
    unsigned char appearance;      /* +0x0b */
    unsigned char grade;            /* +0x0c */
    unsigned char row;              /* +0x0d the square it lies on */
    unsigned char column;           /* +0x0e */
    unsigned char variant;          /* +0x0f variant within the kind's descriptors */
    unsigned int flags;             /* +0x10 0x1 next item fastened on, 0x10 buried in a pile */
};

/* The first three of the sixteen equipment slots; the captions at
   nd005+0x12da name them right hand, left hand, shield arm. */
struct selectable_hands {
    struct selectable_item far *right_hand;
    struct selectable_item far *left_hand;
    struct selectable_item far *shield_arm;
};

/* Creature record (catalog 3): only the two carried-object pointers
   matter here. */
struct selectable_actor {
    struct selectable_actor far *next;
    struct selectable_actor far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
    void far *owner;                /* +0x0c the creature it is tamed to */
    void far *quarry;               /* +0x10 */
    void far *stats;                /* +0x14 */
    struct selectable_item far *pack;       /* +0x18 carried-inventory chain */
    struct selectable_hands far *hands;     /* +0x1c equipment-slot pointers */
};

extern int menu_list_count;
extern char far *right_hand_name;
extern char far *left_hand_name;
extern unsigned char far nd005;
#define menu_list_count (*(int far *)(&nd005 + 3780))
#define right_hand_name (*(char far * far *)(&nd005 + 114))
#define left_hand_name (*(char far * far *)(&nd005 + 118))
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern int write_message_line(char far *text);
extern void far *pick_menu_object(char far *prompt);

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define no_applicable_objects ((char near *)&nd007 + 42)
#define applicable_object_prompt ((char near *)&nd007 + 64)
#else
static char no_applicable_objects[] = "no applicable objects";
static char applicable_object_prompt[] = "Which one: ";
#endif

/* List what the actor could apply -- the wielded items first, then
   every pack item not buried in a pile -- and put the choice to the
   menu ("Which one: "). A single candidate is returned without asking;
   none at all reports "no applicable objects". The kind argument is
   never read. */
struct selectable_item far *select_applicable_object(
    struct selectable_actor far *actor, int selection_kind)
{
    struct selectable_item far *item;
    struct selectable_item far *choice;

    clear_screen_entries();
    if (actor->hands != 0) {
        if (actor->hands->right_hand != 0) {
            add_text_list_entry(actor->hands->right_hand, right_hand_name);
            choice = actor->hands->right_hand;
        }
        if (actor->hands->left_hand != 0 &&
            actor->hands->left_hand != actor->hands->shield_arm &&
            actor->hands->left_hand != actor->hands->right_hand) {
            add_text_list_entry(actor->hands->left_hand, left_hand_name);
            choice = actor->hands->left_hand;
        }
    }

    if (actor->pack != 0) {
        item = actor->pack;
        while (item != 0) {
            if ((item->flags & 0x10) == 0)
                add_text_list_entry(item, 0);
            choice = item;
            /* Step past items fastened onto this one (flag 0x1). */
            while (item->next != 0 && (item->flags & 1) != 0)
                item = item->next;
            if (item != 0)
                item = item->next;
        }
    }

    if (menu_list_count == 0) {
        write_message_line(no_applicable_objects);
        return 0;
    }
    if (menu_list_count == 1)
        return choice;
    item = pick_menu_object(applicable_object_prompt);
    return item;
}

#undef menu_list_count
#undef right_hand_name
#undef left_hand_name
