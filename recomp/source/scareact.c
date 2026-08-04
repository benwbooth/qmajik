#include "gstate.h"
/* Directional fear-action creation and messaging recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3); only the square
   it stands on is read here. */
struct actor_record {
    struct actor_record far *next;     /* +0x00: pool-record chain */
    struct actor_record far *previous; /* +0x04 */
    void far *effects;                 /* +0x08: the creature's effect chain */
    void far *target;                  /* +0x0c: actor link (chase target) */
    void far *quarry;                  /* +0x10: what it has fixed on */
    void far *stats;                   /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;             /* +0x18: role unrecorded */
    void far *slots;                   /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;             /* +0x20: role unrecorded */
    int stored_moves;                  /* +0x24: banked turn credit */
    unsigned char variant;             /* +0x26: variant template index */
    unsigned char kind_index;          /* +0x27: creature-kind index */
    unsigned char level;               /* +0x28 */
    unsigned char armour;              /* +0x29 */
    unsigned char shield;              /* +0x2a */
    unsigned char row;                 /* +0x2b: the square it stands on */
    unsigned char column;              /* +0x2c */
};

/* Effect record whose magnitude carries the fright strength. */
struct source_effect {
    struct source_effect far *next;     /* +0x00: pool-record chain */
    struct source_effect far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude - the fright strength */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct shared_actor_state_record {
    unsigned char dgroup_head[10];       /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;    /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                      /* +0x0c: map-view squares across */
    int view_height;                     /* +0x0e: map-view squares down */
    int column_steps[10];                /* +0x10: per-direction column deltas */
    int row_steps[10];                   /* +0x24: per-direction row deltas */
    int direction_pairs[20];             /* +0x38: direction-walk word pairs (see gridcalc.c) */
    char glyph_echo[2];                  /* +0x60: one-character string glyphs are drawn through */
    int spare_view_words[5];             /* +0x62: role unrecorded */
    int map_showing;                     /* +0x6c: zero until the dungeon view is on screen */
    char far *state_texts[36];           /* +0x6e: far pointers into the state string block */
    int spare_text_word;                 /* +0xfe: role unrecorded */
    void far *run_image;                 /* +0x100: run image / wipe tile */
    void far *region_buffer;             /* +0x104 */
    void far *grid;                      /* +0x108: the 100x50 grid of 8-byte entries */
    void far *spare_pointer;             /* +0x10c: role unrecorded */
    void far *wipe_image;                /* +0x110: saved square image the view is repaired with */
    int view_top;                        /* +0x114: map corner the view shows */
    int view_left;                       /* +0x116 */
    char spare_clock_bytes[6];           /* +0x118: role unrecorded */
    int game_clock;                      /* +0x11e: the turn counter */
    int dungeon_level;                   /* +0x120 */
    char spare_level_bytes[7];           /* +0x122: role unrecorded */
    int shown_top;                       /* +0x129: last-drawn view corner */
    int shown_left;                      /* +0x12b */
    char spare_shown_bytes[4];           /* +0x12d: role unrecorded */
    void far *event_queue;               /* +0x131: event/holder list head */
    struct actor_record far *focus_actor;/* +0x135: actor the running action applies to */
    int message_line;                    /* +0x139: which message line is next */
    void far *screen_cells;              /* +0x13b: the drawn character grid */
    long creatures_alive;                /* +0x13f */
    struct actor_record far *hero;       /* +0x143: the hero (player) pointer */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int apply_record_delta(struct actor_record far *from,
                                struct actor_record far *to);
extern int random_below();
extern int set_record_state();
extern void far *prepend_effect_record();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern int write_message_line();
extern char far *describe_related_owner();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char scare_action_message[157];
char scare_action_prefix[] = "the ";
char scare_action_suffix[] = " runs away";
char scare_action_self[] = "you are running away";
#endif

/* Start the actor fleeing: take the direction away from the scarer (or
   a random one - 5, the no-move code, is rerolled), attach a kind-0xa9
   flee action carrying it (strength = fright amount, tag 0x414, handler
   0x8c), and report who runs when visible. */
int create_directional_fear_action(struct actor_record far *actor,
                                   struct source_effect far *source)
{
    register int direction;

    direction = apply_record_delta(shared_actor_state.focus_actor, actor);
    if (direction == 0) {
        do {
        } while ((direction = random_below(9)) == 5);
    }

    set_record_state(actor, 1);
    source = prepend_effect_record(actor, 0xa9, source->amount, direction,
                                 0x414, 0x8c);

    if (shared_actor_state.hero == actor) {
        write_message_line(scare_action_self);
    } else if (find_visible_actor(shared_actor_state.hero->row,
                             shared_actor_state.hero->column,
                             actor->row, actor->column) != 0) {
        strcpy(scare_action_message, scare_action_prefix);
        strcat(scare_action_message, describe_related_owner(actor));
        strcat(scare_action_message, scare_action_suffix);
        write_message_line(scare_action_message);
    }
    return 1;
}
