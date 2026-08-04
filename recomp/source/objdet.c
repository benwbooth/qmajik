#include "gstate.h"
/* Map-cell object-chain detachment recovered from MAJIK.EXE. */

struct object_node {
    struct object_node far *next;
    struct object_node far *previous;
    char unused_08[5];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char category;
    unsigned char kind;
};

struct object_cell {
    int object_group;
    char unused_02[6];
};

struct object_row {
    struct object_cell cells[50];
};

struct display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct display_row {
    struct display_cell cells[50];
};

struct object_subtype {
    char unused_00[31];
    unsigned int flags;
};

struct object_definition {
    char unused_00[5];
    struct object_subtype far *subtypes;
    char unused_09[2];
};

struct object_category {
    struct object_definition far *definitions;
};

extern unsigned char nd003a;
#define object_display \
    (*(struct display_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
#define object_grid \
    (*(struct object_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#ifdef QMAJIK_NATIVE_DATA_CELL
#define object_groups (*(struct object_node far * far * near *)((unsigned char near *)&nd002 + 10))
#else
struct object_node far * far *object_groups;
#endif
#define object_categories \
    ((struct object_category far *)(&nd003a + 16765U))

extern int visit_chained_owner_actions(void far *node, int flags);
extern int report_cell_group_failure(char far *message);

char object_head_error[] = "lmi1";
char object_member_error[] = "lmi2";

int detach_object_chain(struct object_node far *record)
{
    struct object_node far *cursor;
    struct object_subtype far *subtype;
    struct object_definition far *definition;

    object_display[record->row].cells[record->column].flags |= 1;
    visit_chained_owner_actions(record, 0x3ee);
    cursor = object_groups[
        object_grid[record->row].cells[record->column].object_group];
    if (cursor == 0)
        report_cell_group_failure(object_head_error);

    if (cursor == record && cursor->next == 0) {
        object_groups[
            object_grid[record->row].cells[record->column].object_group] = 0;
        object_grid[record->row].cells[record->column].object_group = 0;
        record->row = 0;
        record->column = 0;
    } else {
        while (cursor != 0 && cursor != record)
            cursor = cursor->next;
        if (cursor == 0)
            report_cell_group_failure(object_member_error);

        definition = object_categories[record->kind].definitions +
                     record->category;
        subtype = definition->subtypes + record->variant;
        if ((subtype->flags & 0x8000) != 0) {
            while (cursor->next != 0) {
                if ((cursor->next->flags & 0x10) == 0)
                    break;
                do {
                    cursor = cursor->next;
                } while ((cursor->flags & 1) != 0);
            }
        } else {
            while ((cursor->flags & 1) != 0)
                cursor = cursor->next;
        }

        if (cursor->next != 0)
            cursor->next->previous = record->previous;

        if (object_groups[
                object_grid[record->row].cells[record->column].object_group]
            == record) {
            object_groups[
                object_grid[record->row].cells[record->column].object_group] =
                cursor->next;
            if (cursor->next == 0)
                object_grid[record->row].cells[record->column].object_group = 0;
        }

        if (record->previous != 0)
            record->previous->next = cursor->next;
        cursor->next = 0;
        record->previous = 0;

        cursor = record;
        while (cursor != 0) {
            cursor->row = 0;
            cursor->column = 0;
            cursor = cursor->next;
        }
    }
    return 0;
}
