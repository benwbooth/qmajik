/* Unnamed ten-actor population pass recovered from MAJIK.EXE. */

extern int far current_level;
extern void far * far create_generated_actor(
    int category, int variant, int definition_index, int level,
    int equipment_index, int list_index);
extern int far place_map_object(int row, int column, void far *object);

int populate_ten_unnamed_actors(void)
{
    int index;
    void far *object;

    for (index = 0; index < 10; ++index) {
        object = create_generated_actor(9, 7, -1, current_level, -1, -1);
        if (object != 0)
            place_map_object(0, 0, object);
    }
    return 0;
}
