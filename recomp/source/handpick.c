/* In-hand item selector recovered from MAJIK.EXE. */

struct hand_item {
    struct hand_item far *next;
    char unused_0004[0x0b];
    unsigned char variant;
    char unused_0010[2];
    unsigned char type;
    unsigned char group;
};

struct hand_equipment {
    struct hand_item far *first;
    struct hand_item far *second;
};

struct hand_actor {
    char unused_0000[0x1c];
    struct hand_equipment far *hands;
};

struct hand_descriptor {
    char unused_0000[0x1d];
    unsigned int flags;
    char unused_001f[2];
};

struct hand_definition {
    char unused_0000[5];
    struct hand_descriptor far *descriptors;
    char unused_0009[2];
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

void far *select_actor_item_by_mask(actor, mask)
struct hand_actor far *actor;
unsigned int mask;
{
    struct hand_descriptor far *descriptor;
    struct hand_definition far *definition;

    clear_screen_entries();
    if (actor->hands != 0) {
        if (actor->hands->first != 0) {
            definition = &definition_groups[actor->hands->first->group]
                                           [actor->hands->first->type];
            descriptor = &definition->descriptors[
                actor->hands->first->variant];
            if ((mask != 0 &&
                 (descriptor->flags & mask) != 0) ||
                mask == 0) {
                if (actor->hands->second == 0 ||
                    actor->hands->second == actor->hands->first)
                    return actor->hands->first;
                add_text_list_entry(actor->hands->first, 0);
            }
        }
        if (actor->hands->second != 0) {
            definition = &definition_groups[actor->hands->second->group]
                                           [actor->hands->second->type];
            descriptor = &definition->descriptors[
                actor->hands->second->variant];
            if ((mask != 0 &&
                 (descriptor->flags & mask) != 0) ||
                mask == 0) {
                if (actor->hands->first == 0 ||
                    actor->hands->second == actor->hands->first)
                    return actor->hands->second;
                add_text_list_entry(actor->hands->second, 0);
            }
        }
    }
    return select_menu_list_record(hand_prompt, 1);
}

#undef definition_groups
