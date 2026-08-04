/* Four-record origin spawn helper recovered from MAJIK.EXE. */

extern void far *create_generated_actor();
extern int place_map_object();

int spawn_four_origin_records(int parameter)
{
    void far *record;
    register int value;

    value = parameter;
    record = create_generated_actor(9, 6, -1, value, -1, -1);
    place_map_object(0, 0, record);
    record = create_generated_actor(9, 6, -1, value, -1, -1);
    place_map_object(0, 0, record);
    record = create_generated_actor(9, 5, -1, value, -1, -1);
    place_map_object(0, 0, record);
    record = create_generated_actor(9, 5, -1, value, -1, -1);
    place_map_object(0, 0, record);
    return 0;
}
