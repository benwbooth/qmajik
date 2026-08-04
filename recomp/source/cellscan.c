#include "gstate.h"
/* Actor-cell linked-object scan recovered from MAJIK.EXE. */

/* Creature record (49 bytes, see recomp/NAMING.md). */
struct actor_record {
    struct actor_record far *next;        /* +0x00 chain link */
    struct actor_record far *previous;    /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 the 28-byte stats block */
    void far *inventory;                  /* +0x18 carried-item list */
    void far *slots;                      /* +0x1c equipment-slot pointers */
    char before_stored_moves[4];          /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                     /* +0x24 banked turn credit */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d */
    unsigned char glyph;                  /* +0x2e display code */
    unsigned char temperament;            /* +0x2f chase-ladder rank */
    unsigned char modes;                  /* +0x30 second flags byte; 0x40 requests this scan */
};

/* Grid entry (8 bytes per map square); only the floor list is used. */
struct map_cell {
    int object_index;                     /* +0x00 floor-list table index */
    int creature;                         /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

typedef struct map_cell map_row[50];

/* Item record on the floor list; only chain link and effects are read. */
struct object_node {
    struct object_node far *next;         /* +0x00 chain link */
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
    void far *effects;                    /* +0x14 the item's effect chain */
};

struct object_slot {
    struct object_node far *object;
};

/* Game-state block view; only the grid pointer is used. */
struct map_state_record {
    char before_cells[0x108];             /* view metrics, tables, pointers — unread here */
    map_row far *map_cells;               /* +0x108 the grid pointer */
};

extern unsigned char actor_detach_error;
#define map_state \
    (*(struct map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define object_slots \
    (*(struct object_slot far * far *)&actor_detach_error)

/* Scan the items lying on the creature's square: a kind-0x82 effect
   fires accumulate_record_value, a kind-0x93 effect fires
   update_active_record_value; with neither present the creature's 0x40
   mode bit is cleared. */
int scan_actor_cell_objects(struct actor_record far *actor)
{
    struct object_node far *node;

    node = object_slots[
        map_state.map_cells[actor->row][actor->column].object_index].object;
    while (node != 0) {
        if (find_record_by_key_8(node->effects, 0x82) != 0) {
            accumulate_record_value(actor, 0, 0);
            return 0;
        }
        if (find_record_by_key_8(node->effects, 0x93) != 0) {
            update_active_record_value(actor, 0, 0);
            return 0;
        }
        node = node->next;
    }
    actor->modes &= 0xbf;
    return 1;
}


#undef object_slots
#undef map_state
