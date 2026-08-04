#include "gstate.h"
/* Three focus-actor glyph transitions recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x24];
    int accumulated_value;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    char unused_2d;
    unsigned char glyph;
};

struct display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct display_cell display_row[50];

struct shared_actor_state_record {
    char unused_0000[0x135];
    struct actor_record far *focus_actor;
    char unused_0139[2];
    display_row far *display_cells;
    char unused_013f[4];
    struct actor_record far *current_actor;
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

int change_focus_glyph_b(void)
{
    if (shared_actor_state.focus_actor->glyph == 0x62 || random_below(10) < 6)
        return 0;
    shared_actor_state.focus_actor->glyph = 0x62;
    if (position_is_in_view(shared_actor_state.focus_actor->row,
                            shared_actor_state.focus_actor->column) &&
        path_reaches_coordinate(shared_actor_state.current_actor,
                                shared_actor_state.focus_actor->row,
                                shared_actor_state.focus_actor->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_actor_state.focus_actor));
        strcat(message_buffer, focus_glyph_b_suffix);
        write_message_line(message_buffer);
    }
    shared_actor_state.display_cells[shared_actor_state.focus_actor->row]
        [shared_actor_state.focus_actor->column].flags |= 1;
    shared_actor_state.focus_actor->accumulated_value +=
        actor_minimum_value(shared_actor_state.focus_actor);
    return 1;
}

int change_focus_glyph_v(void)
{
    if (shared_actor_state.focus_actor->glyph == 0x56 || random_below(10) < 6)
        return 0;
    shared_actor_state.focus_actor->glyph = 0x56;
    if (position_is_in_view(shared_actor_state.focus_actor->row,
                            shared_actor_state.focus_actor->column) &&
        path_reaches_coordinate(shared_actor_state.current_actor,
                                shared_actor_state.focus_actor->row,
                                shared_actor_state.focus_actor->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_actor_state.focus_actor));
        strcat(message_buffer, focus_glyph_v_suffix);
        write_message_line(message_buffer);
    }
    shared_actor_state.display_cells[shared_actor_state.focus_actor->row]
        [shared_actor_state.focus_actor->column].flags |= 1;
    shared_actor_state.focus_actor->accumulated_value +=
        actor_minimum_value(shared_actor_state.focus_actor);
    return 1;
}

int change_focus_glyph_a(void)
{
    if (shared_actor_state.focus_actor->glyph == 0x61 || random_below(10) < 6)
        return 0;
    shared_actor_state.focus_actor->glyph = 0x61;
    if (position_is_in_view(shared_actor_state.focus_actor->row,
                            shared_actor_state.focus_actor->column) &&
        path_reaches_coordinate(shared_actor_state.current_actor,
                                shared_actor_state.focus_actor->row,
                                shared_actor_state.focus_actor->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_actor_state.focus_actor));
        strcat(message_buffer, focus_glyph_a_suffix);
        write_message_line(message_buffer);
    }
    shared_actor_state.display_cells[shared_actor_state.focus_actor->row]
        [shared_actor_state.focus_actor->column].flags |= 1;
    shared_actor_state.focus_actor->accumulated_value +=
        actor_minimum_value(shared_actor_state.focus_actor);
    return 1;
}
