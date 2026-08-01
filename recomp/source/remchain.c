/* Actor effect-chain removal and state repair recovered from MAJIK.EXE. */

struct removal_node {
    struct removal_node far *next;
    struct removal_node far *previous;
    int kind;
    char unused_0a[2];
    unsigned int flags;
    char unused_0e[4];
    unsigned int definition;
};

struct removal_actor {
    struct removal_actor far *next;
    char unused_04[4];
    struct removal_node far *effects;
    char unused_0c[0x1f];
    unsigned char row;
    unsigned char column;
    unsigned char status_flags;
    char unused_2e[2];
    unsigned char action_flags;
};

struct removal_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct removal_display_cell removal_display_row[50];

struct removal_shared_state {
    char unused_0000[0x13b];
    removal_display_row far *display;
    struct removal_actor far *actors;
    struct removal_actor far *focus_actor;
};

struct removal_definition {
    char unused_00[9];
    unsigned int flags;
    char unused_0b[0x0c];
    unsigned char actor_flag_mask;
    char unused_18[3];
    char far *description;
    char unused_1f[2];
};

struct removal_shared_state removal_shared;
extern struct removal_definition far removal_definitions[];
extern void start_removal_message(int channel, char near *buffer,
                                  char far *fragment);
extern void append_removal_message(int channel, char near *buffer,
                                   char far *fragment);
extern void show_removal_message(int channel, char near *buffer);
extern void rebuild_removal_display(void);
extern void release_removal_chain(struct removal_node far *node);
extern void refresh_removal_actor(struct removal_actor far *actor);

char removal_message_prefix[] = "you are no longer as ";
char removal_message_buffer[157];

int remove_actor_effect_chain(struct removal_actor far *actor,
                              struct removal_node far *node)
{
    struct removal_node far *original;
    struct removal_actor far *actor_cursor;

    if ((actor->status_flags & 0x80) != 0 ||
        node == 0 || node->flags == 0x80)
        return 1;

    original = node;
    while (node != 0) {
            if (actor == removal_shared.focus_actor && node->kind == 0x49) {
                if ((removal_definitions[node->definition].flags &
                     0x4000) != 0)
                    actor->status_flags &=
                        ~removal_definitions[node->definition]
                             .actor_flag_mask;
                if ((removal_definitions[node->definition].flags &
                     0x8000) != 0)
                    actor->action_flags &=
                        ~removal_definitions[node->definition]
                             .actor_flag_mask;
                if (removal_definitions[node->definition].description != 0) {
                    start_removal_message(6, removal_message_buffer,
                                          removal_message_prefix);
                    append_removal_message(
                        6, removal_message_buffer,
                        removal_definitions[node->definition].description);
                    show_removal_message(6, removal_message_buffer);
                    if ((removal_definitions[node->definition].flags &
                         0x200) != 0) {
                        actor_cursor = removal_shared.actors;
                        while (actor_cursor != 0) {
                            removal_shared.display[actor_cursor->row]
                                                  [actor_cursor->column]
                                                      .flags |= 1;
                            actor_cursor = actor_cursor->next;
                        }
                    }
                    if (actor == removal_shared.focus_actor &&
                        (removal_definitions[node->definition].flags &
                         0x400) != 0)
                        rebuild_removal_display();
                }
            }
        if ((node->flags & 1) == 0)
            break;
        node = node->next;
    }

    if (original->previous != 0)
        original->previous->next = node->next;
    if (node->next != 0)
        node->next->previous = original->previous;
    if (actor->effects == original)
        actor->effects = node->next;
    node->next = 0;
    original->previous = 0;
    release_removal_chain(original);
    if (actor == removal_shared.focus_actor)
        refresh_removal_actor(actor);
    return 0;
}
