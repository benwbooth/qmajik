#include "gstate.h"
/* Grid-line actor movement and collision dispatch recovered from MAJIK.EXE. */

/* Creature record; the same view peeks at floor occupants, whose item
   appearance byte gates the collision path. */
struct line_actor {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 item level word (floor-occupant view) */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b descriptor appearance; 50 and up collides */
    char before_row[31];                  /* +0x0c creature middle (pointers, stats, level) — unread here */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d 0x80 = no longer there */
    unsigned char glyph;                  /* +0x2e display code */
    unsigned char temperament;            /* +0x2f chase-ladder rank */
    unsigned char modes;                  /* +0x30 second flags byte; 0x40 requests the cell scan */
};

/* The movement effect record; the next record packs the destination. */
struct line_record {
    struct line_record far *next;         /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int kind;                             /* +0x08 effect kind; 11 = paced flight */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude; the follower packs row<<8|column */
};

/* Grid entry (8 bytes per map square). */
struct line_cell {
    int object_group;                     /* +0x00 floor-list table index */
    int actor_group;                      /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

struct line_row {
    struct line_cell cells[50];
};

extern unsigned char actor_detach_error;
#define line_hero \
    (*(struct line_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define line_map \
    (*(struct line_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define line_object_groups \
    (*(unsigned long far * far *)&actor_detach_error)
#define line_actor_groups \
    (*(unsigned long far * far *)(&actor_detach_error + 4U))

#ifndef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
extern void finish_special_line_actor(struct line_actor far *actor);
#endif
extern int __abs__(int value);

/* Walk a creature along the Bresenham-style line to the destination
   packed in the record after this one (row<<8|column), one square at a
   time.  A square that refuses the mover ends the flight: a creature
   there gets resolve_actor_collision, a floor occupant with appearance
   50+ gets apply_position_damage.  Kind-11 records pace the walk to
   amount/10 steps.  Afterwards the mover is re-seated, the record
   removed, the view rescrolled for the hero, and mode 0x40 hands off
   to the cell scan. */
int move_actor_along_line(struct line_actor far *actor,
                          struct line_record far *record)
{
    int remaining;
    unsigned long cell_actor;
    unsigned long cell_object;
    struct line_record far *target;
    int target_row;
    int target_column;
    int saved_row;
    int saved_column;
    int row_difference;
    int column_difference;
    int absolute_row;
    int absolute_column;
    int row_step;
    int column_step;
    int line_constant;
    int direction_mode;
    int original_row;
    int original_column;
    register int row;
    register int column;

    row = actor->row;
    original_row = saved_row = row;
    column = actor->column;
    original_column = saved_column = column;

    if (record->kind == 11) {
        if (record->amount == 0)
            return 0;
        remaining = record->amount / 10;
    }

    if (find_visible_actor(
            line_hero->row, line_hero->column,
            actor->row, actor->column) != 0)
        play_sound_effect(10);

    target = record->next;
    target_row = target->amount >> 8;
    target_column = target->amount & 0xff;
    row_difference = target_row - row;
    column_difference = target_column - column;
    absolute_row = __abs__(row_difference);
    absolute_column = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    line_constant = column_difference * row * -1 +
                    row_difference * column;

    if (absolute_row == absolute_column)
        direction_mode = 1;
    if (absolute_column > absolute_row)
        direction_mode = 8;
    if (absolute_row > absolute_column)
        direction_mode = 16;
    if (absolute_row == 0)
        direction_mode = 2;
    if (absolute_column == 0)
        direction_mode = 4;

    absolute_row = row_difference;
    absolute_column = column_difference;

    while (row_difference != 0 || column_difference != 0) {
        switch (direction_mode) {
    case 1:
        row += row_step;
    case 2:
        column += column_step;
        break;
    case 4:
        row += row_step;
        break;
    case 8:
        column += column_step;
        row = (line_constant - absolute_row * column) /
              (absolute_column * -1);
        break;
    case 16:
        row += row_step;
        column = (absolute_column * row + line_constant) /
                 absolute_row;
        break;
        }

        if (cell_accepts_object(row, column) == 0) {
            if (original_row != saved_row ||
                original_column != saved_column) {
                detach_actor_from_cell(actor);
                add_actor_to_cell(saved_row, saved_column, actor);
            }

            if ((cell_actor = line_actor_groups[
                     line_map[row].cells[column].actor_group]) != 0) {
                resolve_actor_collision(actor, cell_actor);
                goto collision_complete;
            }

            if ((cell_object = line_object_groups[
                     line_map[row].cells[column].object_group]) != 0 &&
                ((struct line_actor far *)cell_object)->appearance >= 50) {
                apply_position_damage(actor, cell_object);
collision_complete:
                if ((actor->state_flags & 0x80) != 0)
                    return 0;
            }

            remove_actor_effect_chain(actor, record);
            return 0;
        }

        saved_row = row;
        saved_column = column;
        if ((actor->state_flags & 0x80) != 0)
            return 0;
        if (remaining-- <= 0)
            break;
        row_difference = target_row - row;
        column_difference = target_column - column;
    }

    if (original_row != row || original_column != column) {
        detach_actor_from_cell(actor);
        add_actor_to_cell(row, column, actor);
    }
    remove_actor_effect_chain(actor, record);

    if (line_hero == actor) {
        if (record_is_in_view(actor) == 0)
            adjust_scrolling_view(actor->row, actor->column, 0, 4,
                                  actor->glyph);
        refresh_actor_view_edges(actor);
    }
    if ((actor->modes & 0x40) != 0)
        finish_special_line_actor(actor);
    return 0;
}


#undef line_actor_groups
#undef line_object_groups
#undef line_map
#undef line_hero
