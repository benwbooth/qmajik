/* Player map-targeting action recovered from MAJIK.EXE. */

struct target_actor {
    char unused_00[8];
    void far *related_records;
    char unused_0c[0x18];
    int accumulated_action;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    char unused_2d;
    unsigned char state;
};

struct target_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct target_display_cell target_display_row[50];

struct target_shared_state {
    char unused_0000[0x60];
    unsigned char single_glyph[1];
    char unused_0061[0xaf];
    long draw_extent;
    int view_row;
    int view_column;
    char unused_0118[0x23];
    target_display_row far *display;
    char unused_013f[4];
    struct target_actor far *focus_actor;
};

struct target_metrics {
    char unused_0000[0x98b];
    unsigned int row_scale;
    char unused_098d[0x16];
    unsigned int column_scale;
};

extern struct target_shared_state target_shared;
extern struct target_metrics target_metrics;
extern void far *find_target_record(void far *records, unsigned int kind);
extern void show_target_message(char far *message);
extern void choose_target_position(struct target_actor far *actor,
                                   int far *row, int far *column);
extern int target_position_is_allowed(int row, int column);
extern void set_target_mode(int mode);
extern void remove_target_actor(struct target_actor far *actor);
extern void update_target_map(void);
extern int target_cell_glyph(int row, int column);
extern int target_position_is_visible(int row, int column);
extern void clear_target_cell(unsigned int row_pixel,
                              unsigned int column_pixel);
extern void draw_target_cell(unsigned int row_pixel,
                             unsigned int column_pixel,
                             long extent, int mode);
extern void draw_target_glyph(int mode, char far *glyph);
extern void apply_target_position(int row, int column);
extern int target_actor_is_positioned(struct target_actor far *actor);
extern void apply_target_cell(int row, int column, int first,
                              int operation, int state);
extern void finish_target_actor(struct target_actor far *actor);
extern int target_actor_minimum_value(struct target_actor far *actor);

static char choose_target_message[] = "choose target";
static char invalid_target_message[] = "invalid target";

int execute_map_target(struct target_actor far *actor)
{
    int row;
    int column;
    int glyph;
    int far *row_address;
    int far *column_address;
    register int actor_row;
    register int actor_column;

    column = row = 0;
    if (find_target_record(target_shared.focus_actor->related_records,
                           0x8a) != 0) {
        show_target_message(choose_target_message);
        row_address = &row;
        column_address = &column;
        *row_address = target_shared.focus_actor->row;
        *column_address = target_shared.focus_actor->column;
        choose_target_position(target_shared.focus_actor,
                               row_address, column_address);
        row = *row_address;
        column = *column_address;
        if (target_position_is_allowed(row, column) == 0) {
            row = 0;
            column = 0;
            show_target_message(invalid_target_message);
        }
    }
    else {
        row = 0;
        column = 0;
    }

    set_target_mode(13);
    remove_target_actor(target_shared.focus_actor);
    actor_row = target_shared.focus_actor->row;
    actor_column = target_shared.focus_actor->column;
    update_target_map();
    glyph = target_cell_glyph(actor_row, actor_column);
    target_shared.display[actor_row][actor_column].glyph = glyph;
    target_shared.display[actor_row][actor_column].flags |= 1;
    if (target_position_is_visible(actor_row, actor_column) != 0) {
        clear_target_cell(
            (actor_row - target_shared.view_row + 1) *
                target_metrics.row_scale,
            (actor_column - target_shared.view_column + 1) *
                target_metrics.column_scale);
        draw_target_cell(
            (actor_row - target_shared.view_row + 1) *
                target_metrics.row_scale,
            (actor_column - target_shared.view_column + 1) *
                target_metrics.column_scale,
            target_shared.draw_extent, 0);
        target_shared.single_glyph[0] = glyph;
        draw_target_glyph(0, target_shared.single_glyph);
    }
    apply_target_position(row, column);
    if (target_actor_is_positioned(target_shared.focus_actor) == 0) {
        apply_target_cell(target_shared.focus_actor->row,
                          target_shared.focus_actor->column,
                          0, 4, target_shared.focus_actor->state);
    }
    finish_target_actor(target_shared.focus_actor);
    actor->accumulated_action += target_actor_minimum_value(actor);
    return 1;
}
