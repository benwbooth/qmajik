/* Special linked-item selection recovered from MAJIK.EXE. */

struct linked_item {
    struct linked_item far *next;
    char unused_04[0x0b];
    unsigned char variant;
    unsigned int flags;
    unsigned char subtype;
    unsigned char group;
};

struct item_holder {
    char unused_00[0x18];
    struct linked_item far *items;
};

extern unsigned char nd003a;
#define definition_groups \
    ((char far * far *)(&nd003a + 16765U))
#define special_definition \
    (*(char far *)(&nd003a + 10374U))
extern int add_text_list_entry(void far *object, char far *suffix);

struct linked_item far *select_special_item(struct item_holder far *holder)
{
    struct linked_item far *item = holder->items;
    struct linked_item far *result = 0;

    while (item != 0) {
        if (*(void far * far *)(definition_groups[item->group] +
                               (unsigned int)item->subtype * 11 + 5) ==
                (void far *)&special_definition &&
            item->variant == 0) {
            add_text_list_entry(item, 0);
            result = item;
            while (item != 0) {
                if ((item->flags & 1) == 0)
                    break;
                item = item->next;
            }
        }
        item = item->next;
    }
    return result;
}

#undef special_definition
#undef definition_groups
