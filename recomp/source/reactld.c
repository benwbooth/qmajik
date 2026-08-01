/* Reaction-message resource loading recovered from MAJIK.EXE. */

extern char far message_buffer[];
extern void format_message(char far *destination, char far *format, ...);
extern void append_actor_message(char far *buffer, char far *fragment);
extern char far *describe_reaction(void);
extern int reaction_is_alternate(char far *first, char far *second);
extern int open_message_resource(char far *name, unsigned int mode);
extern unsigned int message_resource_size(int handle);
extern void far *allocate_block(unsigned long bytes);
extern void read_message_resource(int handle, void far *buffer,
                                  unsigned int bytes);
extern void consume_message_resource(void far *context, void far *buffer,
                                     int mode);
extern void close_message_resource(int handle);
extern void release_block(void far *block);

char reaction_format[] = "the %s flinches away from the %s";
char reaction_description[] = "reaction";
char reaction_first[] = " first";
char reaction_second[] = " second";
char reaction_third[] = " third";
char reaction_other[] = " other";
int reaction_message_variant;

int load_reaction_resource(void far *actor, void far *context)
{
    void far *data;
    register int handle;
    register unsigned int size;

    format_message(message_buffer, reaction_format, actor);
    if (reaction_message_variant == 1) {
        if (!reaction_is_alternate(describe_reaction(),
                                   reaction_description))
            append_actor_message(message_buffer, reaction_first);
        else
            append_actor_message(message_buffer, reaction_second);
    } else if (reaction_message_variant == 2) {
        append_actor_message(message_buffer, reaction_third);
    } else {
        append_actor_message(message_buffer, reaction_other);
    }

    if ((handle = open_message_resource(message_buffer, 0x8004)) != -1) {
        size = message_resource_size(handle);
        if ((data = allocate_block(size)) != 0) {
            read_message_resource(handle, data, size);
            consume_message_resource(context, data, 0);
            close_message_resource(handle);
            release_block(data);
        }
    }
    return 0;
}
