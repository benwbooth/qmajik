/* Four-direction map-feature placement recovered from MAJIK.EXE. */

struct direction_link {
    int next;
    int unused;
};

extern int random_below(int upper);
extern int place_map_feature(int row, int column, int direction,
                             int distance);
extern struct direction_link far direction_links[];
extern int far current_level;
extern void create_level_position_records(int level, int count,
                                          int row, int column);

int place_surrounding_map_features(int row, int column)
{
    int found;
    int distance;
    register int direction;
    register int index;

    found = 0;
    distance = random_below(5) + 5;
    while ((direction = random_below(9)) == 5)
        ;

    for (index = 0; index < 4; ++index) {
        if (place_map_feature(row, column, direction, distance) != 0)
            found = 1;
        direction = direction_links[direction_links[direction].next].next;
    }
    create_level_position_records(current_level + 2,
                                  current_level / 20 + 1,
                                  row, column);
    return found;
}
