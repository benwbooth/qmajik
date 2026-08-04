/* Packed picture-record loading recovered from MAJIK.EXE. */

struct packed_picture {
    int size;
    int first_metric;
    int second_metric;
    void far *data;
};

#ifdef QMAJIK_C362_TRANSLATION_UNIT
#define picture_records \
    ((struct packed_picture near (*)[3])(graphics_resource_path + 5))
#define continue_picture_loading display_mode
#define picture_base_name graphics_resource_path
#else
struct packed_picture picture_records[70][3];
int continue_picture_loading;
char picture_base_name[] = "";
#endif

extern char far shared_message_buffer[];
#define picture_message_buffer shared_message_buffer
extern int sprintf(char far *buffer, char far *format, ...);
extern int strcat(char far *buffer, char far *fragment);
extern int open();
extern int read();
extern int close(int handle);
extern void far *farmalloc(long bytes);
extern int printf(char far *message, ...);
extern void settextstyle(int first, int second, int third);
extern void outtextxy(int first, int second, char far *message);
extern unsigned int read_key_code(void);
extern void closegraph(void);
extern void restorecrtmode(void);
extern void exit(int status);

#ifdef QMAJIK_C362_TRANSLATION_UNIT
#define picture_name_format resource_name_format
#else
static char picture_name_format[] = "%s";
#endif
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

    sprintf(picture_message_buffer, picture_name_format,
            picture_base_name);
    strcat(picture_message_buffer, picture_extension);
    handle = open(picture_message_buffer, 0x8104, 0x180);
    if (handle == -1) {
        settextstyle(0, 0, 0);
        strcat(picture_message_buffer,
               unavailable_suffix);
        outtextxy(1, 1, picture_message_buffer);
        read_key_code();
        closegraph();
        restorecrtmode();
        exit(0);
    }

    for (outer = 0; outer < 70; outer++) {
        for (inner = 0; inner < 3; inner++) {
            if (read(handle, &size, 2) == 0)
                goto done;
            picture_records[outer][inner].size = size;
            if (size != 0) {
                read(handle, &first_metric, 2);
                picture_records[outer][inner].first_metric = first_metric;
                read(handle, &second_metric, 2);
                picture_records[outer][inner].second_metric = second_metric;
                if ((picture_records[outer][inner].data =
                         farmalloc((long)size)) == 0) {
                    printf(picture_memory_error);
                    exit(1);
                }
                read(handle,
                     picture_records[outer][inner].data,
                     size);
            }
            if (continue_picture_loading == 0)
                break;
        }
    }

done:
    close(handle);
    return 0;
}
