#include <stdlib.h>
#include <string.h>

#include "gstate.h"

int clamp_panel_column(int panel_column);
int clamp_panel_row(int panel_row);
int clear_terrain_grid(void);
int direction_from_delta(int row_delta, int column_delta);
void far *find_item_by_variant(qmajik_item far *item, int variant);
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
int mark_terrain_grid(void);
unsigned int pointer_flag_mask(qmajik_event_record far *record);
int roll_dice_total(int base, int rolls, int sides);

static int random_values[8];
static int random_count;
static int random_index;

qmajik_host_int qmajik_host_rand(void)
{
    if (random_index < random_count)
        return random_values[random_index++];
    return 0;
}

qmajik_dos_int qmajik_host_abs(qmajik_dos_int value)
{
    return value < 0 ? -value : value;
}

int random_below(int upper)
{
    return qmajik_host_rand() % upper + 1;
}

static void set_random_values(int count)
{
    int index;

    random_count = count;
    random_index = 0;
    for (index = 0; index < count; ++index)
        random_values[index] = index;
}

qmajik_host_int main(void)
{
    qmajik_display_grid_row display[QMAJIK_MAP_ROWS];
    qmajik_effect_record first;
    qmajik_effect_record second;
    qmajik_item first_item;
    qmajik_item second_item;
    qmajik_event_record event;
    int row;
    int column;

    if (direction_from_delta(-8, 0) != QMAJIK_DIRECTION_WEST ||
        direction_from_delta(9, -2) != QMAJIK_DIRECTION_NORTHEAST ||
        direction_from_delta(0, 0) != 0)
        return 1;

    if (clamp_panel_row(-1) != 0 || clamp_panel_row(20) != 20 ||
        clamp_panel_row(35) != 34 || clamp_panel_column(-1) != 0 ||
        clamp_panel_column(50) != 50 || clamp_panel_column(77) != 76)
        return 2;

    set_random_values(3);
    if (roll_dice_total(4, 3, 6) != 10 || roll_dice_total(7, 9, 0) != 7)
        return 3;

    memset(&event, 0, sizeof(event));
    event.first_argument = &first;
    event.second_argument = &first_item;
    event.third_argument = &second;
    event.integer_argument = 1;
    if (pointer_flag_mask(&event) != 785)
        return 4;

    memset(&first, 0, sizeof(first));
    memset(&second, 0, sizeof(second));
    first.next = &second;
    first.kind = 10;
    first.tag = 1001;
    second.kind = 20;
    second.tag = 1002;
    if (find_record_by_kind(&first, 20) != &second ||
        find_record_by_tag(&first, 1001) != &first ||
        find_record_by_kind(&first, 30) != 0)
        return 5;

    memset(&first_item, 0, sizeof(first_item));
    memset(&second_item, 0, sizeof(second_item));
    first_item.next = &second_item;
    first_item.variant = 3;
    second_item.variant = 7;
    if (find_item_by_variant(&first_item, 7) != &second_item ||
        find_item_by_variant(&first_item, 8) != 0)
        return 6;

    memset(display, 0, sizeof(display));
    shared_game_state.screen_cells = display;
    for (row = 0; row < QMAJIK_MAP_ROWS; ++row)
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column)
            display[row].cells[column].glyph = 'x';
    clear_terrain_grid();
    if (display[50].cells[25].glyph != ' ' ||
        (display[50].cells[25].flags & QMAJIK_TERRAIN_CHANGED) == 0)
        return 7;
    display[50].cells[25].flags = 0;
    display[50].cells[25].glyph = 'z';
    mark_terrain_grid();
    if (display[50].cells[25].glyph != 'z' ||
        (display[50].cells[25].flags & QMAJIK_TERRAIN_CHANGED) == 0)
        return 8;
    return 0;
}
