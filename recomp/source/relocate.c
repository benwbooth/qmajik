#include "qapi.h"
#include "gstate.h"
/* Actor relocation and display repair recovered from MAJIK.EXE. */

#ifndef QMAJIK_RELOCATE_DECLARATIONS
#define QMAJIK_RELOCATE_DECLARATIONS

enum relocation_rule {
    RELOCATION_MINIMUM_AXIS_DISTANCE = 10,
    RELOCATION_FEATURE_ROW_ROLL_FACES = 98,
    RELOCATION_FEATURE_COLUMN_ROLL_FACES = 48,
    RELOCATION_ACTOR_ROW_ROLL_FACES = 97,
    RELOCATION_ACTOR_COLUMN_ROLL_FACES = 47,
    RELOCATION_COORDINATE_BASE = 1,
    RELOCATION_VIEW_ADJUSTMENT_MODE = 4
};

/* One drawn character cell: glyph plus its seen/changed flag byte. */
typedef struct qmajik_display_cell relocate_row[QMAJIK_MAP_COLUMNS];

/* Game-state block fields (catalog section 11), taken as macros because
   the two halves of this file want different record types over the same
   words: +0x135 the focus actor, +0x143 the hero, +0x13b the drawn
   character grid, +0x60 the one-character glyph string, +0x114/+0x116
   the view corner, +0x110 the saved square image. */
#define relocate_focus \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
#define relocate_hero \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define relocate_screen \
    (*(relocate_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define relocate_glyph_echo \
    (*(unsigned char far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GLYPH_ECHO_OFFSET))
#define relocate_view_top \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_VIEW_TOP_OFFSET))
#define relocate_view_left \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_VIEW_LEFT_OFFSET))
#define relocate_wipe_image \
    (*(long far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_VIEW_WIPE_IMAGE_OFFSET))
/* Display-constants words around the public video_class: square pixel
   width at +26 and height at +50. */
#define relocate_cell_width \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define relocate_cell_height \
    (*(int far *)((unsigned char far *)&video_class + 50U))

/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#ifndef __clang__
extern int read_key_code(void);
#endif
#ifndef __clang__
extern void pick_map_target(qmajik_actor far *actor,
                            int far *row, int far *column);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif

/* Partial view of the relocated feature record (item family); only the
   square it lies on is read. */
typedef qmajik_item relocated_feature;

/* Second view of the drawn character grid, kept separate because the
   original translation unit declared it twice. */
typedef struct qmajik_display_cell relocate_dirty_row[QMAJIK_MAP_COLUMNS];

#define relocate_feature_screen \
    (*(relocate_dirty_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#ifndef __clang__
extern void detach_object_chain(relocated_feature far *feature);
#endif
#ifndef __clang__
extern int place_on_map();
#endif

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Teleport a map feature to a random accepting square at least ten rows
   and columns away, marking its old square for redraw. */
int relocate_feature_distant(relocated_feature far *feature)
{
    int old_row;
    int old_column;
    register int row;
    register int column;

    old_row = feature->row;
    old_column = feature->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_object_chain(feature);
    relocate_feature_screen[old_row][old_column].flags |=
        QMAJIK_DISPLAY_CELL_CHANGED;

    row = column = -1;
    while (abs(row - old_row) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
           abs(column - old_column) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
           position_in_bounds(row, column) == 0 ||
           cell_accepts_object(row, column) == 0) {
        row = random_below(RELOCATION_FEATURE_ROW_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
        column = random_below(RELOCATION_FEATURE_COLUMN_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
    }
    place_on_map(row, column, feature);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
static char relocate_target_prompt[] = "teleport to where? (hit any key)";
char relocate_missing_text[] = "sorry...";
char relocate_depart_text[] = "you teleport away";

/* Teleport the actor.  A hero who both acts and carries a kind-0x8a
   effect (controlled teleport) may pick the square; otherwise - or when
   the pick is refused with "sorry..." - a random accepting square at
   least ten rows and columns away is used.  A teleporting hero's old
   square is repainted from the saved image and the view re-centered. */
int relocate_actor(qmajik_actor far *actor)
{
    int new_row;
    int new_column;
    int old_glyph;
    int far *row_pointer;
    int far *column_pointer;
    register int old_row;
    register int old_column;

    if (relocate_focus == actor && relocate_hero == actor &&
        find_record_by_kind(actor->effects, QMAJIK_EFFECT_GROUP_TELEPORT) != 0) {
        write_message_line(relocate_target_prompt);
        read_key_code();
        row_pointer = &new_row;
        column_pointer = &new_column;
        *row_pointer = actor->row;
        *column_pointer = actor->column;
        pick_map_target(actor, row_pointer, column_pointer);
        new_row = *row_pointer;
        new_column = *column_pointer;
        if (cell_accepts_object(new_row, new_column) == 0) {
            new_row = 0;
            new_column = 0;
            write_message_line(relocate_missing_text);
            goto choose_random_position;
        } else {
            play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
            detach_actor_from_cell(actor);
            goto place_actor;
        }
    }

choose_random_position:
    old_row = actor->row;
    old_column = actor->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_actor_from_cell(actor);

    if (relocate_hero == actor) {
        moveto((old_row - relocate_view_top + 1) * relocate_cell_width,
                             (old_column - relocate_view_left + 1) *
                                 relocate_cell_height);
        old_glyph = map_cell_glyph(old_row, old_column);
        if (position_is_in_view(old_row, old_column) != 0) {
            putimage(
                (old_row - relocate_view_top + 1) * relocate_cell_width,
                (old_column - relocate_view_left + 1) * relocate_cell_height,
                relocate_wipe_image, 0);
            relocate_glyph_echo = old_glyph;
            draw_game_text(0, (char far *)&relocate_glyph_echo);
        }
        write_message_line(relocate_depart_text);
        relocate_screen[old_row][old_column].glyph = old_glyph;
    }
    relocate_screen[old_row][old_column].flags |=
        QMAJIK_DISPLAY_CELL_CHANGED;

    do {
        new_row = random_below(RELOCATION_ACTOR_ROW_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
        new_column = random_below(RELOCATION_ACTOR_COLUMN_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
    } while (abs(new_row - old_row) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
             abs(new_column - old_column) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
             position_in_bounds(new_row, new_column) == 0 ||
             cell_accepts_object(new_row, new_column) == 0);

place_actor:
    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
    place_cell_payload(new_row, new_column, actor);

    if (relocate_hero == actor) {
        if (record_is_in_view(relocate_hero) == 0)
            adjust_scrolling_view(relocate_hero->row, relocate_hero->column,
                                 0, RELOCATION_VIEW_ADJUSTMENT_MODE,
                                 relocate_hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
#endif
