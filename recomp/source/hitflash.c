#include "gstate.h"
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

extern int random_below();
extern int position_is_in_view();
extern int play_sound_effect();
extern int path_reaches_coordinate();
extern int putimage();
extern int moveto();
extern int map_cell_glyph();
extern int draw_game_text();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void destroy_impacted_source(struct impact_source far *source,
                                    struct impact_effect far *effect);
#endif

#define impact_shared \
    (*(struct impact_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char display_mode;
#define impact_cell_width \
    (*(unsigned int far *)(&display_mode + 26U))
#define impact_cell_height \
    (*(unsigned int far *)(&display_mode + 50U))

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
            position_is_in_view(source->row, source->column) != 0) {
            play_sound_effect(12);
            if (path_reaches_coordinate(impact_shared.focus_actor,
                                        source->row, source->column) != 0) {
                putimage(
                    (source->row - impact_shared.view_row + 1) *
                        impact_cell_width,
                    (source->column - impact_shared.view_column + 1) *
                        impact_cell_height,
                    impact_shared.cell_image, 0);
                moveto(
                    (source->row - impact_shared.view_row + 1) *
                        impact_cell_width,
                    (source->column - impact_shared.view_column + 1) *
                        impact_cell_height);
                character = map_cell_glyph(source->row,
                                                  source->column);
                impact_shared.display_character = (unsigned char)character;
                draw_game_text(
                    0, &impact_shared.display_character);
                for (delay = 0; delay <= 5000; delay++)
                    ;
                putimage(
                    (source->row - impact_shared.view_row + 1) *
                        impact_cell_width,
                    (source->column - impact_shared.view_column + 1) *
                        impact_cell_height,
                    impact_shared.cell_image, 0);
                moveto(
                    (source->row - impact_shared.view_row + 1) *
                        impact_cell_width,
                    (source->column - impact_shared.view_column + 1) *
                        impact_cell_height);
                draw_game_text(0, restored_character);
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
