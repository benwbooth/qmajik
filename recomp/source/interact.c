#include "gstate.h"
/* Melee swing at a creature's quarry recovered from MAJIK.EXE. */

enum interaction_layout {
    INTERACTION_DGROUP_PREFIX_BYTES = 10,
    INTERACTION_DIRECTION_TABLE_TAIL_BYTES = 40,
    INTERACTION_GLYPH_HELP_PREFIX_BYTES = 11
};

enum interaction_rule {
    INTERACTION_CONFUSION_DIRECTION_ROLL = 9,
    INTERACTION_MOVE_COST_BONUS = 1
};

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
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];
                                             /* +0x20 allocator-cleared words */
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
    unsigned char dgroup_prefix[INTERACTION_DGROUP_PREFIX_BYTES];
                                        /* before first C data object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char direction_table_tail[INTERACTION_DIRECTION_TABLE_TAIL_BYTES];
                                        /* +0x38: direction/path tables */
    unsigned char output_glyph;         /* +0x60: one-character string glyphs are drawn through */
    unsigned char glyph_help_prefix[INTERACTION_GLYPH_HELP_PREFIX_BYTES];
                                        /* +0x61: glyph/help prefix */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char help_and_message_storage[QMAJIK_HELP_MESSAGE_STORAGE_BYTES]; /* +0x6e: help pointers and message/glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte squares */
    void far *reserved_runtime_pointer;       /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;               /* +0x110: saved square image */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    unsigned char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];
                                        /* +0x118: view transition state */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    unsigned char event_allocator_state[QMAJIK_EVENT_ALLOCATOR_STATE_BYTES];
                                        /* +0x122: event allocator state */
    int shown_top;                      /* +0x129: last-drawn corner */
    int shown_left;                     /* +0x12b */
    unsigned char event_queue_prefix[QMAJIK_EVENT_QUEUE_STATE_BYTES];
                                        /* +0x12d: before event queue */
    void far *holders;                  /* +0x131: event queue / holder list head */
    void far *acting_creature;          /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen;                   /* +0x13b: glyph+flag cell grid, 50 per row */
    void far *live_creatures;            /* +0x13f: head of the live-creature chain */
    struct interaction_actor far *current_actor; /* +0x143: the hero */
};

#define interaction_shared \
    (*(struct interaction_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern void far * find_record_by_kind();
extern int random_below();
extern int object_attempt_step();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern int write_message_line();
extern char far * describe_related_owner();
extern int detach_and_free_effect();
extern int resolve_actor_attack();
extern int play_sound_effect();
extern int melee_apply_hit_damage();
extern int attack_speed_tier();
extern int pace_after_effects();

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
   confusion effect staggers one random noncentral step instead.  Otherwise:
   announce the swing when the hero can see it, strip the quarry's running
   effect, resolve
   the to-hit (resolve_actor_attack), on a hit announce and apply the
   melee damage, and charge the swing's turn cost -- the attacker's pace
   over its link tier, plus one -- to its stored moves.  Answers 1 when a
   swing happened, 0 with no quarry, or the stagger step's own answer. */
int process_target_interaction(struct interaction_actor far *actor,
                               struct interaction_record far *record)
{
    struct interaction_actor far *quarry;
    register int direction_or_speed_tier;

    if (find_record_by_kind(actor->records,
                            QMAJIK_EFFECT_CONFUSION) != 0) {
        do {
        } while ((direction_or_speed_tier =
                      random_below(INTERACTION_CONFUSION_DIRECTION_ROLL)) ==
                 QMAJIK_DIRECTION_CENTER);
        direction_or_speed_tier =
            object_attempt_step(actor, direction_or_speed_tier);
        return direction_or_speed_tier;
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

    if ((record = find_record_by_kind(
             quarry->records, QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(quarry, record);

    if (resolve_actor_attack(actor, quarry) != 0) {
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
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

    /* Preserve the recovered register reuse for the turn-cost divisor. */
    direction_or_speed_tier = attack_speed_tier(actor);
    actor->stored_moves +=
        pace_after_effects(actor) / direction_or_speed_tier +
        INTERACTION_MOVE_COST_BONUS;
    return 1;
}
