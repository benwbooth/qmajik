/* Map-cell actor detachment and redraw recovered from MAJIK.EXE. */

struct actor_node {
    struct actor_node far *next;
    struct actor_node far *previous;
    char unused_08[5];
    unsigned char row;
    unsigned char column;
};

struct map_actor {
    char unused_00[28];
    struct actor_node far *attachments;
    char unused_20[11];
    unsigned char row;
    unsigned char column;
};

struct actor_cell {
    int object_group;
    int actor_group;
    char unused_04[4];
};

struct actor_row {
    struct actor_cell cells[50];
};

struct actor_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct actor_display_row {
    struct actor_display_cell cells[50];
};

extern struct actor_display_row far * far actor_display;
extern struct actor_row far * far actor_grid;
struct map_actor far * far *actor_groups;

extern int far actor_display_enabled;
extern struct map_actor far * far current_actor;
extern int far view_row;
extern int far view_column;
extern long far actor_viewport_size;
extern int far actor_cell_width;
extern int far actor_cell_height;
extern char far actor_glyph_text;

extern int finalize_actor_chain(struct map_actor far *actor, int flags);
extern int finalize_attachment_chain(struct actor_node far *node, int flags);
extern int actor_can_see_cell(struct map_actor far *actor,
                              int row, int column);
extern int actor_cell_is_visible(int row, int column);
extern int actor_cell_glyph(int row, int column);
extern int redraw_actor_cell(int x, int y, long viewport_size, int mode);
extern int position_actor_text(int x, int y);
extern int draw_actor_text(int color, char far *text);
extern int report_actor_detach_error(char far *message);

char actor_detach_error[1] = {0};

int detach_actor_from_cell(struct map_actor far *actor)
{
    struct map_actor far *head;
    unsigned int row;
    unsigned int column;
    register int glyph;

    row = actor->row;
    column = actor->column;
    actor_display[actor->row].cells[actor->column].flags |= 1;
    finalize_actor_chain(actor, 0x3ee);

    if (actor->attachments != 0) {
        if (actor->attachments->next != 0) {
            actor->attachments->next->row = (unsigned char)row;
            actor->attachments->next->column = (unsigned char)column;
            finalize_attachment_chain(actor->attachments->next, 0x3ee);
        }
        if (actor->attachments->previous != 0) {
            if (actor->attachments->next != actor->attachments->previous) {
                actor->attachments->previous->row = (unsigned char)row;
                actor->attachments->previous->column = (unsigned char)column;
                finalize_attachment_chain(actor->attachments->previous,
                                          0x3ee);
            }
        }
    }

    head = actor_groups[
        actor_grid[actor->row].cells[actor->column].actor_group];
    if (head == actor) {
        actor_groups[
            actor_grid[actor->row].cells[actor->column].actor_group] = 0;
        actor_grid[actor->row].cells[actor->column].actor_group = 0;
        actor->row = 0;
        actor->column = 0;

        if (actor_display_enabled != 0) {
            if (current_actor == actor) {
                actor->row = (unsigned char)row;
                actor->column = (unsigned char)column;
            }

            if (actor_can_see_cell(current_actor, row, column) != 0 &&
                actor_cell_is_visible(row, column) != 0) {
                glyph = actor_cell_glyph(row, column);
                actor_display[row].cells[column].glyph = glyph & 0xff;
                redraw_actor_cell(
                    (row - view_row + 1) * actor_cell_width,
                    (column - view_column + 1) * actor_cell_height,
                    actor_viewport_size, 0);
                position_actor_text(
                    (row - view_row + 1) * actor_cell_width,
                    (column - view_column + 1) * actor_cell_height);
                actor_glyph_text = glyph & 0xff;
                draw_actor_text(glyph >> 8, &actor_glyph_text);
                actor_display[row].cells[column].flags &= 0xfe;
            }

            if (current_actor == actor) {
                actor->row = 0;
                actor->column = 0;
            }
        }
    } else {
        report_actor_detach_error(actor_detach_error);
    }
    return 0;
}
