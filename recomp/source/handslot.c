/* Equipment-slot selection helpers recovered from MAJIK.EXE. */

struct handslot_item {
    char unused_0000[0x0f];
    unsigned char variant;
    char unused_0010[2];
    unsigned char type;
    unsigned char group;
};

struct handslot_equipment {
    struct handslot_item far *slots[16];
};

struct handslot_actor {
    char unused_0000[0x1c];
    struct handslot_equipment far *hands;
};

struct handslot_descriptor {
    char unused_0000[0x1d];
    unsigned int flags;
    char unused_001f[2];
};

struct handslot_definition {
    char unused_0000[5];
    struct handslot_descriptor far *descriptors;
    char unused_0009[2];
};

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

int find_available_hand_slot(struct handslot_actor far *actor,
                             struct handslot_item far *item)
{
    struct handslot_item far * far *slot;
    struct handslot_descriptor far *descriptor;
    unsigned int usable_slots;
    struct handslot_definition far *definition;
    register int index;
    register unsigned int bit;

    definition = &definition_groups[item->group][item->type];
    descriptor = &definition->descriptors[item->variant];
    usable_slots = descriptor->flags & 0x3ff;
    bit = 1;
    index = 0;
    for (; index < 10; ++index) {
        if ((usable_slots & bit) != 0) {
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
