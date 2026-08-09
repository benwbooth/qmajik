#include "gstate.h"

int apply_record_delta(qmajik_actor *from, qmajik_actor *to);
int clear_node_marks(qmajik_actor *actor);
int blink_visible_target(qmajik_actor *actor);
int start_flying(qmajik_actor *actor);
int possibly_land(qmajik_actor *actor);

qmajik_game_state_record shared_game_state;

static int captured_row_delta;
static int captured_column_delta;
static int blink_character;
static int blink_row;
static int blink_column;
static int random_result = 20;
static int message_count;

int direction_from_delta(int row_delta, int column_delta)
{
    captured_row_delta = row_delta;
    captured_column_delta = column_delta;
    return 9;
}

int blink_map_position(unsigned char character, int row, int column)
{
    blink_character = character;
    blink_row = row;
    blink_column = column;
    return 0;
}

qmajik_actor *find_visible_actor(int start_row, int start_column,
                                 int end_row, int end_column)
{
    (void)start_row;
    (void)start_column;
    (void)end_row;
    (void)end_column;
    return shared_game_state.focus_actor;
}

int random_below(int upper)
{
    (void)upper;
    return random_result;
}

int write_message_line(char *text)
{
    (void)text;
    ++message_count;
    return 0;
}

qmajik_host_int main(void)
{
    qmajik_actor from = {0};
    qmajik_actor to = {0};
    qmajik_actor hero = {0};
    qmajik_actor target = {0};
    qmajik_item pack_first = {0};
    qmajik_item pack_second = {0};
    qmajik_item worn = {0};
    qmajik_equipment_slots equipment = {{0}};

    from.row = 10;
    from.column = 10;
    to.row = 13;
    to.column = 8;
    if (apply_record_delta(&from, &to) != 9 ||
        captured_row_delta != 3 || captured_column_delta != -2)
        return 1;

    pack_first.flags = QMAJIK_ITEM_SHOP_STOCK | QMAJIK_ITEM_IDENTIFIED;
    pack_second.flags = QMAJIK_ITEM_SHOP_STOCK | QMAJIK_ITEM_CURSED;
    worn.flags = QMAJIK_ITEM_SHOP_STOCK | QMAJIK_ITEM_BLESSED;
    pack_first.next = &pack_second;
    equipment.items[7] = &worn;
    from.inventory = &pack_first;
    from.equipment_slots = &equipment;
    clear_node_marks(&from);
    if (pack_first.flags != QMAJIK_ITEM_IDENTIFIED ||
        pack_second.flags != QMAJIK_ITEM_CURSED ||
        worn.flags != QMAJIK_ITEM_BLESSED)
        return 2;

    target.glyph = 'D';
    target.row = 7;
    target.column = 9;
    from.quarry = &target;
    blink_visible_target(&from);
    if (blink_character != 'D' || blink_row != 7 || blink_column != 9)
        return 3;
    target.state_flags = QMAJIK_CREATURE_GONE;
    blink_character = 0;
    blink_visible_target(&from);
    if (blink_character != 0)
        return 4;

    shared_game_state.hero = &hero;
    shared_game_state.focus_actor = &from;
    if (start_flying(&from) != 1 ||
        (from.modes & QMAJIK_CREATURE_FLYING) == 0 ||
        from.stored_moves != 1 || message_count != 1)
        return 5;
    if (start_flying(&from) != 0 || from.stored_moves != 1)
        return 6;
    if (possibly_land(&from) != 1 ||
        (from.modes & QMAJIK_CREATURE_FLYING) != 0 ||
        from.stored_moves != 2 || message_count != 2)
        return 7;
    random_result = 1;
    from.modes = QMAJIK_CREATURE_FLYING;
    if (possibly_land(&from) != 0 ||
        (from.modes & QMAJIK_CREATURE_FLYING) == 0)
        return 8;
    return 0;
}
