/* Screen/table initialization routines recovered from MAJIK.EXE. */

extern int copy_text(char far *destination, char far *source);

struct screen_entry {
    char text[60];
    long state;
};

struct screen_entry screen_entries[64];
int screen_table_state;
int screen_entry_count;
char message_13d9[] = "";

int clear_screen_entries(void)
{
    register int index;

    for (index = 0; index < screen_entry_count; ++index) {
        screen_entries[index].state = 0L;
        copy_text(screen_entries[index].text, message_13d9);
    }
    screen_table_state = 0;
    screen_entry_count = 0;
    return 0;
}

extern int far display_mode;
extern int far cell_width;
extern int far cell_height;
extern void far * far screen_image;
extern void select_screen_page(int page);
extern void finish_screen_page(void);
extern void draw_screen_image(int x, int y, void far *image, int operation);

int clear_screen_rows(int rows)
{
    register int row;
    register int column;

    if (display_mode == 2) {
        select_screen_page(4);
        finish_screen_page();
    } else {
        for (row = 1; row < rows + 1; ++row)
            for (column = 0; column < 24; ++column)
                draw_screen_image((column + 1) * cell_width,
                                  cell_height * row, screen_image, 0);
    }
    return 0;
}

extern void process_stage_one(void far *context);
extern void process_stage_two(void far *context);
extern void process_stage_three(void far *context);
extern void process_stage_four(void far *context);
extern void process_stage_five(void far *context);

int process_all_stages(void far *context)
{
    process_stage_one(context);
    process_stage_two(context);
    process_stage_three(context);
    process_stage_four(context);
    process_stage_five(context);
    return 0;
}
