#include "gstate.h"
/* Directional terrain-path selection recovered from MAJIK.EXE. */

/* Creature-record view (catalog 3); only the square is read here. */
struct dirpath_actor {
    struct dirpath_actor far *next;       /* +0x00 chain link */
    struct dirpath_actor far *previous;   /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 28-byte stats/kind block */
    void far *spare_pointer_a;            /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                      /* +0x1c sixteen equipment-slot pointers */
    void far *spare_pointer_b;            /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                     /* +0x24 action cost banked instead of acting */
    unsigned char variant;                /* +0x26 variant template it was made from */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
};

/* Eight-byte grid entry (catalog 9). */
struct dirpath_cell {
    unsigned object_group;                /* +0x00 indexes the floor/owner list table at 0x40ACA */
    unsigned actor_group;                 /* +0x02 indexes the creature list table at 0x40ACE */
    unsigned record_group;                /* +0x04 indexes the record list table at 0x40AD2 */
    int terrain;                          /* +0x06 the position's kind word (3/8 stop, 2 solid) */
};

typedef struct dirpath_cell dirpath_row[50];

/* Two candidate turn directions per direction; the corridor logic chains
   lookups through them.  Word pairs in DGROUP right after the step
   tables; only the first ten entries are one-per-direction — the array
   length just spans the block up to the grid pointer. */
struct dirpath_direction_node {
    int first;
    int second;
};

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct dirpath_shared_state {
    char game_state_head[0x10];           /* leading state words — unread here */
    int column_offsets[10];               /* +0x10 per-direction column steps */
    int row_offsets[10];                  /* +0x24 per-direction row steps */
    struct dirpath_direction_node direction_nodes[52]; /* +0x38 turn-direction pairs */
    dirpath_row far *map;                 /* +0x108 the grid pointer */
};

/* Floor/owner record view; the chain of what lies on a square hangs at
   +0x14 (catalog 1: record contents). */
struct dirpath_object {
    struct dirpath_object far *next;      /* +0x00 chain link */
    struct dirpath_object far *previous;  /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 record kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    unsigned int magnitude;               /* +0x12 */
    void far *records;                    /* +0x14 the list hanging beneath the record */
};

extern struct dirpath_shared_state dirpath_shared;
extern struct dirpath_object far * far *dirpath_object_groups;
extern void far * far *dirpath_actor_groups;
extern unsigned char actor_detach_error;
#define dirpath_shared \
    (*(struct dirpath_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define dirpath_object_groups \
    (*(struct dirpath_object far * far * near *)&actor_detach_error)
#define dirpath_actor_groups \
    (*(void far * far * near *)(&actor_detach_error + 4U))
extern void far *find_record_by_key_8();
#ifdef QMAJIK_PATH_TRANSLATION_UNIT
#define classify_direction_terrain count_adjacent_kind_two
#define direction_position_is_valid has_four_kind_transitions
#define direction_path_flag has_two_open_directions
#else
extern int classify_direction_terrain(int row, int column);
extern int direction_position_is_valid(int row, int column);
extern int direction_path_flag();
#endif

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
/* Numpad-direction opposites (10 - direction), at type bytes +6605. */
#define direction_roots ((int near *)(QMAJIK_TYPE_BYTES + 6605))
#else
int direction_roots[10];
#endif

/* Steer a directed walk standing at the actor's square and heading in
   `direction`.  Returns -1 to stop the walk: something lies on the
   current square whose chain has no kind-0x55 record, a creature holds
   the square ahead, or the corridor/terrain rules refuse the move.
   Returns a positive direction to continue in — possibly a turn found
   by chaining through the turn-direction nodes when a wall or doorway
   (terrain 3/8) is ahead.  The middle classify call on the square
   behind is made and its result discarded, as in the original. */
int select_terrain_direction(struct dirpath_actor far *actor,
                             register int direction)
{
    int terrain;
    int current_class;
    int forward_class;
    int path_flag;
    int second_direction;
    register int first_direction;

    if (dirpath_object_groups[
            dirpath_shared.map[actor->row][actor->column].object_group] != 0) {
        if (find_record_by_key_8(
                dirpath_object_groups[
                    dirpath_shared.map[actor->row][actor->column].object_group]
                    ->records,
                0x55) == 0)
            return -1;
    }

    if (dirpath_actor_groups[
            dirpath_shared.map[
                actor->row + dirpath_shared.row_offsets[direction]]
                [actor->column + dirpath_shared.column_offsets[direction]]
                .actor_group] != 0)
        return -1;

    terrain = dirpath_shared.map[
        actor->row + dirpath_shared.row_offsets[direction]]
        [actor->column + dirpath_shared.column_offsets[direction]].terrain;
    path_flag = direction_path_flag(actor->row, actor->column, direction);

    if (terrain == 3 || terrain == 8) {
        if (path_flag == 0)
            return -1;

        first_direction = dirpath_shared.direction_nodes[
            dirpath_shared.direction_nodes[direction_roots[direction]].first]
            .first;
        if (dirpath_shared.map[
                actor->row + dirpath_shared.row_offsets[first_direction]]
                [actor->column + dirpath_shared.column_offsets[first_direction]]
                .terrain != 2)
            first_direction = 0;

        if (first_direction == 0) {
            first_direction = dirpath_shared.direction_nodes[
                dirpath_shared.direction_nodes[
                    dirpath_shared.direction_nodes[direction_roots[direction]]
                        .first]
                    .first]
                .first;
            if (dirpath_shared.map[
                    actor->row + dirpath_shared.row_offsets[first_direction]]
                    [actor->column +
                     dirpath_shared.column_offsets[first_direction]]
                    .terrain != 2)
                first_direction = 0;
        }

        second_direction = dirpath_shared.direction_nodes[
            dirpath_shared.direction_nodes[direction_roots[direction]].second]
            .second;
        if (dirpath_shared.map[
                actor->row + dirpath_shared.row_offsets[second_direction]]
                [actor->column + dirpath_shared.column_offsets[second_direction]]
                .terrain == 2)
            goto second_direction_found;

        second_direction = dirpath_shared.direction_nodes[
            dirpath_shared.direction_nodes[
                dirpath_shared.direction_nodes[direction_roots[direction]].second]
                .second]
            .second;
        if (dirpath_shared.map[
                actor->row + dirpath_shared.row_offsets[second_direction]]
                [actor->column + dirpath_shared.column_offsets[second_direction]]
                .terrain != 2)
            goto second_direction_missing;

second_direction_found:
        if (first_direction != 0)
            return -1;
        return second_direction;

second_direction_missing:
        if (first_direction == 0)
            return -1;
        return first_direction;
    }

    current_class = classify_direction_terrain(actor->row, actor->column);
    classify_direction_terrain(
        actor->row - dirpath_shared.row_offsets[direction],
        actor->column - dirpath_shared.column_offsets[direction]);
    forward_class = classify_direction_terrain(
        actor->row + dirpath_shared.row_offsets[direction],
        actor->column + dirpath_shared.column_offsets[direction]);

    if (path_flag != 0) {
        if (current_class == 2)
            return direction;
        if (current_class == 3 && forward_class == 2)
            return direction;
        if (direction_position_is_valid(
                actor->row + dirpath_shared.row_offsets[direction],
                actor->column + dirpath_shared.column_offsets[direction]) == 0)
            return -1;
        if (current_class < forward_class)
            return -1;
    }
    if (path_flag != 0)
        return direction;
    if (direction_path_flag(
            actor->row + dirpath_shared.row_offsets[direction],
            actor->column + dirpath_shared.column_offsets[direction]) != 0)
        return -1;
    return direction;
}
