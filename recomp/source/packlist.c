/* Pack-list command. Recovered from MAJIK.EXE. */

/*
 * Partial view of an item record (recomp/NAMING.md item family): the walk
 * only reads the forward link and the flag word at +0x10.
 */
struct action_i_item {
    struct action_i_item far *next;
    struct action_i_item far *previous;
    unsigned int level;         /* +0x08: the clamped level the factory fills */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d: the square it lies on */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f: variant within the kind's 33-byte table */
    unsigned int flags;         /* +0x10: 0x1 next item is fastened on, 0x10 buried in a pile */
};

union action_i_item_pointer {
    long far_address;
    struct action_i_item far *pointer;
    struct {
        unsigned int offset;
        unsigned int segment;
    } words;
};

/* Partial view of a creature record: only the pack chain at +0x18 is read. */
struct action_i_actor {
    struct action_i_actor far *next;
    struct action_i_actor far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words */
    void far *quarry;           /* +0x10: what it has fixed on */
    void far *stats;            /* +0x14: 28-byte stats/kind block */
    union action_i_item_pointer pack;   /* +0x18: carried-inventory chain */
};

#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_count (*(int near *)((unsigned char near *)&menu_display_data + 3780))
#else
static int menu_list_count;
#endif

extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern int write_message_line(char far *text);
extern void far *select_menu_list_record(char far *prompt, int silent);

#ifdef QMAJIK_NATIVE_DATA_MENU
#define action_i_empty_pack ((char near *)&menu_display_data + 6021)
#define action_i_pack_prompt ((char near *)&menu_display_data + 6042)
#else
char action_i_empty_pack[] = "nothing in your pack";
char action_i_pack_prompt[] = "Pack: ";
#endif

/* i command: list the pack -- items buried in a pile (flag 0x10) are left
   out and each fastened run (flag 0x1 chains) counts as one entry -- then
   offer the pick menu. */
int list_pack(struct action_i_actor far *actor)
{
    union action_i_item_pointer item;

    if ((item.far_address = actor->pack.far_address) == 0L)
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
