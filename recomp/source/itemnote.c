/* Definition-filtered item notification recovered from MAJIK.EXE. */

struct itemnote_item {
    struct itemnote_item far *next;
    char unused_04[0xb];
    unsigned char variant;
    unsigned flags;
    unsigned char subtype;
    unsigned char category;
};

struct itemnote_equipment {
    struct itemnote_item far *slots[3];
};

struct itemnote_owner {
    char unused_00[0x18];
    struct itemnote_item far *loose_items;
    struct itemnote_equipment far *equipment;
};

struct itemnote_variant_definition {
    char unused_00[0x1d];
    unsigned primary_mask;
    unsigned secondary_mask;
};

struct itemnote_subtype_definition {
    char unused_00[5];
    struct itemnote_variant_definition far *variants;
    char unused_09[2];
};

struct itemnote_category_definition {
    struct itemnote_subtype_definition subtypes[1];
};

extern unsigned char nd003a;
#define itemnote_category_definitions \
    ((struct itemnote_category_definition far * far *) \
         (&nd003a + 16765U))
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
extern void clear_item_notification_context(void);
extern void notify_item(struct itemnote_item far *item, void far *context);
extern struct itemnote_item far *
    finish_item_notifications(char far *message, int mode);
#endif
extern int write_message_line(char far *message);

#ifdef QMAJIK_NATIVE_DATA_MENU
#define primary_item_context \
    (*(void far * near *)((unsigned char near *)&nd005 + 114))
#define secondary_item_context \
    (*(void far * near *)((unsigned char near *)&nd005 + 118))
#define item_notification_mode (*(int near *)((unsigned char near *)&nd005 + 3780))
#define no_item_notification_message ((char near *)&nd005 + 5537)
#define item_notification_message ((char near *)&nd005 + 5559)
#else
void far *primary_item_context;
void far *secondary_item_context;
int item_notification_mode;
char no_item_notification_message[] = "No applicable objects";
char item_notification_message[] = "Which one: ";
#endif

void far *notify_matching_items(owner, primary_mask, secondary_mask)
struct itemnote_owner far *owner;
register unsigned primary_mask;
register unsigned secondary_mask;
{
    struct itemnote_variant_definition far *variant_definition;
    struct itemnote_subtype_definition far *subtype_definition;
    struct itemnote_item far *current;

    clear_item_notification_context();

    if (owner->equipment != 0) {
        if (owner->equipment->slots[0] != 0) {
            subtype_definition =
                &itemnote_category_definitions[
                     owner->equipment->slots[0]->category]
                     ->subtypes[owner->equipment->slots[0]->subtype];
            variant_definition =
                &subtype_definition->variants[
                    owner->equipment->slots[0]->variant];
            if (((primary_mask != 0 &&
                  (variant_definition->primary_mask & primary_mask) != 0) ||
                 primary_mask == 0))
                notify_item(owner->equipment->slots[0], primary_item_context);

            if (secondary_mask != 0 &&
                (variant_definition->secondary_mask & secondary_mask) != 0)
                notify_item(owner->equipment->slots[0], primary_item_context);
        }

        if (owner->equipment->slots[1] != 0) {
            subtype_definition =
                &itemnote_category_definitions[
                     owner->equipment->slots[1]->category]
                     ->subtypes[owner->equipment->slots[1]->subtype];
            variant_definition =
                &subtype_definition->variants[
                    owner->equipment->slots[1]->variant];
            if (((primary_mask != 0 &&
                  (variant_definition->primary_mask & primary_mask) != 0) ||
                 primary_mask == 0) &&
                owner->equipment->slots[1] != owner->equipment->slots[2] &&
                owner->equipment->slots[1] != owner->equipment->slots[0])
                notify_item(owner->equipment->slots[1], secondary_item_context);

            if (secondary_mask != 0 &&
                (variant_definition->secondary_mask & secondary_mask) != 0 &&
                owner->equipment->slots[1] != owner->equipment->slots[2] &&
                owner->equipment->slots[1] != owner->equipment->slots[0])
                notify_item(owner->equipment->slots[1], secondary_item_context);
        }
    }

    if (owner->loose_items != 0) {
        current = owner->loose_items;
        while (current != 0) {
            subtype_definition =
                &itemnote_category_definitions[current->category]
                     ->subtypes[current->subtype];
            variant_definition =
                &subtype_definition->variants[current->variant];
            if ((((primary_mask != 0 &&
                   (variant_definition->primary_mask & primary_mask) != 0) ||
                  primary_mask == 0)) &&
                (current->flags & 0x10) == 0)
                notify_item(current, 0);

            if (secondary_mask != 0 &&
                (variant_definition->secondary_mask & secondary_mask) != 0 &&
                (current->flags & 0x10) == 0)
                notify_item(current, 0);

            while (current->next != 0 && (current->flags & 1) != 0)
                current = current->next;
            if (current != 0)
                current = current->next;
        }
    }

    if (item_notification_mode == 0) {
        write_message_line(no_item_notification_message);
        return 0;
    }
    current = finish_item_notifications(item_notification_message, 0);
    return current;
}

#undef itemnote_category_definitions
