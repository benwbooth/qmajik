#include "gstate.h"
/* Empty-cell item creation and occupant notification recovered from MAJIK.EXE. */

/* Grid entry (8 bytes per map square, see recomp/NAMING.md). */
struct cellmake_cell {
    unsigned int item_group;              /* +0x00 floor-list table index */
    unsigned int actor_group;             /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

typedef struct cellmake_cell cellmake_row[50];

/* Game-state block view (DGROUP, flat 0x40570). */
struct cellmake_map_state {
    char before_cells[0x108];             /* view metrics, tables, pointers — unread here */
    cellmake_row far *cells;              /* +0x108 the grid pointer */
    char before_focus[0x29];              /* images, view corners, clock — unread here */
    void far *focus_actor;                /* +0x135 the creature currently acting */
    char before_hero[0x0a];               /* message line, screen grid, creature count */
    void far *hero;                       /* +0x143 the hero pointer */
};

/* The triggering effect record; only its magnitude is read. */
struct cellmake_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Item record lying on the floor list. */
struct cellmake_item {
    struct cellmake_item far *next;       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f */
    unsigned int flags;                   /* +0x10 item flags */
    unsigned char kind;                   /* +0x12 kind within the class table */
    unsigned char object_class;           /* +0x13 which class table */
    void far *records;                    /* +0x14 the item's effect chain */
};

extern unsigned char actor_detach_error;
#define shared_cellmake_state \
    (*(struct cellmake_map_state far *)QMAJIK_GAME_DATA_BASE)
#define cellmake_item_groups \
    (*(struct cellmake_item far * far * far *)&actor_detach_error)
#define cellmake_actor_groups \
    (*(void far * far * far *)(&actor_detach_error + 4U))

/* Create a class-8 item at the square unless one carrying a kind-0x93
   effect already lies there (list index 0x18 when the hero is acting,
   0x15 otherwise), then run the new item's 0x45e records for an acting
   occupant and its 0x3f1 (arrival) records for any occupant. */
int create_item_in_empty_cell(struct cellmake_source far *source,
                              int row, int column)
{
    struct cellmake_item far *item;
    void far *actor;

    item = cellmake_item_groups[
        shared_cellmake_state.cells[row][column].item_group];
    while (item != 0) {
        if (find_record_by_key_8(item->records, 0x93) != 0)
            return 0;
        item = item->next;
    }

    if (shared_cellmake_state.focus_actor ==
        shared_cellmake_state.hero) {
        item = create_generated_actor(8, 0, 1, source->amount, -1, 0x18);
    } else {
        item = create_generated_actor(8, 0, 1, source->amount, -1, 0x15);
    }
    add_object_chain_to_cell(row, column, item);

    actor = cellmake_actor_groups[
        shared_cellmake_state.cells[row][column].actor_group];
    if (actor != 0 && shared_cellmake_state.hero == actor)
        visit_action_nodes(item->records, 0x45e, actor);
    if (actor != 0)
        visit_action_nodes(item->records, 0x3f1, actor);
    return 1;
}


#undef cellmake_actor_groups
#undef cellmake_item_groups
#undef shared_cellmake_state
