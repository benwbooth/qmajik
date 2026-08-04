#include "gstate.h"
/* Interactive map-target cursor recovered from MAJIK.EXE. */

/* Creature record (catalog 3): the picker seeds its cursor on the
   creature's square. */
struct target_actor {
    struct target_actor far *next;
    struct target_actor far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
    void far *owner;                /* +0x0c the creature it is tamed to */
    void far *quarry;               /* +0x10 */
    void far *stats;                /* +0x14 */
    void far *pack;                 /* +0x18 carried-inventory chain */
    void far *slots;                /* +0x1c equipment-slot pointers */
    void far *spare_pointer;        /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 action cost accumulator */
    unsigned char variant;          /* +0x26 */
    unsigned char kind_index;       /* +0x27 */
    unsigned char level;            /* +0x28 */
    unsigned char armour;           /* +0x29 */
    unsigned char shield;           /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
};

/* Game-state view (catalog 11). */
struct picker_shared_state {
    char game_state_head[0x0c];         /* pen and glyph words before the view size */
    int view_width;                     /* +0x0c squares the view spans (0x4_057C) */
    int view_height;                    /* +0x0e squares the view spans (0x4_057E) */
    char direction_tables[0x50];        /* +0x10 column steps, +0x24 row steps, +0x38 neighbour pairs */
    unsigned char parked_glyph;         /* +0x60 one-char string glyphs print through */
    char draw_state[0xaf];              /* +0x61 messages, image pointers, grid pointer ... */
    int wipe_image_words[2];            /* +0x110 saved square image, read as one far pointer */
    int view_row;                       /* +0x114 map row of the view corner (0x4_0684) */
    int view_column;                    /* +0x116 map column of the view corner (0x4_0686) */
    char clock_and_events[0x23];        /* +0x118 clock, level, events, message line */
    unsigned char (far *display)[100];  /* +0x13b glyph/attribute grid, 100 bytes a row */
};

/* Unreferenced recovered view of the display setup block (0x5_1940,
   catalog 12), showing where the cursor spin counts and glyph steps
   the macros below read actually live. */
struct display_setup_layout {
    char setup_head[0x10];          /* driver path; line limit +0x0c, panel gap +0x0e */
    unsigned int flash_spins;       /* +0x10 spins while the '+' cursor shows (option_flash_rate) */
    unsigned int dwell_spins;       /* +0x12 spins while the square's glyph shows (option_dwell_rate) */
    char pace_and_remap[0x977];     /* +0x14 machine pace, layer colours, glyph remap, view frame ... */
    unsigned int step_across;       /* +0x98b square's pixel step across (0x5_22CB) */
    char text_metrics[0x16];        /* +0x98d message x, colours, character sizes */
    unsigned int step_down;         /* +0x9a3 square's pixel step down (0x5_22E3) */
};

extern unsigned char display_mode;
extern unsigned int option_flash_rate;
extern int option_dwell_rate;
#define picker_shared (*(struct picker_shared_state far *)QMAJIK_GAME_DATA_BASE)

#define view_width          picker_shared.view_width
#define view_height         picker_shared.view_height
#define wipe_image_low      picker_shared.wipe_image_words[0]
#define wipe_image_high     picker_shared.wipe_image_words[1]
#define view_row            picker_shared.view_row
#define view_column         picker_shared.view_column
#define display_grid        picker_shared.display
#define parked_glyph        picker_shared.parked_glyph
#define first_cursor_delay  option_flash_rate
#define second_cursor_delay option_dwell_rate
#define step_across   (*(unsigned int far *)(&display_mode + 26U))
#define step_down     (*(unsigned int far *)(&display_mode + 50U))

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define target_prompt ((char near *)&nd007 + 136)
#define target_cursor_text ((char near *)&nd007 + 177)
#else
char target_prompt[] = "arrows to pick, Enter to select or <esc>";
char target_cursor_text[] = "+";
#endif

extern int write_message_line(char far *text);
extern int position_is_in_view(int row, int column);
extern void putimage(int across, int down,
                     long image, int operation);
extern void draw_game_text_at(int colour, int across, int down,
                              char far *text);
extern void moveto(int across, int down);
extern void draw_game_text(int colour, char far *text);
extern int bioskey(int query);
extern unsigned int read_key_code(void);
extern int clamp_map_row(int value);
extern int clamp_map_column(int value);
extern int clamp_panel_column(int value);
extern int clamp_panel_row(int value);
extern void redraw_map_viewport(int row_origin, int column_origin, int mode);

/* Flash a '+' cursor over the map and let the player steer it with the
   arrow and diagonal keys, scrolling the view when the cursor pushes
   its corner; the picked square comes back through the row/column out
   parameters. Enter, '.', or Del accepts (returns 1); ESC puts the
   cursor back on the creature's own square and refuses (returns 0).
   The map's row axis runs along the pixel step across, its column axis
   along the step down. */
int pick_map_target(struct target_actor far *actor,
                    int far *row, int far *column)
{
    int saved_view_row;
    int saved_view_column;
    register unsigned int delay;
    register int key;

    *row = actor->row;
    *column = actor->column;
    write_message_line(target_prompt);

    for (;;) {
        if (position_is_in_view(*row, *column) != 0) {
            /* Blank the square with the wipe image, show the '+'
               cursor for the flash spins, then blank again and show
               the square's own glyph for the dwell spins. The +1 skips
               the view border. */
            putimage(
                (*row - view_row + 1) * step_across,
                (*column - view_column + 1) * step_down,
                *((long far *)&wipe_image_low), 0);
            draw_game_text_at(
                0,
                (*row - view_row + 1) * step_across,
                (*column - view_column + 1) * step_down,
                target_cursor_text);

            for (delay = 0; delay < first_cursor_delay; ++delay)
                ;

            putimage(
                (*row - view_row + 1) * step_across,
                (*column - view_column + 1) * step_down,
                *((long far *)&wipe_image_low), 0);

            if ((parked_glyph =
                    display_grid[*row][*column * 2]) != ' ') {
                moveto(
                    (*row - view_row + 1) * step_across,
                    (*column - view_column + 1) * step_down);
                draw_game_text(0, &parked_glyph);
            }

            for (delay = 0; delay < second_cursor_delay; ++delay)
                ;
        }

        if (bioskey(1) == 0)
            continue;

        key = read_key_code();
        saved_view_row = view_row;
        saved_view_column = view_column;

        switch (key) {
        case 0x0d:      /* Enter */
        case 0x2e:      /* '.' */
        case 0x153:     /* Del */
            return 1;

        case 0x1b:      /* ESC: back to the creature's own square */
            *row = actor->row;
            *column = actor->column;
            return 0;

        case 0x147:     /* Home: row and column both back */
            if (*row > view_row) {
                --*row;
            } else {
                --*row;
                *row = *row < 0 ? 0 : *row;
                --view_row;
                view_row = clamp_map_row(view_row);
            }
            if (*column > view_column) {
                --*column;
            } else {
                --*column;
                *column = *column < 0 ? 0 : *column;
                --view_column;
                view_column =
                    clamp_map_column(view_column);
            }
            break;

        case 0x14f:     /* End: row back, column on */
            if (*row > view_row) {
                --*row;
            } else {
                --*row;
                *row = *row < 0 ? 0 : *row;
                --view_row;
                view_row = clamp_map_row(view_row);
            }
            if (*column < view_column + view_width - 1) {
                ++*column;
                *column = clamp_map_column(*column);
            } else {
                ++*column;
                *column = clamp_map_column(*column);
                ++view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;

        case 0x149:     /* PgUp: row on, column back */
            if (*row < view_row + view_height - 1) {
                ++*row;
                *row = clamp_map_row(*row);
            } else {
                ++*row;
                *row = clamp_map_row(*row);
                ++view_row;
                view_row = clamp_panel_column(view_row);
            }
            if (*column > view_column) {
                --*column;
            } else {
                --*column;
                *column = clamp_map_column(*column);
                --view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;

        case 0x151:     /* PgDn: row and column both on */
            if (*row < view_row + view_height - 1) {
                ++*row;
                *row = clamp_map_row(*row);
            } else {
                ++*row;
                *row = clamp_map_row(*row);
                ++view_row;
                view_row = clamp_panel_column(view_row);
            }
            if (*column < view_column + view_width - 1) {
                ++*column;
                *column = clamp_map_column(*column);
            } else {
                ++*column;
                *column = clamp_map_column(*column);
                ++view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;

        case 0x14b:     /* Left: row back */
            if (*row > view_row) {
                --*row;
            } else {
                --*row;
                *row = clamp_map_row(*row);
                --view_row;
                view_row = clamp_panel_column(view_row);
            }
            break;

        case 0x14d:     /* Right: row on */
            if (*row < view_row + view_height - 1) {
                ++*row;
                *row = clamp_map_row(*row);
            } else {
                ++*row;
                *row = clamp_map_row(*row);
                ++view_row;
                view_row = clamp_panel_column(view_row);
            }
            break;

        case 0x148:     /* Up: column back */
            if (*column > view_column) {
                --*column;
            } else {
                --*column;
                *column = clamp_map_column(*column);
                --view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;

        case 0x150:     /* Down: column on */
            if (*column < view_column + view_width - 1) {
                ++*column;
                *column = clamp_map_column(*column);
            } else {
                ++*column;
                *column = clamp_map_column(*column);
                ++view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;
        }

        if (view_row != saved_view_row ||
            view_column != saved_view_column)
            redraw_map_viewport(view_row, view_column, 0);

        /* Unreached: the switch already returned for these three; any
           other key just keeps the cursor alive. */
        if (key == 0x0d || key == 0x1b || key == 0x2e)
            return 0;
    }
}
