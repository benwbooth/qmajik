#include "gstate.h"
/* Square floor-list item detachment recovered from MAJIK.EXE. */

/* Item-record view of a floor item (recomp/NAMING.md). */
struct object_node {
    struct object_node far *next;       /* +0x00 chain link */
    struct object_node far *previous;   /* +0x04 backward link */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f variant within the kind table */
    unsigned int flags;                 /* +0x10 item flags: bit 1 groups a record with
                                           the next, 0x10 = in a pile */
    unsigned char kind;                 /* +0x12 kind within the class table */
    unsigned char object_class;         /* +0x13 which class table */
};

/* Grid entry; only the floor-list index is used. */
struct object_cell {
    int floor_list;                     /* +0x00 floor-list table index */
    char rest_of_entry[6];              /* +0x02 creature, record list, terrain */
};

struct object_row {
    struct object_cell cells[50];
};

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1 marks the square changed */
};

struct display_row {
    struct display_cell cells[50];
};

/* 33-byte item variant descriptor; only the flags word is used. */
struct object_subtype {
    char before_flags[31];              /* +0x00 dice, value, name fields */
    unsigned int flags;                 /* +0x1f descriptor flags; 0x8000 changes
                                           how a pile is spanned below */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct object_definition {
    char undecoded_head[5];             /* +0x00 not yet decoded */
    struct object_subtype far *subtypes; /* +0x05 the kind's variant table */
    char rank_flags[2];                 /* +0x09 */
};

/* One far pointer per class table (0x4_4C67, catalog 7). */
struct object_category {
    struct object_definition far *definitions;
};

extern unsigned char nd003a;
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define object_display \
    (*(struct display_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define object_grid \
    (*(struct object_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#ifdef QMAJIK_NATIVE_DATA_CELL
/* The floor-list table at 0x4_0ACA (catalog 9). */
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

/* Detach an item chain from its square's floor list: mark the screen
   cell changed, run the leaving actions (tag 0x3ee), then unlink the
   item's span — bit-1-grouped records travel together, and when the
   variant's descriptor flag 0x8000 is set the trailing in-pile items
   (flag 0x10) go with it — fixing the floor-table slot and clearing
   the detached records' squares.  "lmi1"/"lmi2" report a floor list
   that is empty or does not contain the item. */
int detach_object_chain(struct object_node far *record)
{
    struct object_node far *cursor;
    struct object_subtype far *subtype;
    struct object_definition far *definition;

    object_display[record->row].cells[record->column].flags |= 1;
    visit_chained_owner_actions(record, 0x3ee);
    cursor = object_groups[
        object_grid[record->row].cells[record->column].floor_list];
    if (cursor == 0)
        report_cell_group_failure(object_head_error);

    if (cursor == record && cursor->next == 0) {
        object_groups[
            object_grid[record->row].cells[record->column].floor_list] = 0;
        object_grid[record->row].cells[record->column].floor_list = 0;
        record->row = 0;
        record->column = 0;
    } else {
        while (cursor != 0 && cursor != record)
            cursor = cursor->next;
        if (cursor == 0)
            report_cell_group_failure(object_member_error);

        definition = object_categories[record->object_class].definitions +
                     record->kind;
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
                object_grid[record->row].cells[record->column].floor_list]
            == record) {
            object_groups[
                object_grid[record->row].cells[record->column].floor_list] =
                cursor->next;
            if (cursor->next == 0)
                object_grid[record->row].cells[record->column].floor_list = 0;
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
