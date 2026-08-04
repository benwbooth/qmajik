#include "gstate.h"
/* Shopkeeper customer tracking recovered from MAJIK.EXE. */

/* Item-record view (catalog section 6): flags bit 4 marks unpaid shop
   stock (in-file evidence; actionh.c sets and clears the same bit). */
struct tracking_item {
    struct tracking_item far *next;     /* +0x00 */
    struct tracking_item far *previous; /* +0x04 */
    int level;                          /* +0x08: the clamped level the factory fills */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f: variant within the kind's descriptors */
    unsigned int flags;                 /* +0x10: bit 4 = unpaid shop stock */
};

/* Partial view of a creature record (catalog section 3). */
struct tracking_actor {
    struct tracking_actor far *next;    /* +0x00: pool-record chain */
    struct tracking_actor far *previous;/* +0x04 */
    void far *effects;                  /* +0x08: effect chain; kind 0x88 = customer watch */
    void far *owner;                    /* +0x0c: the creature it serves, when recruited */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: the 28-byte stats block */
    struct tracking_item far *inventory;/* +0x18: carried-item list */
    struct tracking_item far * far *slots; /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;              /* +0x20: cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: bit 0 = never notices; bit 2 marks
                                           the watched customer (set on the hero) */
};

/* Creature record viewed while walking the live-creature chain. */
struct tracking_active_actor {
    struct tracking_active_actor far *next; /* +0x00: chain link */
    void far *previous;                 /* +0x04 */
    void far *effects;                  /* +0x08 */
    void far *owner;                    /* +0x0c */
    struct tracking_actor far *quarry;  /* +0x10: guards fix on the fleeing customer */
    void far *stats;                    /* +0x14 */
    void far *inventory;                /* +0x18 */
    void far *slots;                    /* +0x1c */
    void far *slots_spare;              /* +0x20 */
    int stored_moves;                   /* +0x24 */
    unsigned char variant;              /* +0x26: 0x10 = the town-guard template */
    unsigned char kind_index;           /* +0x27: 0 = the townsfolk kind */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: bit 0 = never notices, cleared to rouse */
};

/* +0x143 is the hero pointer (0x4_06B3, catalog section 11). */
#define current_actor \
    (*(struct tracking_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
/* +0x13f is the live-creature chain head (0x4_06AF). */
#define active_actor_head \
    (*(struct tracking_active_actor far * far *)(QMAJIK_GAME_DATA_BASE + 319U))
#ifdef QMAJIK_NAV_TRANSLATION_UNIT
#define repair_tracking_actor(actor)                                  \
    clear_node_marks((struct node_groups far *)(actor))
#else
extern void repair_tracking_actor(struct tracking_actor far *actor);
#endif
extern int __abs__(int value);
extern char far shared_message_buffer[];
#define tracking_message_buffer shared_message_buffer

#ifdef QMAJIK_C2844_SHARED_DATA
char tracking_created_message[22];
char tracking_subject_prefix[6];
char tracking_subject_suffix[25];
char tracking_visible_message[38];
char tracking_lost_message[29];
#else
char tracking_created_message[] = "Welcome to my Shoppe!";
char tracking_subject_prefix[] = "Hey! ";
char tracking_subject_suffix[] = ", you have not paid yet!";
char tracking_visible_message[] = "one more step and I call the guards!!";
char tracking_lost_message[] = "You thief!! Guards! Guards!!";
#endif

/* Shopkeeper turn: while the hero is in sight and within four squares,
   greet him once (attaching the kind-0x88 watch record) and mark him
   (mode bit 2).  Once watched, search the hero's inventory and sixteen
   equipment slots for unpaid stock (item flag bit 4): holding some
   within six squares draws a warning; holding some farther away calls
   the guards - every never-noticing townsfolk of variant 0x10 on the
   live chain is roused and fixed on the hero, and the shop marks are
   cleared.  A customer who left empty-handed just loses the watch. */
int update_actor_tracking(struct tracking_actor far *actor)
{
    struct tracking_item far *item;
    struct tracking_item far * far *slot;
    void far *record;
    struct tracking_active_actor far *cursor;
    register int found;
    register int index;

    actor->stored_moves += actor_minimum_value(actor);

    if (find_visible_actor(actor->row, actor->column,
                           current_actor->row, current_actor->column) != 0 &&
        __abs__(actor->row - current_actor->row) < 5 &&
        __abs__(actor->column - current_actor->column) < 5) {
        current_actor->modes |= 4;
        record = find_record_by_key_8(actor->effects, 0x88);
        if (record != 0)
            return 1;
        create_at_head_8(actor, 0x88, 0, 0, 0, 0);
        write_message_line(tracking_created_message);
        return 1;
    }

    record = find_record_by_key_8(actor->effects, 0x88);
    if (record != 0) {
        found = 0;
        item = current_actor->inventory;
        while (item != 0) {
            if ((item->flags & 4) != 0) {
                found = 1;
                break;
            }
            item = item->next;
        }

        if (found == 0 && current_actor->slots != 0) {
            slot = current_actor->slots;
            for (index = 0; index < 16; ++index) {
                item = *slot;
                while (item != 0) {
                    if ((item->flags & 4) != 0) {
                        found = 1;
                        break;
                    }
                    item = item->next;
                }
                if (found != 0)
                    break;
                ++slot;
            }
        }

        if (found != 0) {
            if (__abs__(actor->row - current_actor->row) < 6 &&
                __abs__(actor->column - current_actor->column) < 6) {
                strcpy(tracking_message_buffer, tracking_subject_prefix);
                strcat(tracking_message_buffer,
                       describe_related_owner(current_actor));
                strcat(tracking_message_buffer, tracking_subject_suffix);
                write_message_line(tracking_message_buffer);
                write_message_line(tracking_visible_message);
                return 1;
            }

            current_actor->modes &= 0xfb;
            write_message_line(tracking_lost_message);
            actor->modes &= 0xfe;
            remove_actor_effect_chain(actor, record);

            cursor = active_actor_head;
            while (cursor != 0) {
                if (cursor->kind_index == 0 && cursor->variant == 0x10) {
                    select_record_mode(cursor, 1);
                    cursor->quarry = current_actor;
                    cursor->modes &= 0xfe;
                }
                cursor = cursor->next;
            }
            repair_tracking_actor(current_actor);
        } else if (__abs__(actor->row - current_actor->row) > 6 ||
                   __abs__(actor->column - current_actor->column) > 6) {
            current_actor->modes &= 0xfb;
            if (record != 0)
                remove_actor_effect_chain(actor, record);
        }
    }
    return 1;
}
