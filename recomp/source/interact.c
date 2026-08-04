#include "gstate.h"
/* Melee swing at a creature's quarry recovered from MAJIK.EXE. */

/* Bare record-header view; only the chain is walked (find-by-kind). */
struct interaction_record {
    struct interaction_record far *next;
};

/* Partial creature-record view (49 bytes; recomp/NAMING.md). */
struct interaction_actor {
    struct interaction_actor far *next;     /* +0x00 */
    struct interaction_actor far *previous; /* +0x04 */
    void far *records;                      /* +0x08: the creature's own effect chain */
    unsigned int flags;                     /* +0x0c: header flags word */
    unsigned int tag;                       /* +0x0e: second identifier */
    struct interaction_actor far *quarry;   /* +0x10: what it has fixed on */
    void far *stats;                        /* +0x14: 28-byte stats block */
    void far *inventory;                    /* +0x18: pack chain */
    void far *equipment_slots;              /* +0x1c: sixteen slot pointers */
    int spare_words[2];                     /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                       /* +0x24: banked turn credit; the swing's cost lands here */
    unsigned char variant;                  /* +0x26 */
    unsigned char kind_index;               /* +0x27 */
    unsigned char level;                    /* +0x28 */
    unsigned char armour;                   /* +0x29 */
    unsigned char shield;                   /* +0x2a */
    unsigned char row;                      /* +0x2b: the square it stands on */
    unsigned char column;                   /* +0x2c */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the hero pointer at +0x143
 * is read here.
 */
struct interaction_shared_state {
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
    struct interaction_actor far *current_actor; /* +0x143: the hero */
};

#define interaction_shared \
    (*(struct interaction_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern void far * find_record_by_key_8();
extern int random_below();
extern int object_attempt_step();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern int write_message_line();
extern char far * describe_related_owner();
extern int remove_actor_effect_chain();
extern int resolve_actor_attack();
extern int play_sound_effect();
extern int melee_apply_hit_damage();
extern int compute_actor_link_tier();
extern int actor_minimum_value();

#ifndef interaction_message_buffer
extern char far shared_message_buffer[];
#define interaction_message_buffer shared_message_buffer
#endif
#ifndef interaction_prefix
char interaction_prefix[] = "the ";
#endif
char interaction_first_suffix[] = " takes a swing at";
char interaction_current_suffix[] = " you!";
char interaction_other_prefix[] = " the ";
char interaction_second_suffix[] = " hits";

/* One melee swing at the creature's quarry.  A creature carrying a
   kind-0x89 effect staggers one random step instead (numpad die, 5 = no
   direction).  Otherwise: announce the swing when the hero can see it,
   strip the quarry's kind-0x1a effect (attacked things lose it), resolve
   the to-hit (resolve_actor_attack), on a hit announce and apply the
   melee damage, and charge the swing's turn cost -- the attacker's pace
   over its link tier, plus one -- to its stored moves.  Answers 1 when a
   swing happened, 0 with no quarry, or the stagger step's own answer. */
int process_target_interaction(struct interaction_actor far *actor,
                               struct interaction_record far *record)
{
    struct interaction_actor far *quarry;
    register int direction;

    /* kind 0x89: the confusion-style effect forcing a random stagger */
    if (find_record_by_key_8(actor->records, 0x89) != 0) {
        do {
        } while ((direction = random_below(9)) == 5);
        direction = object_attempt_step(actor, direction);
        return direction;
    }

    quarry = actor->quarry;
    if (quarry == 0)
        return 0;

    if (find_visible_actor(
            interaction_shared.current_actor->row,
            interaction_shared.current_actor->column,
            actor->row, actor->column) != 0) {
        strcpy(interaction_message_buffer,
                                  interaction_prefix);
        strcat(interaction_message_buffer,
                                   describe_related_owner(actor));
        strcat(interaction_message_buffer,
                                   interaction_first_suffix);
        if (actor->quarry == interaction_shared.current_actor) {
            strcat(interaction_message_buffer,
                                       interaction_current_suffix);
        } else {
            strcat(interaction_message_buffer,
                                       interaction_other_prefix);
            strcat(interaction_message_buffer,
                                       describe_related_owner(quarry));
        }
        write_message_line(interaction_message_buffer);
    }

    /* kind 0x1a: stripped from the quarry as it is attacked */
    if ((record = find_record_by_key_8(quarry->records, 0x1a)) != 0)
        remove_actor_effect_chain(quarry, record);

    if (resolve_actor_attack(actor, quarry) != 0) {
        play_sound_effect(1);
        if (find_visible_actor(
                interaction_shared.current_actor->row,
                interaction_shared.current_actor->column,
                actor->row, actor->column) != 0) {
            strcpy(interaction_message_buffer,
                                      interaction_prefix);
            strcat(interaction_message_buffer,
                                       describe_related_owner(actor));
            strcat(interaction_message_buffer,
                                       interaction_second_suffix);
            if (actor->quarry == interaction_shared.current_actor) {
                strcat(interaction_message_buffer,
                                           interaction_current_suffix);
            } else {
                strcat(interaction_message_buffer,
                                           interaction_other_prefix);
                strcat(interaction_message_buffer,
                                           describe_related_owner(quarry));
            }
            write_message_line(interaction_message_buffer);
        }
        melee_apply_hit_damage(actor, quarry);
    }

    /* the register temp doubles as the turn-cost divisor from here on */
    direction = compute_actor_link_tier(actor);
    actor->stored_moves +=
        actor_minimum_value(actor) / direction + 1;
    return 1;
}
