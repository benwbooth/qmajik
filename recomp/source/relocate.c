/* Actor relocation and display repair recovered from MAJIK.EXE. */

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

extern struct relocate_actor far * far secondary_actor;
extern struct relocate_actor far * far current_actor;
extern relocate_row far * far relocate_map;
extern unsigned char far display_glyph;
extern int far viewport_row;
extern int far viewport_column;
extern long far viewport_dimensions;
extern int far cell_width;
extern int far cell_height;

extern void far *find_relocate_record(void far *records, int kind);
extern void display_relocate_text(char far *message);
extern int read_relocate_key(void);
extern void choose_relocate_position(struct relocate_actor far *actor,
                                     int far *row, int far *column);
extern int relocate_position_is_open(int row, int column);
extern void select_relocate_display_mode(int mode);
extern void remove_relocate_actor(struct relocate_actor far *actor);
extern void move_relocate_cursor(int row, int column);
extern int relocate_cell_glyph(int row, int column);
extern int relocate_cell_is_visible(int row, int column);
extern void restore_relocate_screen(int left, int top, long dimensions,
                                    int mode);
extern void draw_relocate_glyph(int mode, char far *glyph);
extern int random_below(int upper);
extern int relocate_abs(int value);
extern int relocate_position_is_valid(int row, int column);
extern void add_relocate_actor(int row, int column,
                               struct relocate_actor far *actor);
extern int current_actor_has_cell(struct relocate_actor far *actor);
extern void adjust_relocate_view(int row, int column, int mode, int flags,
                                 unsigned char glyph);
extern void refresh_relocate_actor(struct relocate_actor far *actor);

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

extern relocate_dirty_row far *relocate_grid2;
extern void play_relocate_sound(int effect);
extern void detach_relocated_feature(struct relocated_feature far *feature);
extern void place_relocated_feature(int row, int column,
                                    struct relocated_feature far *feature);

int relocate_feature_distant(struct relocated_feature far *feature)
{
    int old_row;
    int old_column;
    register int row;
    register int column;

    old_row = feature->row;
    old_column = feature->column;
    play_relocate_sound(0x0d);
    detach_relocated_feature(feature);
    relocate_grid2[old_row][old_column].flags |= 1;

    row = column = -1;
    while (relocate_abs(row - old_row) < 10 ||
           relocate_abs(column - old_column) < 10 ||
           relocate_position_is_valid(row, column) == 0 ||
           relocate_position_is_open(row, column) == 0) {
        row = random_below(0x62) + 1;
        column = random_below(0x30) + 1;
    }
    place_relocated_feature(row, column, feature);
    return 0;
}

char relocate_blocked_text[1] = {0};
char relocate_missing_text[1] = {0};
char relocate_depart_text[1] = {0};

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
        find_relocate_record(actor->records, 0x8a) != 0) {
        display_relocate_text(relocate_blocked_text);
        read_relocate_key();
        row_pointer = &new_row;
        column_pointer = &new_column;
        *row_pointer = actor->row;
        *column_pointer = actor->column;
        choose_relocate_position(actor, row_pointer, column_pointer);
        new_row = *row_pointer;
        new_column = *column_pointer;
        if (relocate_position_is_open(new_row, new_column) == 0) {
            new_row = 0;
            new_column = 0;
            display_relocate_text(relocate_missing_text);
            goto choose_random_position;
        } else {
            select_relocate_display_mode(13);
            remove_relocate_actor(actor);
            goto place_actor;
        }
    }

choose_random_position:
    old_row = actor->row;
    old_column = actor->column;
    select_relocate_display_mode(13);
    remove_relocate_actor(actor);

    if (current_actor == actor) {
        move_relocate_cursor((old_row - viewport_row + 1) * cell_width,
                             (old_column - viewport_column + 1) *
                                 cell_height);
        old_glyph = relocate_cell_glyph(old_row, old_column);
        if (relocate_cell_is_visible(old_row, old_column) != 0) {
            restore_relocate_screen(
                (old_row - viewport_row + 1) * cell_width,
                (old_column - viewport_column + 1) * cell_height,
                viewport_dimensions, 0);
            display_glyph = old_glyph;
            draw_relocate_glyph(0, (char far *)&display_glyph);
        }
        display_relocate_text(relocate_depart_text);
        relocate_map[old_row][old_column].glyph = old_glyph;
    }
    relocate_map[old_row][old_column].flags |= 1;

    do {
        new_row = random_below(0x61) + 1;
        new_column = random_below(0x2f) + 1;
    } while (relocate_abs(new_row - old_row) < 10 ||
             relocate_abs(new_column - old_column) < 10 ||
             relocate_position_is_valid(new_row, new_column) == 0 ||
             relocate_position_is_open(new_row, new_column) == 0);

place_actor:
    actor->flags &= 0xfb;
    add_relocate_actor(new_row, new_column, actor);

    if (current_actor == actor) {
        if (current_actor_has_cell(current_actor) == 0)
            adjust_relocate_view(current_actor->row, current_actor->column,
                                 0, 4, current_actor->glyph);
        refresh_relocate_actor(actor);
    }
    return 1;
}
