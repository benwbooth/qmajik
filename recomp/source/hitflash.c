/* Impact damage and visible-cell flash recovered from MAJIK.EXE. */

struct impact_source {
    char unused_00[0x0a];
    unsigned char endurance;
    char unused_0b[2];
    unsigned char row;
    unsigned char column;
    char unused_0f;
    int kind;
};

struct impact_effect {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int strength;
};

struct impact_shared_state {
    char unused_0000[0x60];
    unsigned char display_character;
    char unused_0061[0xaf];
    void far *cell_image;
    unsigned int view_row;
    unsigned int view_column;
    char unused_0118[0x2b];
    void far *focus_actor;
};

extern int random_below(int upper);
extern int cell_is_visible(int row, int column);
extern void select_impact_mode(int mode);
extern int position_is_in_view(void far *actor,
                               int row,
                               int column);
extern void draw_impact_image(unsigned int x, unsigned int y,
                              void far *image, int mode);
extern void redraw_impact_cell(unsigned int x, unsigned int y);
extern int impact_cell_character(int row, int column);
extern void display_impact_character(int mode, char far *character);
extern void destroy_impacted_source(struct impact_source far *source,
                                    struct impact_effect far *effect);

extern struct impact_shared_state impact_shared;
extern unsigned int far impact_cell_width;
extern unsigned int far impact_cell_height;

static char restored_character[] = "~";

int apply_visible_impact(struct impact_source far *source,
                         struct impact_effect far *effect)
{
    register int delay;
    int damage;
    int character;

    if (source->kind != 0x80 && effect->kind != 0x80) {
        damage = effect->strength / 3 + 1;
        if (random_below(10) < 4 &&
            cell_is_visible(source->row, source->column) != 0) {
            select_impact_mode(12);
            if (position_is_in_view(impact_shared.focus_actor,
                                    source->row, source->column) != 0) {
                draw_impact_image(
                    (source->row - impact_shared.view_row + 1) *
                        impact_cell_width,
                    (source->column - impact_shared.view_column + 1) *
                        impact_cell_height,
                    impact_shared.cell_image, 0);
                redraw_impact_cell(
                    (source->row - impact_shared.view_row + 1) *
                        impact_cell_width,
                    (source->column - impact_shared.view_column + 1) *
                        impact_cell_height);
                character = impact_cell_character(source->row,
                                                  source->column);
                impact_shared.display_character = (unsigned char)character;
                display_impact_character(
                    0, &impact_shared.display_character);
                for (delay = 0; delay <= 5000; delay++)
                    ;
                draw_impact_image(
                    (source->row - impact_shared.view_row + 1) *
                        impact_cell_width,
                    (source->column - impact_shared.view_column + 1) *
                        impact_cell_height,
                    impact_shared.cell_image, 0);
                redraw_impact_cell(
                    (source->row - impact_shared.view_row + 1) *
                        impact_cell_width,
                    (source->column - impact_shared.view_column + 1) *
                        impact_cell_height);
                display_impact_character(0, restored_character);
                for (delay = 0; delay <= 10000; delay++)
                    ;
            }
        }
        if (random_below(10) < 4)
            source->endurance -= (unsigned char)damage;
        if (source->endurance > 0)
            goto still_active;
        destroy_impacted_source(source, effect);
    }
    return 1;

still_active:
    return 0;
}
