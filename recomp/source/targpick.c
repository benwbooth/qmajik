#include "gstate.h"
/* Interactive map-target cursor recovered from MAJIK.EXE. */

enum target_picker_layout {
    TARGET_PICKER_STATE_PREFIX_BYTES = 12,
    TARGET_PICKER_DIRECTION_TABLE_BYTES = 80,
    TARGET_PICKER_DRAW_STATE_BYTES = 175,
    TARGET_PICKER_POINTER_WORDS = 2,
    TARGET_PICKER_CLOCK_EVENT_BYTES = 35,
    TARGET_PICKER_DISPLAY_PREFIX_BYTES = 16,
    TARGET_PICKER_PACE_REMAP_BYTES = 2423,
    TARGET_PICKER_TEXT_METRIC_BYTES = 22,
    TARGET_PICKER_PROMPT_DATA_OFFSET = 136,
    TARGET_PICKER_CURSOR_DATA_OFFSET = 177
};

#define TARGET_PICKER_STEP_ACROSS_OFFSET 26U
#define TARGET_PICKER_STEP_DOWN_OFFSET 50U

enum target_picker_rule {
    TARGET_PICKER_VIEW_BORDER_CELLS = 1,
    TARGET_PICKER_COPY_IMAGE_MODE = 0,
    TARGET_PICKER_CURSOR_COLOUR = 0,
    TARGET_PICKER_KEY_READY_QUERY = 1,
    TARGET_PICKER_ACCEPTED = 1,
    TARGET_PICKER_CANCELLED = 0,
    TARGET_PICKER_REDRAW_MODE = 0
};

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
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];
                                         /* +0x20 allocator-cleared words */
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
    char game_state_head[TARGET_PICKER_STATE_PREFIX_BYTES];
                                        /* pen and glyph words before view size */
    int view_width;                     /* +0x0c squares the view spans (0x4_057C) */
    int view_height;                    /* +0x0e squares the view spans (0x4_057E) */
    char direction_tables[TARGET_PICKER_DIRECTION_TABLE_BYTES];
                                        /* +0x10 movement tables */
    unsigned char parked_glyph;         /* +0x60 one-char string glyphs print through */
    char draw_state[TARGET_PICKER_DRAW_STATE_BYTES];
                                        /* +0x61 messages and image pointers */
    int wipe_image_words[TARGET_PICKER_POINTER_WORDS];
                                        /* +0x110 saved square image */
    int view_row;                       /* +0x114 map row of the view corner (0x4_0684) */
    int view_column;                    /* +0x116 map column of the view corner (0x4_0686) */
    char clock_and_events[TARGET_PICKER_CLOCK_EVENT_BYTES];
                                        /* +0x118 clock through message line */
    unsigned char (far *display)[QMAJIK_TERRAIN_ROW_BYTES];  /* +0x13b glyph/attribute grid, 100 bytes a row */
};

/* Unreferenced recovered view of the display setup block (0x5_1940,
   catalog 12), showing where the cursor spin counts and glyph steps
   the macros below read actually live. */
struct display_setup_layout {
    char setup_head[TARGET_PICKER_DISPLAY_PREFIX_BYTES];
                                    /* driver path and panel metrics */
    unsigned int flash_spins;       /* +0x10 spins while the '+' cursor shows (option_flash_rate) */
    unsigned int dwell_spins;       /* +0x12 spins while the square's glyph shows (option_dwell_rate) */
    char pace_and_remap[TARGET_PICKER_PACE_REMAP_BYTES];
                                    /* +0x14 pace through view frame */
    unsigned int step_across;       /* +0x98b square's pixel step across (0x5_22CB) */
    char text_metrics[TARGET_PICKER_TEXT_METRIC_BYTES];
                                    /* +0x98d message and character metrics */
    unsigned int step_down;         /* +0x9a3 square's pixel step down (0x5_22E3) */
};

extern unsigned char video_class;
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
#define cursor_flash_delay option_flash_rate
#define cursor_glyph_delay option_dwell_rate
#define step_across \
    (*(unsigned int far *)(&video_class + TARGET_PICKER_STEP_ACROSS_OFFSET))
#define step_down \
    (*(unsigned int far *)(&video_class + TARGET_PICKER_STEP_DOWN_OFFSET))

#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define target_prompt \
    ((char near *)&item_command_data + TARGET_PICKER_PROMPT_DATA_OFFSET)
#define target_cursor_text \
    ((char near *)&item_command_data + TARGET_PICKER_CURSOR_DATA_OFFSET)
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
extern int clamp_map_row(int map_row);
extern int clamp_map_column(int map_column);
extern int clamp_panel_column(int panel_column);
extern int clamp_panel_row(int panel_row);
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
                (*row - view_row + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_across,
                (*column - view_column + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_down,
                *((long far *)&wipe_image_low),
                TARGET_PICKER_COPY_IMAGE_MODE);
            draw_game_text_at(
                TARGET_PICKER_CURSOR_COLOUR,
                (*row - view_row + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_across,
                (*column - view_column + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_down,
                target_cursor_text);

            for (delay = 0; delay < cursor_flash_delay; ++delay)
                ;

            putimage(
                (*row - view_row + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_across,
                (*column - view_column + TARGET_PICKER_VIEW_BORDER_CELLS) *
                    step_down,
                *((long far *)&wipe_image_low),
                TARGET_PICKER_COPY_IMAGE_MODE);

            if ((parked_glyph =
                    display_grid[*row][
                        *column * QMAJIK_TERRAIN_CELL_BYTES]) != ' ') {
                moveto(
                    (*row - view_row + TARGET_PICKER_VIEW_BORDER_CELLS) *
                        step_across,
                    (*column - view_column +
                     TARGET_PICKER_VIEW_BORDER_CELLS) * step_down);
                draw_game_text(TARGET_PICKER_CURSOR_COLOUR,
                               &parked_glyph);
            }

            for (delay = 0; delay < cursor_glyph_delay; ++delay)
                ;
        }

        if (bioskey(TARGET_PICKER_KEY_READY_QUERY) == 0)
            continue;

        key = read_key_code();
        saved_view_row = view_row;
        saved_view_column = view_column;

        switch (key) {
        case QMAJIK_KEY_ENTER:
        case QMAJIK_KEY_PERIOD:
        case QMAJIK_KEY_DELETE:
            return TARGET_PICKER_ACCEPTED;

        case QMAJIK_KEY_ESCAPE:
            *row = actor->row;
            *column = actor->column;
            return TARGET_PICKER_CANCELLED;

        case QMAJIK_KEY_HOME: /* row and column both back */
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

        case QMAJIK_KEY_END: /* row back, column on */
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

        case QMAJIK_KEY_PAGE_UP: /* row on, column back */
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

        case QMAJIK_KEY_PAGE_DOWN: /* row and column both on */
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

        case QMAJIK_KEY_LEFT: /* row back */
            if (*row > view_row) {
                --*row;
            } else {
                --*row;
                *row = clamp_map_row(*row);
                --view_row;
                view_row = clamp_panel_column(view_row);
            }
            break;

        case QMAJIK_KEY_RIGHT: /* row on */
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

        case QMAJIK_KEY_UP: /* column back */
            if (*column > view_column) {
                --*column;
            } else {
                --*column;
                *column = clamp_map_column(*column);
                --view_column;
                view_column = clamp_panel_row(view_column);
            }
            break;

        case QMAJIK_KEY_DOWN: /* column on */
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
            redraw_map_viewport(view_row, view_column,
                                TARGET_PICKER_REDRAW_MODE);

        /* Unreached: the switch already returned for these three; any
           other key just keeps the cursor alive. */
        if (key == QMAJIK_KEY_ENTER ||
            key == QMAJIK_KEY_ESCAPE ||
            key == QMAJIK_KEY_PERIOD)
            return TARGET_PICKER_CANCELLED;
    }
}
