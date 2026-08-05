#include "qapi.h"
#include "display.h"
/* Packed picture-record loading recovered from MAJIK.EXE. */

#ifdef QMAJIK_DISPLAY_TRANSLATION_UNIT
/* In the umbrella TU the table overlays the glyph layer table five
   bytes into the tile-set name buffer (gfxinit.c). */
#define picture_records \
    ((qmajik_packed_bitmap near (*)[3])(tile_set_name + 5))
#define continue_picture_loading video_class
#else
qmajik_packed_bitmap picture_records[70][3];
int continue_picture_loading;
char tile_set_name[] = "";
#endif

extern char far shared_message_buffer[];
#define picture_message_buffer shared_message_buffer
#ifndef __clang__
extern int sprintf(char far *buffer, char far *format, ...);
#endif
#ifndef __clang__
extern int strcat(char far *buffer, char far *fragment);
#endif
#ifndef __clang__
extern int open();
#endif
#ifndef __clang__
extern int read();
#endif
#ifndef __clang__
extern int close(int handle);
#endif
#ifndef __clang__
extern void far *farmalloc(long bytes);
#endif
#ifndef __clang__
extern int printf(char far *message, ...);
#endif
#ifndef __clang__
extern void settextstyle(int font, int direction, int size);
#endif
#ifndef __clang__
extern void outtextxy(int x, int y, char far *message);
#endif
#ifndef __clang__
extern unsigned int read_key_code(void);
#endif
#ifndef __clang__
extern void closegraph(void);
#endif
#ifndef __clang__
extern void restorecrtmode(void);
#endif
#ifndef __clang__
extern void exit(int status);
#endif

#ifdef QMAJIK_DISPLAY_TRANSLATION_UNIT
#define picture_name_format name_format
#else
static char picture_name_format[] = "%s";
#endif
static char picture_extension[] = "pic";
static char unavailable_suffix[] = " is unavailable";
static char picture_memory_error[] = "no memory - see p. 37 of Guide.";

/*
 * Load the "<tile set>pic" file into the glyph layer table: for each
 * of seventy glyph kinds (SHAPE_KINDS 0x46) read up to three planes,
 * each a size word, width, height, and packed bits.  Running out of
 * size words ends the load; on video class 0 (CGA mono) only the
 * first plane of each kind is read.
 */
int load_packed_pictures(void)
{
    int handle;
    int size;
    int width;
    int height;
    register int plane;
    register int kind;

    sprintf(picture_message_buffer, picture_name_format,
            tile_set_name);
    strcat(picture_message_buffer, picture_extension);
    /* Turbo C open flags: O_RDWR|O_CREAT|O_BINARY, S_IREAD|S_IWRITE. */
    handle = open(picture_message_buffer,
                  QMAJIK_OPEN_BINARY_READ_WRITE_CREATE,
                  QMAJIK_FILE_READ_WRITE_PERMISSIONS);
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

    for (kind = 0; kind < 70; kind++) {
        for (plane = 0; plane < 3; plane++) {
            if (read(handle, &size, 2) == 0)
                goto done;
            picture_records[kind][plane].byte_count = size;
            if (size != 0) {
                read(handle, &width, 2);
                picture_records[kind][plane].width = width;
                read(handle, &height, 2);
                picture_records[kind][plane].height = height;
                if ((picture_records[kind][plane].bits =
                         farmalloc((long)size)) == 0) {
                    printf(picture_memory_error);
                    exit(1);
                }
                read(handle,
                     picture_records[kind][plane].bits,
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
