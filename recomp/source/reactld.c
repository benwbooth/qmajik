/* Reaction-message resource loading recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
extern int sprintf(char far *destination, char far *format, ...);
extern int strcat(char far *buffer, char far *fragment);
extern char far *getdrivername(void);
extern int text_different(char far *first, char far *second);
extern int open();
extern unsigned int filelength(int handle);
extern void far *farmalloc(long bytes);
extern int read();
/* The original call is ABI-compatible with BGI's five-word argument list. */
extern void putimage();
extern int close(int handle);
extern void farfree(void far *block);

char reaction_format[] = "%s.";
#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern char near splash_hercules[];
extern char near first_resource_name[];
extern char near third_resource_name[];
extern int near display_mode;
#define reaction_description splash_hercules
char reaction_first[] = "hrc";
#define reaction_second third_resource_name
#define reaction_third first_resource_name
char reaction_other[] = "cgb";
#define reaction_message_variant display_mode
#else
char reaction_description[] = "HERC";
char reaction_first[] = "hrc";
char reaction_second[] = "ega";
char reaction_third[] = "cga";
char reaction_other[] = "cgb";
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
        if (!text_different(getdrivername(), reaction_description))
            strcat(shared_message_buffer, reaction_first);
        else
            strcat(shared_message_buffer, reaction_second);
    } else if (reaction_message_variant == 2) {
        strcat(shared_message_buffer, reaction_third);
    } else {
        strcat(shared_message_buffer, reaction_other);
    }

    if ((handle = open(shared_message_buffer, 0x8004)) != -1) {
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
