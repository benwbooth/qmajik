#include "gstate.h"
/* Actor teleport and display repair recovered from MAJIK.EXE. */

/* Creature record view (catalog 3). */
struct teleport_actor {
    struct teleport_actor far *next;
    struct teleport_actor far *previous;
    void far *effects;              /* +0x08 */
    void far *owner;                /* +0x0c */
    void far *quarry;               /* +0x10 */
    void far *stats;                /* +0x14 */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                /* +0x1c */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 */
    char variant;                   /* +0x26 */
    char kind_index;                /* +0x27 */
    char level;                     /* +0x28 */
    char armour;                    /* +0x29 */
    char shield;                    /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
    unsigned char state_flags;      /* +0x2d */
    unsigned char glyph;            /* +0x2e handed to the view rescroll */
};

struct teleport_display_cell {
    unsigned char glyph;
    unsigned char flags;            /* bit 1 marks the square changed */
};

typedef struct teleport_display_cell teleport_display_row[50];

/* Game-state view (catalog 11). */
struct teleport_shared_state {
    char game_state_head[0x60];
    unsigned char output_glyph;         /* +0x60 one-char string glyphs print through */
    char draw_state[0xb3];              /* +0x61 messages, image pointers, grid, clock */
    int view_row;                       /* +0x114 map row of the view corner */
    int view_column;                    /* +0x116 map column of the view corner */
    char clock_and_events[0x1d];        /* +0x118 clock, level, shown corner, events */
    struct teleport_actor far *acting_creature;  /* +0x135 the caster; the mover
                                                    lands beside it */
    int message_line;                   /* +0x139 */
    teleport_display_row far *display;  /* +0x13b glyph/attribute grid */
    void far *creature_list;            /* +0x13f live-creature chain head */
    struct teleport_actor far *hero;    /* +0x143 the hero pointer */
};

/* Display setup block view: display_mode sits at 0x5_22B1; 0x971 back
   is the setup block at 0x5_1940 (catalog 12). */
struct teleport_screen_state {
    char setup_head[0x98b];
    unsigned int step_across;           /* +0x98b square's pixel step across (0x5_22CB) */
    char text_metrics[0x0c];            /* +0x98d message x, character width ... */
    int ring_colour;                    /* +0x999 (0x5_22D9); never read here */
    char more_colours[8];               /* +0x99b */
    unsigned int step_down;             /* +0x9a3 square's pixel step down (0x5_22E3) */
};

#define teleport_shared \
    (*(struct teleport_shared_state near *)QMAJIK_GAME_DATA_BASE)
extern unsigned char display_mode;
#define teleport_screen \
    (*(struct teleport_screen_state near *) \
         ((unsigned char near *)&display_mode - 2417U))
extern int play_sound_effect();
extern int detach_actor_from_cell();
extern void moveto(int x, int y);
extern int map_cell_glyph(int row, int column);
extern int draw_game_text();
extern int write_message_line();
extern int find_open_position();
extern int place_cell_payload();
extern int record_is_in_view(struct teleport_actor far *actor);
extern int adjust_scrolling_view();
extern int refresh_actor_view_edges();

static char teleport_message[] = "you teleport";

/* Teleport a creature to an open square beside the acting creature:
   erase and repaint its old square (with a message when the mover is
   the hero), reattach it at the found position, and rescroll the view
   when the hero moved out of it. The guard takes signed differences --
   the mover must sit at least two rows and two columns before the
   caster's square, exactly as compiled. */
int teleport_actor(struct teleport_actor far *actor)
{
    int display_code;
    int far *row_address;
    int far *column_address;
    int selected_row;
    int selected_column;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    if (teleport_shared.acting_creature->row - row < 2 ||
        teleport_shared.acting_creature->column - column < 2)
        return 0;

    play_sound_effect(13);
    detach_actor_from_cell(actor);
    if (teleport_shared.hero == actor) {
        moveto(
            (row - teleport_shared.view_row + 1) *
                teleport_screen.step_across,
            (column - teleport_shared.view_column + 1) *
                teleport_screen.step_down);
        display_code = map_cell_glyph(row, column);
        teleport_shared.output_glyph = display_code & 0xff;
        draw_game_text(0, &teleport_shared.output_glyph);
        write_message_line(teleport_message);
        teleport_shared.display[row][column].glyph =
            display_code & 0xff;
    }
    teleport_shared.display[row][column].flags |= 1;

    row_address = &selected_row;
    column_address = &selected_column;
    *row_address = teleport_shared.acting_creature->row;
    *column_address = teleport_shared.acting_creature->column;
    find_open_position(row_address, column_address);
    place_cell_payload(*row_address, *column_address, actor);

    if (teleport_shared.hero == actor) {
        if (record_is_in_view(teleport_shared.hero) == 0)
            adjust_scrolling_view(
                teleport_shared.hero->row,
                teleport_shared.hero->column,
                0, 4, teleport_shared.hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
