#include "gstate.h"
/* Unnamed encoded map-target dispatch recovered from MAJIK.EXE. */

/* One eight-byte grid entry (recomp/NAMING.md grid entry). */
struct unnamed_target_cell {
    unsigned int floor_list;    /* +0x00: indexes the owner/floor list table at 0x4_0ACA */
    unsigned int creature;      /* +0x02: indexes the creature list table at 0x4_0ACE */
    unsigned int record_list;   /* +0x04: indexes the record list table at 0x4_0AD2 */
    unsigned int terrain;       /* +0x06: the position's kind word */
};

typedef struct unnamed_target_cell unnamed_target_row[50];

/* Pool record view: the magnitude word at +0x12 packs the target square,
   row in the low byte and column in the high byte. */
struct unnamed_target_selector {
    struct unnamed_target_selector far *next;
    struct unnamed_target_selector far *previous;
    unsigned int kind;          /* +0x08 */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    unsigned int encoded_position;      /* +0x12: magnitude -- packed row/column */
};

/* Opaque creature record standing on the square. */
struct unnamed_target_actor {
    char opaque;
};

/* Opaque floor record lying on the square. */
struct unnamed_target_position {
    char opaque;
};

extern unsigned char actor_detach_error;
#define target_map_cells \
    (*(unnamed_target_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 264U))
#define target_actor_table \
    (*(struct unnamed_target_actor far * far * far *) \
         (&actor_detach_error + 4U))
#define target_object_table \
    (*(struct unnamed_target_position far * far * far *) \
         &actor_detach_error)
extern int far resolve_item_impact(struct unnamed_target_actor far *actor,
                                   void far *item);
extern int far apply_mode_four_action(
    void far *owner, struct unnamed_target_position far *position);

/* Deliver a record's effect at the square its magnitude word names:
   a creature standing there takes the impact; failing that, whatever
   lies on the floor list gets the mode-four action. */
int dispatch_unnamed_encoded_target(
    void far *owner, struct unnamed_target_selector far *selector)
{
    struct unnamed_target_actor far *actor;
    struct unnamed_target_position far *position;

    if ((actor = target_actor_table[
             target_map_cells[selector->encoded_position & 0xff]
                             [(selector->encoded_position & 0xff00) >> 8]
                                 .creature]) != 0) {
        resolve_item_impact(actor, owner);
    } else {
        if ((position = target_object_table[
                 target_map_cells[selector->encoded_position & 0xff]
                                 [(selector->encoded_position & 0xff00) >> 8]
                                     .floor_list]) != 0)
            apply_mode_four_action(owner, position);
    }
    return 0;
}

#undef target_object_table
#undef target_actor_table
#undef target_map_cells
