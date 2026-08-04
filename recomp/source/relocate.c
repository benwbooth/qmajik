#include "gstate.h"
/* Actor relocation and display repair recovered from MAJIK.EXE. */

#ifndef QMAJIK_RELOCATE_DECLARATIONS
#define QMAJIK_RELOCATE_DECLARATIONS

struct relocate_stats {
    char unused_00[0x14];
};

struct relocate_actor {
    struct relocate_actor far *next;
    struct relocate_actor far *previous;
    void far *records;
    char unused_0c[8];
    struct relocate_stats far *stats;
    char unused_18[0x13];
    unsigned char row;
    unsigned char column;
    char unused_2d;
    unsigned char glyph;
    char unused_2f;
    unsigned char flags;
};

struct relocate_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct relocate_cell relocate_row[50];

#define secondary_actor \
    (*(struct relocate_actor far * far *)(QMAJIK_GAME_DATA_BASE + 309U))
#define current_actor \
    (*(struct relocate_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define relocate_map \
    (*(relocate_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
#define display_glyph \
    (*(unsigned char far *)(QMAJIK_GAME_DATA_BASE + 96U))
#define viewport_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define viewport_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
#define viewport_dimensions (*(long far *)(QMAJIK_GAME_DATA_BASE + 272U))
#define cell_width \
    (*(int far *)((unsigned char far *)&display_mode + 26U))
#define cell_height \
    (*(int far *)((unsigned char far *)&display_mode + 50U))

extern void far *find_record_by_key_8(void far *records, int kind);
extern int read_key_code(void);
extern void pick_map_target(struct relocate_actor far *actor,
                            int far *row, int far *column);
extern int random_below(int upper);

struct relocated_feature {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct relocate_dirty_cell {
    unsigned char glyph;
    unsigned char flags;
};
typedef struct relocate_dirty_cell relocate_dirty_row[50];

#define relocate_grid2 \
    (*(relocate_dirty_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
extern void detach_object_chain(struct relocated_feature far *feature);
extern int place_map_object();

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int relocate_feature_distant(struct relocated_feature far *feature)
{
    int old_row;
    int old_column;
    register int row;
    register int column;

    old_row = feature->row;
    old_column = feature->column;
    play_sound_effect(0x0d);
    detach_object_chain(feature);
    relocate_grid2[old_row][old_column].flags |= 1;

    row = column = -1;
    while (abs(row - old_row) < 10 ||
           abs(column - old_column) < 10 ||
           position_in_bounds(row, column) == 0 ||
           cell_accepts_object(row, column) == 0) {
        row = random_below(0x62) + 1;
        column = random_below(0x30) + 1;
    }
    place_map_object(row, column, feature);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
static char relocate_target_prompt[] = "teleport to where? (hit any key)";
char relocate_missing_text[] = "sorry...";
char relocate_depart_text[] = "you teleport away";

int relocate_actor(struct relocate_actor far *actor)
{
    int new_row;
    int new_column;
    int old_glyph;
    int far *row_pointer;
    int far *column_pointer;
    register int old_row;
    register int old_column;

    if (secondary_actor == actor && current_actor == actor &&
        find_record_by_key_8(actor->records, 0x8a) != 0) {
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
            play_sound_effect(13);
            detach_actor_from_cell(actor);
            goto place_actor;
        }
    }

choose_random_position:
    old_row = actor->row;
    old_column = actor->column;
    play_sound_effect(13);
    detach_actor_from_cell(actor);

    if (current_actor == actor) {
        moveto((old_row - viewport_row + 1) * cell_width,
                             (old_column - viewport_column + 1) *
                                 cell_height);
        old_glyph = map_cell_glyph(old_row, old_column);
        if (position_is_in_view(old_row, old_column) != 0) {
            putimage(
                (old_row - viewport_row + 1) * cell_width,
                (old_column - viewport_column + 1) * cell_height,
                viewport_dimensions, 0);
            display_glyph = old_glyph;
            draw_game_text(0, (char far *)&display_glyph);
        }
        write_message_line(relocate_depart_text);
        relocate_map[old_row][old_column].glyph = old_glyph;
    }
    relocate_map[old_row][old_column].flags |= 1;

    do {
        new_row = random_below(0x61) + 1;
        new_column = random_below(0x2f) + 1;
    } while (abs(new_row - old_row) < 10 ||
             abs(new_column - old_column) < 10 ||
             position_in_bounds(new_row, new_column) == 0 ||
             cell_accepts_object(new_row, new_column) == 0);

place_actor:
    actor->flags &= 0xfb;
    place_cell_payload(new_row, new_column, actor);

    if (current_actor == actor) {
        if (record_is_in_view(current_actor) == 0)
            adjust_scrolling_view(current_actor->row, current_actor->column,
                                 0, 4, current_actor->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
#endif
