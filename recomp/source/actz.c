#include "gstate.h"
/* Zap-item keyboard action recovered from MAJIK.EXE. */

/* Pool record view of the kind-12 charges effect: the count lives in
   the magnitude word at +0x12. */
struct action_z_effect {
    struct action_z_effect far *next;
    struct action_z_effect far *previous;
    unsigned int kind;          /* +0x08: record kind, the find-by-kind key */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int charges;                /* +0x12: magnitude -- charges left */
};

/* Item record view: only the effect chain at +0x14 is read. */
struct action_z_item {
    struct action_z_item far *next;
    struct action_z_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    void far *effects;          /* +0x14: the item's effect chain */
};

/* Partial view of a creature record (recomp/NAMING.md). */
struct action_z_actor {
    struct action_z_actor far *next;
    struct action_z_actor far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    void far *pack;             /* +0x18: carried-inventory chain */
    void far *hands;            /* +0x1c: equipment-slot pointers */
    unsigned char spare_bytes[4];       /* +0x20: cleared on reuse; no recovered reader */
    int action_count;           /* +0x24: turn credit spent by acting */
    unsigned char variant;      /* +0x26 */
    unsigned char kind_index;   /* +0x27 */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;
    unsigned char column;
    unsigned char state_flags;  /* +0x2d */
    unsigned char glyph;        /* +0x2e */
    unsigned char temperament;  /* +0x2f */
    unsigned char modes;        /* +0x30: 0x4 blocked by the shopkeeper */
};

#define current_actor \
    (*(struct action_z_actor far * near *) \
          (QMAJIK_GAME_DATA_BASE + 323U))

extern int write_message_line(char far *text);
extern void far *find_record_by_key_8();
extern int clear_screen_entries(void);
extern void far *select_actor_item_by_mask();
extern int actor_minimum_value();
extern int visit_chained_owner_actions();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define action_z_nothing (*(char far * near *)((unsigned char near *)&nd005 + 16))
#define action_z_blocked (*(char far * near *)((unsigned char near *)&nd005 + 20))
#define action_z_no_hands ((char near *)&nd005 + 5518)
#define action_z_confused ((char near *)&nd005 + 5581)
#define action_z_no_charges ((char near *)&nd005 + 5602)
#define action_z_zero_charges ((char near *)&nd005 + 5628)
#else
static char action_z_nothing_text[] = "Nothing chosen.";
static char action_z_blocked_text[] =
    "Hey! NO horsing around near my stuff!";
static char far *action_z_nothing = action_z_nothing_text;
static char far *action_z_blocked = action_z_blocked_text;
static char action_z_no_hands[] = "You have no hands!";
static char action_z_confused[] = "too confused to zap!";
static char action_z_no_charges[] = "No charges on this puppy!";
static char action_z_zero_charges[] = "Zero charges left!";
#endif

/* z command: zap a wand (items passing category mask 0x8000). A kind-0x89
   effect on the actor means confusion; the item needs a kind-12 charges
   effect with charges left, and tag 0x3fc fires the zap itself. */
int action_z(struct action_z_actor far *actor)
{
    struct action_z_effect far *effect;
    struct action_z_item far *item;
    if (actor == current_actor && (actor->modes & 4) != 0) {
        write_message_line(action_z_blocked);
        goto done;
    }
    if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        write_message_line(action_z_confused);
        goto done;
    }
    if (actor->hands == 0)
        goto no_hands;
    clear_screen_entries();
    item = select_actor_item_by_mask(actor, 0x8000);
    if (item == 0) {
        write_message_line(action_z_nothing);
        goto done;
    }
    effect = find_record_by_key_8(item->effects, 12);
    if (effect == 0) {
        write_message_line(action_z_no_charges);
        goto done;
    }
    if (effect->charges == 0) {
        write_message_line(action_z_zero_charges);
        actor->action_count += actor_minimum_value(actor) / 2 + 1;
    } else {
        visit_chained_owner_actions(item, 0x3fc);
        --effect->charges;
        actor->action_count += actor_minimum_value(actor);
    }
    return 1;

no_hands:
    write_message_line(action_z_no_hands);

done:
    return 0;
}

#undef current_actor
