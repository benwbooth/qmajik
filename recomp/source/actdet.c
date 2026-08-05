#include "qapi.h"
#include "gstate.h"
/* Square creature detachment and redraw recovered from MAJIK.EXE. */

/* Screen/terrain grid cell: glyph plus change/seen bits. */
extern int far video_class;
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define actor_display \
    (*(qmajik_display_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define actor_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#ifdef QMAJIK_NATIVE_DATA_CELL
/* The creature-list table at 0x4_0ACE (catalog 9). */
#define actor_groups (*(qmajik_actor far * far * near *)((unsigned char near *)&cell_list_data_base + 14))
#else
qmajik_actor far * far *actor_groups;
#endif

/* Zero until the dungeon view is on screen (DGROUP+0x6c). */
#define map_showing \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + 108U))
/* The hero pointer at DGROUP+0x143 (flat 0x4_06B3). */
#define hero \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The map corner the view shows (DGROUP+0x114/+0x116). */
#define view_top (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_left (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
/* The saved square image handed to putimage (DGROUP+0x110). */
#define wipe_image \
    (*(long far *)(QMAJIK_GAME_DATA_BASE + 272U))
/* A square's pixel steps across/down (0x5_22CB / 0x5_22E3). */
#define step_across \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define step_down \
    (*(int far *)((unsigned char far *)&video_class + 50U))
/* The one-character string glyphs are drawn through (DGROUP+0x60). */
#define glyph_text (*(char far *)(QMAJIK_GAME_DATA_BASE + 96U))
#define actor_hands(actor) \
    ((qmajik_equipped_hands far *)(actor)->equipment_slots)

#ifndef __clang__
extern int run_tag_holder(void far *actor, int flags);
#endif
#ifndef __clang__
extern int run_tag_items(void far *node, int flags);
#endif
#ifndef __clang__
extern int can_see_coordinate(qmajik_actor far *actor,
                                   int row, int column);
#endif
#ifndef __clang__
extern int position_is_in_view(int row, int column);
#endif
#ifndef __clang__
extern int map_cell_glyph(int row, int column);
#endif
#ifndef __clang__
extern void putimage();
#endif
#ifndef __clang__
extern void moveto();
#endif
#ifndef __clang__
extern void draw_game_text();
#endif
#ifndef __clang__
extern int report_cell_group_failure(char far *message);
#endif

/* "lmmx": the square's creature slot does not hold this creature. */
static char actor_detach_error_text[] = "lmmx";

/* Take a creature down from its square: mark the screen cell changed,
   run the leaving actions (tag 0x3ee) for it and its wielded items,
   free the square's creature-table slot ("lmmx" when the slot does
   not hold it) and zero the creature's square.  With the map up, a
   seen in-view square is redrawn with what lies beneath — the hero's
   own coordinates are put back for the path test, then cleared
   again. */
int detach_actor_from_cell(qmajik_actor far *actor)
{
    qmajik_actor far *head;
    unsigned int row;
    unsigned int column;
    register int glyph;

    row = actor->row;
    column = actor->column;
    actor_display[actor->row].cells[actor->column].flags |= 1;
    run_tag_holder(actor, QMAJIK_TAG_DEPARTURE);

    if (actor_hands(actor) != 0) {
        if (actor_hands(actor)->right_hand != 0) {
            actor_hands(actor)->right_hand->row = (unsigned char)row;
            actor_hands(actor)->right_hand->column = (unsigned char)column;
            run_tag_items(actor_hands(actor)->right_hand,
                          QMAJIK_TAG_DEPARTURE);
        }
        if (actor_hands(actor)->left_hand != 0) {
            if (actor_hands(actor)->right_hand !=
                actor_hands(actor)->left_hand) {
                actor_hands(actor)->left_hand->row = (unsigned char)row;
                actor_hands(actor)->left_hand->column = (unsigned char)column;
                run_tag_items(actor_hands(actor)->left_hand,
                                            QMAJIK_TAG_DEPARTURE);
            }
        }
    }

    head = actor_groups[
        actor_grid[actor->row].cells[actor->column].creature];
    if (head == actor) {
        actor_groups[
            actor_grid[actor->row].cells[actor->column].creature] = 0;
        actor_grid[actor->row].cells[actor->column].creature = 0;
        actor->row = 0;
        actor->column = 0;

        if (map_showing != 0) {
            if (hero == actor) {
                actor->row = (unsigned char)row;
                actor->column = (unsigned char)column;
            }

            if (can_see_coordinate(hero, row, column) != 0 &&
                position_is_in_view(row, column) != 0) {
                glyph = map_cell_glyph(row, column);
                actor_display[row].cells[column].glyph = glyph & QMAJIK_LOW_BYTE_MASK;
                putimage(
                    (row - view_top + 1) * step_across,
                    (column - view_left + 1) * step_down,
                    wipe_image, 0);
                moveto(
                    (row - view_top + 1) * step_across,
                    (column - view_left + 1) * step_down);
                glyph_text = glyph & QMAJIK_LOW_BYTE_MASK;
                draw_game_text(glyph >> 8, &glyph_text);
                actor_display[row].cells[column].flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
            }

            if (hero == actor) {
                actor->row = 0;
                actor->column = 0;
            }
        }
    } else {
        report_cell_group_failure(actor_detach_error_text);
    }
    return 0;
}

#undef actor_hands
