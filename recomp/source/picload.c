/* Packed picture-record loading recovered from MAJIK.EXE. */

struct packed_picture {
    int size;
    int first_metric;
    int second_metric;
    void far *data;
};

struct packed_picture picture_records[70][3];
int continue_picture_loading;
char picture_base_name[1];

extern char far picture_message_buffer[];
extern void format_picture_message(char far *buffer, char far *format, ...);
extern void append_picture_message(char far *buffer, char far *fragment);
extern int open_picture_file(char far *name, int flags, int mode);
extern int read_picture_file(int handle, void far *buffer, unsigned int count);
extern void close_picture_file(int handle);
extern void far *allocate_picture_memory(long bytes);
extern void report_picture_error(char far *message);
extern void reset_picture_display(int first, int second, int third);
extern void show_picture_failure(int first, int second, char far *message);
extern void prepare_picture_shutdown(void);
extern void restore_picture_screen(void);
extern void restore_picture_input(void);
extern void terminate_picture_program(int status);

static char picture_name_format[] = "%s";
static char picture_extension[] = "pic";
static char unavailable_suffix[] = " is unavailable";
static char picture_memory_error[] = "no memory - see p. 37 of Guide.";

int load_packed_pictures(void)
{
    int handle;
    int size;
    int first_metric;
    int second_metric;
    register int inner;
    register int outer;

    format_picture_message(picture_message_buffer, picture_name_format,
                           picture_base_name);
    append_picture_message(picture_message_buffer, picture_extension);
    handle = open_picture_file(picture_message_buffer, 0x8104, 0x180);
    if (handle == -1) {
        reset_picture_display(0, 0, 0);
        append_picture_message(picture_message_buffer,
                               unavailable_suffix);
        show_picture_failure(1, 1, picture_message_buffer);
        prepare_picture_shutdown();
        restore_picture_screen();
        restore_picture_input();
        terminate_picture_program(0);
    }

    for (outer = 0; outer < 70; outer++) {
        for (inner = 0; inner < 3; inner++) {
            if (read_picture_file(handle, &size, 2) == 0)
                goto done;
            picture_records[outer][inner].size = size;
            if (size != 0) {
                read_picture_file(handle, &first_metric, 2);
                picture_records[outer][inner].first_metric = first_metric;
                read_picture_file(handle, &second_metric, 2);
                picture_records[outer][inner].second_metric = second_metric;
                if ((picture_records[outer][inner].data =
                         allocate_picture_memory((long)size)) == 0) {
                    report_picture_error(picture_memory_error);
                    terminate_picture_program(1);
                }
                read_picture_file(handle,
                                  picture_records[outer][inner].data,
                                  size);
            }
            if (continue_picture_loading == 0)
                break;
        }
    }

done:
    close_picture_file(handle);
    return 0;
}
