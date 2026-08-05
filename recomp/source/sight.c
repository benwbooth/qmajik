#include "qapi.h"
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
extern unsigned char video_class;
#define hero \
    (*(qmajik_actor far * near *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define terrain_table \
    (*(unsigned char far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define view_top (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_left (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
#define step_across (*(int far *)(&video_class + 26U))
#define step_down (*(int far *)(&video_class + 50U))
#define wipe_image \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 272U))
#define parked_glyph (*(char far *)(QMAJIK_GAME_DATA_BASE + 96U))

#ifndef __clang__
extern int effective_seeing();
#endif
#ifndef __clang__
extern int noticing_roll(int row, int column);
#endif
#ifndef __clang__
extern unsigned int map_cell_glyph(int row, int column);
#endif
#ifndef __clang__
extern int position_is_in_view(int row, int column);
#endif
#ifndef __clang__
extern void putimage(int x, int y, void far *image, int operation);
#endif
#ifndef __clang__
extern int draw_game_text_at(int color, int x, int y, char far *text);
#endif
#ifndef __clang__
extern int cell_transmits_sight(int row, int column);
#endif

enum sight_ray_shape {
    SIGHT_RAY_DIAGONAL = 1,
    SIGHT_RAY_VERTICAL = 2,
    SIGHT_RAY_HORIZONTAL = 4,
    SIGHT_RAY_MOSTLY_VERTICAL = 8,
    SIGHT_RAY_MOSTLY_HORIZONTAL = 16
};

#define SQUARE (terrain_table + row * QMAJIK_TERRAIN_ROW_BYTES + \
                column * QMAJIK_TERRAIN_CELL_BYTES)

#ifndef __clang__
extern int __abs__(int operand);
#endif

#define WIPE_SQUARE()                                                       \
    putimage((row - view_top + 1) * step_across,                           \
             (column - view_left + 1) * step_down, wipe_image, 0)

#define KEEP_SQUARE_CURRENT()                                               \
    do {                                                                    \
        known = SQUARE[0];                                                  \
        if (noticed && known == ' ')                                         \
            SQUARE[1] |= QMAJIK_TERRAIN_CHANGED;                            \
        if (SQUARE[1] & QMAJIK_TERRAIN_CHANGED) {                           \
            if (noticed) {                                                   \
                glyph = map_cell_glyph(row, column);                        \
                if (position_is_in_view(row, column)) {                     \
                    if (glyph != ' ') {                                     \
                        parked_glyph = glyph;                               \
                        if (known != glyph) {                               \
                            WIPE_SQUARE();                                  \
                            draw_game_text_at(                              \
                                0, (row - view_top + 1) * step_across,       \
                                (column - view_left + 1) * step_down,        \
                                &parked_glyph);                              \
                            SQUARE[0] = glyph;                              \
                        }                                                   \
                        SQUARE[1] &= ~QMAJIK_TERRAIN_CHANGED;               \
                    } else {                                                \
                        WIPE_SQUARE();                                      \
                    }                                                       \
                } else {                                                    \
                    SQUARE[0] = glyph;                                      \
                    SQUARE[1] &= ~QMAJIK_TERRAIN_CHANGED;                   \
                }                                                           \
            } else {                                                        \
                if (position_is_in_view(row, column)) {                     \
                    if (known != QMAJIK_WALL_GLYPH)                         \
                        WIPE_SQUARE();                                      \
                    SQUARE[1] &= ~QMAJIK_TERRAIN_CHANGED;                   \
                }                                                           \
                if (known != QMAJIK_WALL_GLYPH)                             \
                    SQUARE[0] = ' ';                                        \
                noticed = 1;                                                 \
            }                                                               \
        }                                                                   \
        if (!noticed) {                                                      \
            known = SQUARE[0];                                              \
            if (known != ' ' && known != QMAJIK_WALL_GLYPH &&              \
                position_is_in_view(row, column)) {                         \
                SQUARE[0] = ' ';                                            \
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
    if (hero->state_flags & QMAJIK_CREATURE_SEES_THROUGH_WALLS)
        through_walls = 1;
    if (hero->modes & QMAJIK_CREATURE_CANNOT_SEE)
        blind = 1;
    notice_threshold = effective_seeing(hero);
    notice_threshold = QMAJIK_PERCENT_ROLL_FACES - notice_threshold;

    noticed = 0;
    if (noticing_roll(row, column) > notice_threshold && !blind)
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
        shape = SIGHT_RAY_DIAGONAL;
    if (down_abs > across_abs)
        shape = SIGHT_RAY_MOSTLY_VERTICAL;
    if (across_abs > down_abs)
        shape = SIGHT_RAY_MOSTLY_HORIZONTAL;
    if (across_abs == 0)
        shape = SIGHT_RAY_VERTICAL;
    if (down_abs == 0)
        shape = SIGHT_RAY_HORIZONTAL;
    across_abs = across;
    down_abs = down;

    while (across != 0 || down != 0) {
        switch (shape) {
        case SIGHT_RAY_DIAGONAL:
            row += step_row;
            column += step_column;
            break;
        case SIGHT_RAY_VERTICAL:
            column += step_column;
            break;
        case SIGHT_RAY_HORIZONTAL:
            row += step_row;
            break;
        case SIGHT_RAY_MOSTLY_VERTICAL:
            column += step_column;
            row = (cross - across_abs * column) / (down_abs * -1);
            break;
        case SIGHT_RAY_MOSTLY_HORIZONTAL:
            row += step_row;
            column = (down_abs * row + cross) / across_abs;
            break;
        }

        noticed = 0;
        if (noticing_roll(row, column) > notice_threshold && !blind)
            noticed = 1;
        KEEP_SQUARE_CURRENT();
        if (!through_walls && !cell_transmits_sight(row, column))
            break;
        across = ring_row - row;
        down = ring_column - column;
    }
    return 0;
}
