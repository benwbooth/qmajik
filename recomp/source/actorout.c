#include "gstate.h"
/* Record destruction, its message, and name-slot cleanup recovered from MAJIK.EXE. */

/*
 * Partial item-family view of a pool record (recomp/NAMING.md): position
 * bytes at +0x0d/+0x0e, flags word at +0x10, effect chain at +0x14.
 */
struct actor_record {
    struct actor_record far *next;      /* +0x00: rest of the chain being destroyed */
    struct actor_record far *previous;  /* +0x04 */
    int level;                          /* +0x08: the clamped level the factory fills */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d: zero when not on the map */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f: variant within the kind's table */
    int flags;                          /* +0x10: 0x80 = freed record */
    unsigned char kind;                 /* +0x12: kind within the class table */
    unsigned char item_class;           /* +0x13: which class table */
    void far *effects;                  /* +0x14: the record's effect chain */
};

/* Partial pool-record view of a kind-0x95 name effect. */
struct effect_record {
    struct effect_record far *next;     /* +0x00 */
    struct effect_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08: 0x95 = player-given name */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: which name slot the name lives in */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the hero pointer at +0x143
 * is read here.
 */
struct shared_actor_state_record {
    unsigned char dgroup_prefix[10];    /* DGROUP starts ten bytes before its first C object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[10];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char undecoded_a[0x28];    /* +0x38: not yet decoded */
    unsigned char output_glyph;         /* +0x60: one-character string glyphs are drawn through */
    unsigned char undecoded_b[0x0b];    /* +0x61: not yet decoded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char undecoded_c[0x92];    /* +0x6e: message and glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte squares */
    unsigned char undecoded_d[4];       /* +0x10c: not yet decoded */
    void far *wipe_image;               /* +0x110: saved square image */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    unsigned char undecoded_e[6];       /* +0x118: not yet decoded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    unsigned char undecoded_f[7];       /* +0x122: not yet decoded */
    int shown_top;                      /* +0x129: last-drawn corner */
    int shown_left;                     /* +0x12b */
    unsigned char undecoded_g[4];       /* +0x12d: not yet decoded */
    void far *holders;                  /* +0x131: event queue / holder list head */
    void far *acting_creature;          /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen;                   /* +0x13b: glyph+flag cell grid, 50 per row */
    int creatures_alive;                /* +0x13f */
    unsigned char undecoded_h[2];       /* +0x141: not yet decoded */
    struct actor_record far *current_actor; /* +0x143: the hero */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd003a;
/* Far-pointer table at nd003a+16944 (flat 0x44D10): each slot addresses a
   forty-byte player-given-name block, indexed by a name effect's magnitude. */
#define effect_action_table \
    ((void far * far *)(&nd003a + 16944U))
extern int detach_object_chain();
extern int path_reaches_coordinate();
extern int strcpy();
extern int strcat();
extern int write_message_line();
extern char far *format_item_display_name();
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * find_record_by_key_8();
#else
extern void far * find_record_by_key_8();
#endif
extern int clear_bytes();
extern int release_pooled_chain();

char actor_removal_prefix[] = "The";
char actor_removal_suffix[] = " is destroyed";
#ifndef actor_removal_message
extern char far shared_message_buffer[];
#define actor_removal_message shared_message_buffer
#endif

/* Destroy a record and everything chained behind it: detach it from its
   square when it stands on one, announce "The <name> is destroyed" when
   asked to and the hero has line of sight, blank the forty-byte name slot
   of every chained record that carries a kind-0x95 name effect, and hand
   the whole chain back to the pool.  A freed record (+0x10 flags == 0x80)
   is left alone. */
void far *remove_actor_record(struct actor_record far *actor,
                              void far *announce_source)
{
    struct actor_record far *cursor;
    struct effect_record far *effect;

    if (actor->flags == 0x80)
        return 0;

    if (actor->row != 0 && actor->column != 0)
        detach_object_chain(actor);

    if (announce_source != 0 &&
        path_reaches_coordinate(shared_actor_state.current_actor,
                      actor->row, actor->column) != 0) {
        strcpy(actor_removal_message,
                            actor_removal_prefix);
        strcat(actor_removal_message, format_item_display_name(actor));
        strcat(actor_removal_message,
                             actor_removal_suffix);
        write_message_line(actor_removal_message);
    }

    cursor = actor;
    while (cursor != 0) {
        if ((effect = find_record_by_key_8(cursor->effects, 0x95)) != 0)
            clear_bytes(effect_action_table[effect->magnitude], 0x28);
        cursor = cursor->next;
    }
    release_pooled_chain(actor);
    return 0;
}
