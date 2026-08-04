/* Pack-list keyboard action recovered from MAJIK.EXE. */

struct action_i_item {
    struct action_i_item far *next;
    char unused_0004[0x0c];
    unsigned int flags;
};

union action_i_item_pointer {
    long value;
    struct action_i_item far *pointer;
    struct {
        unsigned int offset;
        unsigned int segment;
    } words;
};

struct action_i_actor {
    char unused_0000[0x18];
    union action_i_item_pointer pack;
};

#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_count (*(int near *)((unsigned char near *)&nd005 + 3780))
#else
static int menu_list_count;
#endif

extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern int write_message_line(char far *text);
extern void far *select_menu_list_record(char far *prompt, int silent);

#ifdef QMAJIK_NATIVE_DATA_MENU
#define action_i_empty_pack ((char near *)&nd005 + 6021)
#define action_i_pack_prompt ((char near *)&nd005 + 6042)
#else
char action_i_empty_pack[] = "nothing in your pack";
char action_i_pack_prompt[] = "Pack: ";
#endif

int action_i(struct action_i_actor far *actor)
{
    union action_i_item_pointer item;

    if ((item.value = actor->pack.value) == 0L)
        goto empty_pack;
    clear_screen_entries();
    while (item.pointer != 0) {
        if ((item.pointer->flags & 0x10) == 0)
            add_text_list_entry(item.pointer, 0);
        while (item.pointer->next != 0 &&
               (item.pointer->flags & 1) != 0)
            item.pointer = item.pointer->next;
        if (item.pointer != 0)
            item.pointer = item.pointer->next;
    }
    if (menu_list_count != 0)
        goto select_item;

empty_pack:
    write_message_line(action_i_empty_pack);
    goto done;

select_item:
    item.pointer = select_menu_list_record(action_i_pack_prompt, 1);

done:
    return 0;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef action_i_pack_prompt
#undef action_i_empty_pack
#undef menu_list_count
#endif
