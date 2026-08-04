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

int load_reaction_resource(void far *actor, void far *context)
{
    void far *data;
    register int handle;
    register unsigned int size;

    sprintf(shared_message_buffer, reaction_format, actor);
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
            putimage(context, data, 0);
            close(handle);
            farfree(data);
        }
    }
    return 0;
}
