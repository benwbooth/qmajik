#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x20357 (25F8:24D7).
 *
 * The function boundary, arguments, data offsets, calls, and control-flow
 * behavior are recovered from the executable.  This unit contains ordinary C
 * only and reproduces all 2,112 bytes after linker-selected fields are
 * accounted for.
 */

#include "majik.h"

/* Game-state slots (catalog 11): hero +0x143, screen grid +0x13b, view
   corner +0x114/+0x116, wipe image +0x110, parked glyph +0x60; the two
   pixel steps live in the display setup block (catalog 12). */
extern unsigned char display_mode;
#define hero \
    (*(struct creature far * near *)(QMAJIK_GAME_DATA_BASE + 323U))
#define terrain_table \
    (*(byte far * near *)(QMAJIK_GAME_DATA_BASE + 315U))
#define view_top (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_left (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
#define step_across (*(int far *)(&display_mode + 26U))
#define step_down (*(int far *)(&display_mode + 50U))
#define wipe_image \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 272U))
#define parked_glyph (*(char far *)(QMAJIK_GAME_DATA_BASE + 96U))

extern int evaluate_record_target();
extern int calculate_cell_value(int row, int column);
extern unsigned int map_cell_glyph(int row, int column);
extern int position_is_in_view(int row, int column);
extern void putimage(int x, int y, void far *image, int operation);
extern int draw_game_text_at(int color, int x, int y, char far *text);
extern int cell_transmits_sight(int row, int column);

#define BLANK_CHAR 0x20
#define WALL_CHAR  0xdb
#define CHANGED_BIT 0x01
#define SEES_THROUGH_WALLS 0x08
#define CANNOT_SEE 0x80

#define DIAGONAL         0x01
#define VERTICAL         0x02
#define HORIZONTAL       0x04
#define MOSTLY_VERTICAL  0x08
#define MOSTLY_HORIZONTAL 0x10

#define TERRAIN_ROW_BYTES 100
#define SQUARE_BYTES 2

#define SQUARE (terrain_table + row * TERRAIN_ROW_BYTES + \
                column * SQUARE_BYTES)

extern int __abs__(int value);

#define WIPE_SQUARE()                                                       \
    putimage((row - view_top + 1) * step_across,                           \
             (column - view_left + 1) * step_down, wipe_image, 0)

#define KEEP_SQUARE_CURRENT()                                               \
    do {                                                                    \
        known = SQUARE[0];                                                  \
        if (noticed && known == BLANK_CHAR)                                  \
            SQUARE[1] |= CHANGED_BIT;                                       \
        if (SQUARE[1] & CHANGED_BIT) {                                      \
            if (noticed) {                                                   \
                glyph = map_cell_glyph(row, column);                        \
                if (position_is_in_view(row, column)) {                     \
                    if (glyph != BLANK_CHAR) {                              \
                        parked_glyph = glyph;                               \
                        if (known != glyph) {                               \
                            WIPE_SQUARE();                                  \
                            draw_game_text_at(                              \
                                0, (row - view_top + 1) * step_across,       \
                                (column - view_left + 1) * step_down,        \
                                &parked_glyph);                              \
                            SQUARE[0] = glyph;                              \
                        }                                                   \
                        SQUARE[1] &= ~CHANGED_BIT;                          \
                    } else {                                                \
                        WIPE_SQUARE();                                      \
                    }                                                       \
                } else {                                                    \
                    SQUARE[0] = glyph;                                      \
                    SQUARE[1] &= ~CHANGED_BIT;                              \
                }                                                           \
            } else {                                                        \
                if (position_is_in_view(row, column)) {                     \
                    if (known != WALL_CHAR)                                 \
                        WIPE_SQUARE();                                      \
                    SQUARE[1] &= ~CHANGED_BIT;                              \
                }                                                           \
                if (known != WALL_CHAR)                                     \
                    SQUARE[0] = BLANK_CHAR;                                 \
                noticed = 1;                                                 \
            }                                                               \
        }                                                                   \
        if (!noticed) {                                                      \
            known = SQUARE[0];                                              \
            if (known != BLANK_CHAR && known != WALL_CHAR &&                \
                position_is_in_view(row, column)) {                         \
                SQUARE[0] = BLANK_CHAR;                                     \
                WIPE_SQUARE();                                              \
            }                                                               \
        }                                                                   \
    } while (0)

/* Keep the screen grid current along one sight ray from the given
   square out to the ring square: each square is redrawn, wiped, or
   remembered as its visibility changes (noticed squares show their map
   glyph; squares back in the open are blanked).  A square is noticed
   when its noticing roll beats 100 minus the hero's stealth score; a
   blind hero (flag 0x80) notices nothing.  The ray stops at a square
   that blocks sight unless the hero sees through walls. */
int keep_sight_line_current(int row, int column,
                            int ring_row, int ring_column)
{
    int across;
    int down;
    int across_abs;
    int down_abs;
    int step_row;
    int step_column;
    int known;
    int cross;
    int shape;
    int noticed;
    int glyph;
    int blind;
    int through_walls;
    int notice_threshold;

    through_walls = blind = 0;
    if (hero->flags & SEES_THROUGH_WALLS)
        through_walls = 1;
    if (hero->other_flags & CANNOT_SEE)
        blind = 1;
    notice_threshold = evaluate_record_target(hero);
    notice_threshold = 100 - notice_threshold;

    noticed = 0;
    if (calculate_cell_value(row, column) > notice_threshold && !blind)
        noticed = 1;
    KEEP_SQUARE_CURRENT();

    across = ring_row - row;
    down = ring_column - column;
    across_abs = __abs__(across);
    down_abs = __abs__(down);
    step_row = across > 0 ? 1 : -1;
    step_column = down > 0 ? 1 : -1;
    cross = down * row * -1 + across * column;
    if (across_abs == down_abs)
        shape = DIAGONAL;
    if (down_abs > across_abs)
        shape = MOSTLY_VERTICAL;
    if (across_abs > down_abs)
        shape = MOSTLY_HORIZONTAL;
    if (across_abs == 0)
        shape = VERTICAL;
    if (down_abs == 0)
        shape = HORIZONTAL;
    across_abs = across;
    down_abs = down;

    while (across != 0 || down != 0) {
        switch (shape) {
        case DIAGONAL:
            row += step_row;
            column += step_column;
            break;
        case VERTICAL:
            column += step_column;
            break;
        case HORIZONTAL:
            row += step_row;
            break;
        case MOSTLY_VERTICAL:
            column += step_column;
            row = (cross - across_abs * column) / (down_abs * -1);
            break;
        case MOSTLY_HORIZONTAL:
            row += step_row;
            column = (down_abs * row + cross) / across_abs;
            break;
        }

        noticed = 0;
        if (calculate_cell_value(row, column) > notice_threshold && !blind)
            noticed = 1;
        KEEP_SQUARE_CURRENT();
        if (!through_walls && !cell_transmits_sight(row, column))
            break;
        across = ring_row - row;
        down = ring_column - column;
    }
    return 0;
}
