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

extern char far *definition_groups[];
extern char special_definition;
extern void mark_linked_item(struct linked_item far *item,
                             void far *replacement);

struct linked_item far *select_special_item(struct item_holder far *holder)
{
    struct linked_item far *item = holder->items;
    struct linked_item far *result = 0;

    while (item != 0) {
        if (*(void far * far *)(definition_groups[item->group] +
                               (unsigned int)item->subtype * 11 + 5) ==
                (void far *)&special_definition &&
            item->variant == 0) {
            mark_linked_item(item, 0);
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
