#include "gstate.h"
/* Three focus-actor glyph transitions recovered from MAJIK.EXE. */

/* Creature record view (catalog 3). */
struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    void far *effects;              /* +0x08 */
    void far *owner;                /* +0x0c */
    void far *quarry;               /* +0x10 */
    void far *stats;                /* +0x14 */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                /* +0x1c */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 action cost accumulator */
    char variant;                   /* +0x26 */
    char kind_index;                /* +0x27 */
    char level;                     /* +0x28 */
    char armour;                    /* +0x29 */
    char shield;                    /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
    char state_flags;               /* +0x2d */
    unsigned char glyph;            /* +0x2e display code */
};

struct display_cell {
    unsigned char glyph;
    unsigned char flags;            /* bit 1 marks the square changed */
};

typedef struct display_cell display_row[50];

/* Game-state view (catalog 11). */
struct shared_actor_state_record {
    char game_state_head[0x135];
    struct actor_record far *acting_creature;  /* +0x135 the transforming creature */
    int message_line;                          /* +0x139 */
    display_row far *display_cells;            /* +0x13b glyph/attribute grid */
    void far *creature_list;                   /* +0x13f live-creature chain head */
    struct actor_record far *hero;             /* +0x143 the hero pointer */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record near *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern int random_below(int limit);
extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate(struct actor_record far *actor,
                                   int row, int column);
extern int strcpy();
extern int strcat();
extern char far *describe_related_owner();
extern int write_message_line();
extern int actor_minimum_value();

char focus_glyph_prefix[] = "the ";
char focus_glyph_b_suffix[] = " turns into a bat!";
char focus_glyph_v_suffix[] = " regains his form!";
char focus_glyph_a_suffix[] = " turns into a wolf!";

/* Turn the acting creature's glyph to 'b' (a bat) -- 40% chance, never
   when it already is one -- announcing it when the hero can see the
   square; marks the square changed and charges one minimum action. */
int change_focus_glyph_b(void)
{
    if (shared_actor_state.acting_creature->glyph == 0x62 || random_below(10) < 6)
        return 0;
    shared_actor_state.acting_creature->glyph = 0x62;
    if (position_is_in_view(shared_actor_state.acting_creature->row,
                            shared_actor_state.acting_creature->column) &&
        path_reaches_coordinate(shared_actor_state.hero,
                                shared_actor_state.acting_creature->row,
                                shared_actor_state.acting_creature->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_actor_state.acting_creature));
        strcat(message_buffer, focus_glyph_b_suffix);
        write_message_line(message_buffer);
    }
    shared_actor_state.display_cells[shared_actor_state.acting_creature->row]
        [shared_actor_state.acting_creature->column].flags |= 1;
    shared_actor_state.acting_creature->stored_moves +=
        actor_minimum_value(shared_actor_state.acting_creature);
    return 1;
}

/* Turn the acting creature's glyph back to 'V' (the vampire regains
   his form) under the same odds, visibility message, and cost. */
int change_focus_glyph_v(void)
{
    if (shared_actor_state.acting_creature->glyph == 0x56 || random_below(10) < 6)
        return 0;
    shared_actor_state.acting_creature->glyph = 0x56;
    if (position_is_in_view(shared_actor_state.acting_creature->row,
                            shared_actor_state.acting_creature->column) &&
        path_reaches_coordinate(shared_actor_state.hero,
                                shared_actor_state.acting_creature->row,
                                shared_actor_state.acting_creature->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_actor_state.acting_creature));
        strcat(message_buffer, focus_glyph_v_suffix);
        write_message_line(message_buffer);
    }
    shared_actor_state.display_cells[shared_actor_state.acting_creature->row]
        [shared_actor_state.acting_creature->column].flags |= 1;
    shared_actor_state.acting_creature->stored_moves +=
        actor_minimum_value(shared_actor_state.acting_creature);
    return 1;
}

/* Turn the acting creature's glyph to 'a' (the message says wolf)
   under the same odds, visibility message, and cost. */
int change_focus_glyph_a(void)
{
    if (shared_actor_state.acting_creature->glyph == 0x61 || random_below(10) < 6)
        return 0;
    shared_actor_state.acting_creature->glyph = 0x61;
    if (position_is_in_view(shared_actor_state.acting_creature->row,
                            shared_actor_state.acting_creature->column) &&
        path_reaches_coordinate(shared_actor_state.hero,
                                shared_actor_state.acting_creature->row,
                                shared_actor_state.acting_creature->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_actor_state.acting_creature));
        strcat(message_buffer, focus_glyph_a_suffix);
        write_message_line(message_buffer);
    }
    shared_actor_state.display_cells[shared_actor_state.acting_creature->row]
        [shared_actor_state.acting_creature->column].flags |= 1;
    shared_actor_state.acting_creature->stored_moves +=
        actor_minimum_value(shared_actor_state.acting_creature);
    return 1;
}
