/* Top-level map-generation selector recovered from MAJIK.EXE. */

extern int random_below(int upper);
extern int select_random_map_code(void);
extern int initialize_map_grid(void);
extern int clear_all_cells(void);
extern int build_structured_map(void);
extern int create_random_map_paths(void);
extern int build_varied_map(void);
extern int prepare_level_map(int level);
extern int finish_level_map(int level, int mode);
extern int spawn_four_origin_records(int level);
extern unsigned char far map_code_byte;
extern int far map_code_word;
extern int far current_level;

int generate_level_map(void)
{
    if (random_below(20) < 3) {
        map_code_word = map_code_byte = 0xfa;
        initialize_map_grid();
        clear_all_cells();
        build_structured_map();
        goto finish_mode_one;
    }

    if (random_below(20) >= 3)
        goto finish_mode_zero;

    select_random_map_code();
    initialize_map_grid();
    create_random_map_paths();
    prepare_level_map(current_level);

finish_mode_one:
    finish_level_map(current_level, 1);
    goto map_ready;

finish_mode_zero:
    select_random_map_code();
    initialize_map_grid();
    build_varied_map();
    prepare_level_map(current_level);
    finish_level_map(current_level, 0);

map_ready:
    spawn_four_origin_records(current_level);
    return 0;
}
