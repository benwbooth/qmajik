#include "gstate.h"
/* Tamed-follower pursuit and standoff-keeping recovered from MAJIK.EXE. */

extern int __abs__(int value);

/* Creature record view (catalog 3). */
struct chase_actor {
    struct chase_actor far *next;
    struct chase_actor far *previous;
    void far *effects;                  /* +0x08 the creature's effect chain */
    struct chase_actor far *owner;      /* +0x0c the creature it is tamed to */
    struct chase_actor far *quarry;     /* +0x10 what it has fixed on */
    void far *stats;                    /* +0x14 stats/kind block */
    void far *spare_pointer_a;          /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                    /* +0x1c */
    void far *spare_pointer_b;          /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d bit 1 = awake and hunting */
};

/* Stats-block view (catalog 4): six working stats, then the six base
   stats; the drains in levdrain.c show base index 3 is the mind stat. */
struct chase_definition {
    unsigned char stat_copies[6];       /* +0x00 working copies of the six stats */
    unsigned char base_strength;        /* +0x06 */
    unsigned char base_dexterity;       /* +0x07 */
    unsigned char base_constitution;    /* +0x08 */
    unsigned char base_intelligence;    /* +0x09 smart followers demand a target */
};

/* The kind-0x58 standing order (see tame.c): handler 0x94 attacks or
   follows, 0x95 walks to a square; its magnitude holds the standoff
   distance. */
struct chase_order {
    struct chase_order far *next;
    struct chase_order far *previous;
    int kind;                           /* +0x08 */
    int handler;                        /* +0x0a */
    int flags;                          /* +0x0c */
    int tag;                            /* +0x0e */
    int strength;                       /* +0x10 */
    int distance;                       /* +0x12 magnitude: the standoff distance */
};

/* Grid entry (catalog 9): word indexes into the list tables. */
struct chase_cell {
    int floor_list;                     /* +0x00 indexes the floor lists (0x4_0ACA) */
    int creature;                       /* +0x02 indexes the creature lists (0x4_0ACE) */
    int record_list;                    /* +0x04 indexes the record lists (0x4_0AD2) */
    int terrain;                        /* +0x06 the position's kind word */
};

struct chase_row {
    struct chase_cell cells[50];
};

extern int object_ai_turn();
#ifdef QMAJIK_FREE_ACTOR_TRANSLATION_UNIT
#define release_strayed_follower(actor, order)                              \
    release_bound_actor((struct actor_record far *)(actor),             \
                        (struct effect_record far *)(order))
#else
extern void release_strayed_follower(struct chase_actor far *actor,
                                  struct chase_order far *order);
#endif
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern char far *describe_related_owner(struct chase_actor far *actor);
extern int sprintf();
extern int refresh_actor_view_edges();
extern int direction_from_delta(int row_difference,
                                int column_difference);

#define current_actor \
    (*(struct chase_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define chase_grid \
    (*(struct chase_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
typedef struct chase_actor far *chase_actor_pointer;
typedef chase_actor_pointer far *chase_actor_table;
extern unsigned char floor_list_table;
#define chase_actor_groups \
    (*(chase_actor_table *)(&floor_list_table + 4U))
extern char far shared_message_buffer[];
#define chase_message shared_message_buffer

char chase_flinch_format[] = "the %s yells that he needs a target!";
char chase_missing_actor[] = "can't see 'em boss!";

/* One turn of a tamed follower: break the bond when it has strayed
   more than fifteen squares from its owner (release_strayed_follower is
   release_bound_actor in this translation unit); a hunting follower
   fights its quarry, asking the player for a new one when the quarry
   is gone and its base intelligence reaches ten; otherwise it steps to
   keep the order's standoff distance from its owner. Confusion (a
   kind-0x89 effect) can replace all of that with a random stumble. */
int tamed_follower_turn(struct chase_actor far *actor,
                        struct chase_order far *order)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    struct chase_actor far *selected;
    register int direction;

    row_pointer = &row;
    column_pointer = &column;
    row = column = 0;

    if (find_record_by_kind(actor->effects, 0x89) == 0 ||
        choose_random_action(actor, order) != 0) {
        if ((actor->row - actor->owner->row) *
                (actor->row - actor->owner->row) +
            (actor->column - actor->owner->column) *
                (actor->column - actor->owner->column) > 225) {
            release_strayed_follower(actor, order);
            goto default_action;
        }
        if ((actor->state_flags & 1) != 0) {
                if ((selected = actor->quarry) != 0) {
                    object_ai_turn(actor);
                    if ((selected->state_flags & 0x80) != 0)
                        actor->quarry = 0;
                    if (actor->quarry != 0)
                        goto finished;
                    if (find_visible_actor(
                            current_actor->row, current_actor->column,
                            actor->row, actor->column) == 0)
                        goto finished;
                    if (((struct chase_definition far *)actor->stats)
                            ->base_intelligence < 10)
                        goto finished;

                    sprintf(chase_message, chase_flinch_format,
                            describe_related_owner(actor));
                    write_message_line(chase_message);
                    refresh_actor_view_edges(current_actor);

                    if (pick_map_target(current_actor, row_pointer,
                                        column_pointer) != 0) {
                        selected = chase_actor_groups[
                            chase_grid[*row_pointer]
                                .cells[*column_pointer]
                                .creature];
                        if (selected == 0) {
                            write_message_line(chase_missing_actor);
                            goto finished;
                        }
                        if (selected != current_actor && selected != actor)
                            actor->quarry = selected;
                        else
                            actor->quarry = 0;
                    } else {
                        actor->quarry = 0;
                    }
                    goto finished;
                }

                if (__abs__(actor->owner->row - actor->row) > order->distance ||
                    __abs__(actor->owner->column - actor->column) >
                        order->distance) {
                    direction = direction_from_delta(
                        actor->owner->row - actor->row,
                        actor->owner->column - actor->column);
                } else {
                    if (__abs__(actor->owner->row - actor->row) >=
                            order->distance &&
                        __abs__(actor->owner->column - actor->column) >=
                            order->distance)
                        goto default_action;
                    direction = direction_from_delta(
                        actor->row - actor->owner->row,
                        actor->column - actor->owner->column);
                }
                try_actor_direction_fallbacks(actor, direction);
                goto finished;
        }
    }

default_action:
    update_actor_rest(actor);

finished:
    return 1;
}
