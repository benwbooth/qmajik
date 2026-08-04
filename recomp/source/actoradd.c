#include "gstate.h"
/* Square creature attachment and display update recovered from MAJIK.EXE. */

/*
 * Overlay of the equipment block and of an attached record: pointed
 * at a creature's slot block, next/previous are the wielded main- and
 * off-hand items; pointed at a floor item or field record, next walks
 * the chain, row/column are its square and effects its chain (+0x14).
 */
struct added_node {
    struct added_node far *next;        /* +0x00 chain link / main-hand slot */
    struct added_node far *previous;    /* +0x04 backward link / off-hand slot */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10 item flags */
    unsigned char kind;                 /* +0x12 kind within the class table */
    unsigned char object_class;         /* +0x13 which class table */
    void far *effects;                  /* +0x14 the record's effect chain */
};

/* Creature-record view of the arriving creature (recomp/NAMING.md). */
struct added_actor {
    struct added_actor far *next;       /* +0x00 chain link */
    struct added_actor far *previous;   /* +0x04 backward link */
    void far *effects;                  /* +0x08 the creature's effect chain */
    struct added_actor far *owner;      /* +0x0c the creature it serves; followers
                                           draw in the hero's colour */
    void far *quarry;                   /* +0x10 what it has fixed on */
    void far *stats;                    /* +0x14 the 28-byte stats block */
    void far *inventory;                /* +0x18 carried-item chain */
    struct added_node far *slots;       /* +0x1c equipment-slot pointers */
    void far *spare_pointer;            /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24 banked turn credit */
    unsigned char variant;              /* +0x26 variant template index */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d bit 0x10 = confused */
    unsigned char glyph;                /* +0x2e display code */
    unsigned char temperament;          /* +0x2f chase-ladder rank */
    unsigned char modes;                /* +0x30 bits 0x10/0x20 skip the floor triggers */
};

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
struct added_cell {
    unsigned int floor_list;            /* +0x00 floor-list table index */
    unsigned int creature;              /* +0x02 creature-list table index */
    unsigned int record_list;           /* +0x04 record-list table index */
    unsigned int terrain;               /* +0x06 the position's kind word */
};

typedef struct added_cell added_map_row[50];

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct added_display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1 marks the square changed */
};

typedef struct added_display_cell added_display_row[50];

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct added_shared_state {
    char before_output_glyph[0x60];     /* the game-state block head — unread here */
    unsigned char output_glyph;         /* +0x60 one-character string glyphs are drawn through */
    char before_map_showing[0x0b];      /* +0x61 not yet decoded */
    int map_showing;                    /* +0x6c zero until the dungeon view is on screen */
    char before_map_cells[0x9a];        /* +0x6e message strings, images — unread here */
    added_map_row far *map_cells;       /* +0x108 the grid pointer */
    char before_wipe_image[4];          /* +0x10c not yet decoded */
    long wipe_image;                    /* +0x110 saved square image handed to putimage */
    int view_top;                       /* +0x114 map corner the view shows */
    int view_left;                      /* +0x116 */
    char before_display_cells[0x23];    /* +0x118 clock, level, view state — unread here */
    added_display_row far *display_cells; /* +0x13b screen/terrain grid pointer */
    struct added_actor far *creatures;  /* +0x13f head of the creature list */
    struct added_actor far *hero;       /* +0x143 the hero pointer */
};

extern unsigned char nd001a;
extern int far display_mode;
extern int far display_value_09a1;
extern int far display_value_09ad;
#define added_shared \
    (*(struct added_shared_state far *)QMAJIK_GAME_DATA_BASE)
#ifdef QMAJIK_NATIVE_DATA_CELL
/* Floor 0x4_0ACA, creature 0x4_0ACE, record 0x4_0AD2 list tables. */
#define added_object_groups (*(struct added_node far * far * near *)((unsigned char near *)&nd002 + 10))
#define added_actor_groups (*(struct added_actor far * far * near *)((unsigned char near *)&nd002 + 14))
#define added_field_groups (*(struct added_node far * far * near *)((unsigned char near *)&nd002 + 18))
#else
struct added_node far * far *added_object_groups;
struct added_actor far * far *added_actor_groups;
struct added_node far * far *added_field_groups;
#endif

/* A square's pixel steps across/down (0x5_22CB / 0x5_22E3). */
#define added_step_across \
    (*(int far *)((unsigned char far *)&display_mode + 26U))
#define added_step_down \
    (*(int far *)((unsigned char far *)&display_mode + 50U))
#define added_current_color display_value_09ad
#define added_other_color display_value_09a1
/* Far pointer to the creature-table-full message in nd001a's data. */
#define added_group_error (*(char far * far *)(&nd001a + 42U))

extern int report_cell_group_failure(char far *message);
extern int visit_owner_actions(void far *actor, int kind);
extern int visit_chained_owner_actions(void far *node, int kind);
extern int find_visible_actor(int first_row, int first_column,
                              int second_row, int second_column);
extern int position_is_in_view(int row, int column);
extern void putimage();
extern void moveto();
extern int random_below(int upper);
extern void draw_game_text();
extern void visit_action_nodes(void far *effects, int kind,
                               struct added_actor far *actor);

static char occupied_actor_group_error[] = "pm1";

/* Stand a creature onto a square: take a free creature-table slot
   (1..64; "pm1" if the square already holds one), stamp the creature
   and its wielded items with the square and run their arrival actions
   (tag 0x3f0).  With the map up and the square visible, draw it — a
   confused hero (state 0x10) shows a random face (0x40 + d0x3a).
   Unless the creature treads softly or floats (modes 0x10/0x20), the
   square's floor items and field records then react to the arrival
   (tag 0x3f1, plus 0x45e for the hero). */
int add_actor_to_cell(int row, int column,
                      struct added_actor far *actor)
{
    struct added_node far *cursor;
    struct added_node far *field;
    register int value;

    added_shared.display_cells[row][column].flags |= 1;

    if (added_shared.map_cells[row][column].creature == 0) {
        value = 1;
        while (added_actor_groups[value] != 0 && value < 65)
            ++value;
        if (value < 65) {
            added_shared.map_cells[row][column].creature = value;
            added_actor_groups[value] = actor;
        } else {
            report_cell_group_failure(added_group_error);
        }
    } else {
        report_cell_group_failure(occupied_actor_group_error);
    }

    actor->column = (unsigned char)column;
    actor->row = (unsigned char)row;
    visit_owner_actions(actor, 0x3f0);

    if (actor->slots != 0) {
        if (actor->slots->next != 0) {
            actor->slots->next->row = (unsigned char)row;
            actor->slots->next->column = (unsigned char)column;
            visit_chained_owner_actions(actor->slots->next, 0x3f0);
        }
        if (actor->slots->previous != 0) {
            if (actor->slots->next != actor->slots->previous) {
                actor->slots->previous->row = (unsigned char)row;
                actor->slots->previous->column = (unsigned char)column;
                visit_chained_owner_actions(actor->slots->previous,
                                            0x3f0);
            }
        }
    }

    if (added_shared.map_showing != 0) {
        if (find_visible_actor(
                added_shared.hero->row,
                added_shared.hero->column,
                actor->row, actor->column) != 0 &&
            position_is_in_view(actor->row, actor->column) != 0) {
            if (actor->owner != 0 ||
                added_shared.hero == actor)
                value = added_current_color;
            else
                value = added_other_color;

            putimage(
                (actor->row - added_shared.view_top + 1) *
                    added_step_across,
                (actor->column - added_shared.view_left + 1) *
                    added_step_down,
                added_shared.wipe_image, 0);
            moveto(
                (actor->row - added_shared.view_top + 1) *
                    added_step_across,
                (actor->column - added_shared.view_left + 1) *
                    added_step_down);

            if ((added_shared.hero->state_flags & 0x10) != 0)
                added_shared.output_glyph =
                    (unsigned char)(random_below(0x3a) + 0x40);
            else
                added_shared.output_glyph = actor->glyph;
            draw_game_text(0, &added_shared.output_glyph);
            added_shared.display_cells[actor->row][actor->column].flags &= 0xfe;
            added_shared.display_cells[actor->row][actor->column].glyph =
                actor->glyph;
        }

        if ((actor->modes & 0x10) == 0 &&
            (actor->modes & 0x20) == 0) {
            cursor = added_object_groups[
                added_shared.map_cells[row][column].floor_list];
            while (cursor != 0) {
                if (added_shared.hero == actor)
                    visit_action_nodes(cursor->effects, 0x45e, actor);
                visit_action_nodes(cursor->effects, 0x3f1, actor);
                cursor = cursor->next;
            }

            field = added_field_groups[
                added_shared.map_cells[row][column].record_list];
            if (field != 0) {
                if (added_shared.hero == actor)
                    visit_action_nodes(field, 0x45e, actor);
                visit_action_nodes(field, 0x3f1, actor);
            }
        }
    }
    return 0;
}
