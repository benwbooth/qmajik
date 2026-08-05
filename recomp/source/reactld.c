#include "qapi.h"
#include "qconst.h"
/* Reaction-message resource loading recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#ifndef __clang__
extern int sprintf(char far *destination, char far *format, ...);
#endif
#ifndef __clang__
extern int strcat(char far *buffer, char far *fragment);
#endif
#ifndef __clang__
extern char far *getdrivername(void);
#endif
#ifndef __clang__
extern int text_different(char far *left, char far *right);
#endif
#ifndef __clang__
extern int open();
#endif
#ifndef __clang__
extern unsigned int filelength(int handle);
#endif
#ifndef __clang__
extern void far *farmalloc(long bytes);
#endif
#ifndef __clang__
extern int read();
#endif
/* The original call is ABI-compatible with BGI's five-word argument list. */
#ifndef __clang__
extern void putimage();
#endif
#ifndef __clang__
extern int close(int handle);
#endif
#ifndef __clang__
extern void farfree(void far *block);
#endif

char reaction_format[] = "%s.";
#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern char near splash_hercules[];
extern char near cga_tile_set[];
extern char near ega_tile_set[];
extern int near video_class;
#define hercules_driver_name splash_hercules
char hercules_extension[] = "hrc";
#define reaction_second ega_tile_set
#define reaction_third cga_tile_set
char cga_mono_extension[] = "cgb";
#define reaction_message_variant video_class
#else
char hercules_driver_name[] = "HERC";
char hercules_extension[] = "hrc";
char reaction_second[] = "ega";
char reaction_third[] = "cga";
char cga_mono_extension[] = "cgb";
int reaction_message_variant;
#endif

/*
 * Load the full-screen picture "<name>.<ext>" for the current video
 * class ("hrc" or "ega" on class 1 by driver, "cga" on class 2,
 * "cgb" on class 0) and put it on screen.  Callers pass name, x, y,
 * colour, mode against this two-pointer prototype: the x and y words
 * arrive as the second "pointer" and travel unchanged into putimage,
 * which is declared without a prototype.
 */
int load_reaction_resource(void far *name, void far *position)
{
    void far *data;
    register int handle;
    register unsigned int size;

    sprintf(shared_message_buffer, reaction_format, name);
    if (reaction_message_variant == 1) {
        if (!text_different(getdrivername(), hercules_driver_name))
            strcat(shared_message_buffer, hercules_extension);
        else
            strcat(shared_message_buffer, reaction_second);
    } else if (reaction_message_variant == 2) {
        strcat(shared_message_buffer, reaction_third);
    } else {
        strcat(shared_message_buffer, cga_mono_extension);
    }

    if ((handle = open(
             shared_message_buffer, QMAJIK_OPEN_BINARY_READ_WRITE)) != -1) {
        size = filelength(handle);
        if ((data = farmalloc((unsigned long)size)) != 0) {
            read(handle, data, size);
            putimage(position, data, 0);
            close(handle);
            farfree(data);
        }
    }
    return 0;
}
