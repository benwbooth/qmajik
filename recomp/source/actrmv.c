#include "gstate.h"
/* Actor removal and relationship cleanup recovered from MAJIK.EXE. */

/* Pool-record view of the leader-bond effects looked up here. */
struct removal_record {
    struct removal_record far *next;    /* +0x00 */
    struct removal_record far *previous;/* +0x04 */
    unsigned int kind;                  /* +0x08: effect kind */
    unsigned int handler;               /* +0x0a: handler-table index */
    unsigned int flags;                 /* +0x0c: attach flags */
    unsigned int tag;                   /* +0x0e: second identifier */
    unsigned int strength;              /* +0x10 */
    unsigned int magnitude;             /* +0x12 */
};

/* Full creature-record view (49 bytes; recomp/NAMING.md). */
struct removal_actor {
    struct removal_actor far *next;     /* +0x00 */
    struct removal_actor far *previous; /* +0x04 */
    struct removal_record far *effects; /* +0x08: the creature's own effect chain */
    struct removal_actor far *leader;   /* +0x0c: who it follows */
    struct removal_actor far *quarry;   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                 /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x80 = no longer there */
};

/* Head of the creature chain at game state +0x13f (catalog section 11). */
#define actor_list \
    (*(struct removal_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_CREATURE_LIST_OFFSET))
extern int remove_actor_from_cell();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void far *find_record_by_kind();
#endif
extern int detach_and_free_effect();
extern int write_message_line(char far *message);
extern int remove_creature_at();

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define missing_owner_record ((char near *)&bestiary_data + 17365)
#else
static char missing_owner_record[] =
    "actor owner record missing during removal";
#endif

/* Releases a creature without a death: remove_actor_from_cell (bound to
   release_name_slots in the umbrella unit) frees its name slots, then
   every living creature clearing quarry links at it is unlinked, and each
   follower loses its leader link and the leader-bond effects (kinds 0x58,
   0x59, 0x81; a missing 0x58 is reported).  Finally its square is
   redrawn. */
int remove_parley_actor(struct removal_actor far *actor)
{
    struct removal_actor far *scan;
    struct removal_record far *record;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 0;

    remove_actor_from_cell(actor);
    scan = actor_list;
    while (scan != 0) {
        if (scan->quarry == actor)
            scan->quarry = 0;
        if (scan->leader == actor) {
            scan->leader = 0;
            record = find_record_by_kind(scan->effects, 0x58);
            if (record != 0)
                detach_and_free_effect(scan, record);
            else
                write_message_line(missing_owner_record);
            record = find_record_by_kind(scan->effects, 0x59);
            if (record != 0)
                detach_and_free_effect(scan, record);
            record = find_record_by_kind(scan->effects, 0x81);
            if (record != 0)
                detach_and_free_effect(scan, record);
        }
        scan = scan->next;
    }

    remove_creature_at(actor->row, actor->column);
    return 0;
}
