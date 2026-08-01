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

extern struct shared_actor_state_record shared_actor_state;
extern char far message_buffer[];
extern int random_below(int limit);
extern int position_needs_immediate_draw(int row, int column);
extern int actor_observes_position(struct actor_record far *actor,
                                   int row, int column);
extern void start_actor_message(char far *buffer, char far *fragment);
extern void append_actor_message(char far *buffer, char far *fragment);
extern char far *actor_name(struct actor_record far *actor);
extern void display_message(char far *message);
extern int focus_actor_value(struct actor_record far *actor);

char focus_glyph_prefix[] = "the ";
char focus_glyph_b_suffix[] = " changes into b";
char focus_glyph_v_suffix[] = " changes into V";
char focus_glyph_a_suffix[] = " changes into a";

int change_focus_glyph_b(void)
{
    if (shared_actor_state.focus_actor->glyph == 0x62 || random_below(10) < 6)
        return 0;
    shared_actor_state.focus_actor->glyph = 0x62;
    if (position_needs_immediate_draw(shared_actor_state.focus_actor->row,
                                      shared_actor_state.focus_actor->column) &&
        actor_observes_position(shared_actor_state.current_actor,
                                shared_actor_state.focus_actor->row,
                                shared_actor_state.focus_actor->column)) {
        start_actor_message(message_buffer, focus_glyph_prefix);
        append_actor_message(message_buffer,
                             actor_name(shared_actor_state.focus_actor));
        append_actor_message(message_buffer, focus_glyph_b_suffix);
        display_message(message_buffer);
    }
    shared_actor_state.display_cells[shared_actor_state.focus_actor->row]
        [shared_actor_state.focus_actor->column].flags |= 1;
    shared_actor_state.focus_actor->accumulated_value +=
        focus_actor_value(shared_actor_state.focus_actor);
    return 1;
}

int change_focus_glyph_v(void)
{
    if (shared_actor_state.focus_actor->glyph == 0x56 || random_below(10) < 6)
        return 0;
    shared_actor_state.focus_actor->glyph = 0x56;
    if (position_needs_immediate_draw(shared_actor_state.focus_actor->row,
                                      shared_actor_state.focus_actor->column) &&
        actor_observes_position(shared_actor_state.current_actor,
                                shared_actor_state.focus_actor->row,
                                shared_actor_state.focus_actor->column)) {
        start_actor_message(message_buffer, focus_glyph_prefix);
        append_actor_message(message_buffer,
                             actor_name(shared_actor_state.focus_actor));
        append_actor_message(message_buffer, focus_glyph_v_suffix);
        display_message(message_buffer);
    }
    shared_actor_state.display_cells[shared_actor_state.focus_actor->row]
        [shared_actor_state.focus_actor->column].flags |= 1;
    shared_actor_state.focus_actor->accumulated_value +=
        focus_actor_value(shared_actor_state.focus_actor);
    return 1;
}

int change_focus_glyph_a(void)
{
    if (shared_actor_state.focus_actor->glyph == 0x61 || random_below(10) < 6)
        return 0;
    shared_actor_state.focus_actor->glyph = 0x61;
    if (position_needs_immediate_draw(shared_actor_state.focus_actor->row,
                                      shared_actor_state.focus_actor->column) &&
        actor_observes_position(shared_actor_state.current_actor,
                                shared_actor_state.focus_actor->row,
                                shared_actor_state.focus_actor->column)) {
        start_actor_message(message_buffer, focus_glyph_prefix);
        append_actor_message(message_buffer,
                             actor_name(shared_actor_state.focus_actor));
        append_actor_message(message_buffer, focus_glyph_a_suffix);
        display_message(message_buffer);
    }
    shared_actor_state.display_cells[shared_actor_state.focus_actor->row]
        [shared_actor_state.focus_actor->column].flags |= 1;
    shared_actor_state.focus_actor->accumulated_value +=
        focus_actor_value(shared_actor_state.focus_actor);
    return 1;
}
