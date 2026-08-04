/* Equipment-slot selection helpers recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). */
struct handslot_item {
    struct handslot_item far *next;
    struct handslot_item far *previous;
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

/* The sixteen equipment slots; captions at nd005+0x12da run right hand,
   left hand, shield arm, belt, head, neck, hands, feet, right/left
   wrist, four fingers, armor, cloak. */
struct handslot_equipment {
    struct handslot_item far *slots[16];
};

/* Partial view of a creature record: only the slot pointer at +0x1c. */
struct handslot_actor {
    struct handslot_actor far *next;
    struct handslot_actor far *previous;
    void far *effects;          /* +0x08 */
    void far *active_state;     /* +0x0c */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    void far *pack;             /* +0x18 */
    struct handslot_equipment far *hands;       /* +0x1c: equipment-slot pointers */
};

/* 33-byte variant descriptor (catalog 7): the category word's low ten
   bits name the wear locations the item accepts. */
struct handslot_descriptor {
    unsigned char dice_and_pointer_fields[0x1d];
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct handslot_definition {
    unsigned char undecoded[5];
    struct handslot_descriptor far *descriptors;        /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

/* One row of the location table at nd005+58: the slot a category bit
   claims first, and the route to try next when that slot is taken
   (rings cascade across the four fingers, wrist items to the other
   wrist); fallback 0 gives up. */
struct handslot_route {
    int slot;
    int fallback;
};

#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_count (*(int near *)((unsigned char near *)&nd005 + 3780))
#define handslot_enabled \
    (*(int near (*)[16])((unsigned char near *)&nd005 + 26))
#define handslot_suffixes \
    (*(char far * near (*)[16])((unsigned char near *)&nd005 + 114))
#define handslot_routes \
    (*(struct handslot_route near (*)[10])((unsigned char near *)&nd005 + 58))
#else
static int menu_list_count;
static int handslot_enabled[16];
static char far *handslot_suffixes[16];
static struct handslot_route handslot_routes[10];
#endif

extern unsigned char nd003a;
#define definition_groups \
    ((struct handslot_definition far * far *)(&nd003a + 16765U))
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define handslot_prompt ((char near *)&nd005 + 5775)
#else
static char handslot_prompt[] = "Use which hand? ";
#endif

/* List the worn items in the enabled slots (the table at nd005+26 marks
   belt, head, armor, and cloak -- the places a pin fastens to), each
   suffixed with its slot caption, and answer the picked slot's index,
   or -1 when nothing is chosen. */
int select_actor_hand_slot(struct handslot_actor far *actor)
{
    struct handslot_item far *selected;
    struct handslot_item far * far *slot;
    register int index;

    if (actor->hands != 0) {
        clear_screen_entries();
        slot = actor->hands->slots;
        for (index = 0; index < 16; ++index) {
            if (handslot_enabled[index] != 0) {
                selected = *slot;
                if (selected != 0)
                    add_text_list_entry(selected, handslot_suffixes[index]);
            }
            ++slot;
        }
        if (menu_list_count != 0) {
            selected = select_menu_list_record(handslot_prompt, 1);
            if (selected != 0) {
                slot = actor->hands->slots;
                for (index = 0; index < 16; ++index) {
                    if (*slot == selected)
                        return index;
                    ++slot;
                }
            }
        }
    }
    return -1;
}

/* Find a free slot for the item: each of the low ten category bits of
   its descriptor names a wear location, and the route table walks from
   that location's first slot through its fallbacks. Answers the free
   slot, -1 when every candidate is taken, 0 when no bit matched. */
int find_available_hand_slot(struct handslot_actor far *actor,
                             struct handslot_item far *item)
{
    struct handslot_item far * far *slot;
    struct handslot_descriptor far *descriptor;
    unsigned int locations;
    struct handslot_definition far *kind_entry;
    register int index;
    register unsigned int bit;

    kind_entry = &definition_groups[item->item_class][item->kind];
    descriptor = &kind_entry->descriptors[item->variant];
    locations = descriptor->categories & 0x3ff;
    bit = 1;
    index = 0;
    for (; index < 10; ++index) {
        if ((locations & bit) != 0) {
try_slot:
            slot = actor->hands->slots;
            slot += handslot_routes[index].slot;
            if (*slot == 0)
                return handslot_routes[index].slot;
            if (handslot_routes[index].fallback == 0)
                return -1;
            index = handslot_routes[index].fallback;
            goto try_slot;
        }
        bit <<= 1;
    }
    return 0;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef handslot_prompt
#undef handslot_routes
#undef handslot_suffixes
#undef handslot_enabled
#undef menu_list_count
#endif

#undef definition_groups
