/* Applicable carried-object selector recovered from MAJIK.EXE. */

struct selectable_item {
    struct selectable_item far *next;
    char unused_0004[0x0c];
    unsigned int flags;
};

struct selectable_hands {
    struct selectable_item far *primary;
    struct selectable_item far *secondary;
    struct selectable_item far *paired;
};

struct selectable_actor {
    char unused_0000[0x18];
    struct selectable_item far *pack;
    struct selectable_hands far *hands;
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

struct selectable_item far *select_applicable_object(
    struct selectable_actor far *actor, int selection_kind)
{
    struct selectable_item far *item;
    struct selectable_item far *choice;

    clear_screen_entries();
    if (actor->hands != 0) {
        if (actor->hands->primary != 0) {
            add_text_list_entry(actor->hands->primary, right_hand_name);
            choice = actor->hands->primary;
        }
        if (actor->hands->secondary != 0 &&
            actor->hands->secondary != actor->hands->paired &&
            actor->hands->secondary != actor->hands->primary) {
            add_text_list_entry(actor->hands->secondary, left_hand_name);
            choice = actor->hands->secondary;
        }
    }

    if (actor->pack != 0) {
        item = actor->pack;
        while (item != 0) {
            if ((item->flags & 0x10) == 0)
                add_text_list_entry(item, 0);
            choice = item;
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
