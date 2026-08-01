/* Actor tracking/status propagation recovered from MAJIK.EXE. */

struct tracking_node {
    struct tracking_node far *next;
    char unused_04[0x0c];
    unsigned int flags;
};

struct tracking_actor {
    struct tracking_actor far *next;
    struct tracking_actor far *previous;
    void far *records;
    char unused_0c[0x0c];
    struct tracking_node far *direct_nodes;
    struct tracking_node far * far *node_groups;
    char unused_20[4];
    int accumulated;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    char unused_2d[3];
    unsigned char flags;
};

struct tracking_active_actor {
    struct tracking_active_actor far *next;
    char unused_04[0x0c];
    struct tracking_actor far *owner;
    char unused_14[0x12];
    unsigned char kind;
    unsigned char category;
    char unused_28[8];
    unsigned char flags;
};

extern struct tracking_actor far * far current_actor;
extern struct tracking_active_actor far * far active_actor_head;
extern int calculate_tracking_value(struct tracking_actor far *actor);
extern long tracking_distance(int first_row, int first_column,
                              int second_row, int second_column);
extern void far *find_tracking_record(void far *records, int kind);
extern void create_tracking_record(struct tracking_actor far *actor, int kind,
                                   int first, int second, int third,
                                   int fourth);
extern void display_tracking_message(char far *message);
extern void copy_tracking_text(char far *destination, char far *source);
extern void append_tracking_text(char far *destination, char far *source);
extern char far *describe_tracking_actor(struct tracking_actor far *actor);
extern void apply_tracking_record(struct tracking_actor far *actor,
                                  void far *record);
extern void create_tracking_link(struct tracking_active_actor far *actor,
                                 int enabled);
extern void repair_tracking_actor(struct tracking_actor far *actor);
extern int __abs__(int value);
extern char far tracking_message_buffer[];

char tracking_created_message[1] = {0};
char tracking_subject_prefix[1] = {0};
char tracking_subject_suffix[1] = {0};
char tracking_visible_message[1] = {0};
char tracking_lost_message[1] = {0};

int update_actor_tracking(struct tracking_actor far *actor)
{
    struct tracking_node far *node;
    struct tracking_node far * far *group;
    void far *record;
    struct tracking_active_actor far *cursor;
    register int found;
    register int index;

    actor->accumulated += calculate_tracking_value(actor);

    if (tracking_distance(actor->row, actor->column,
                          current_actor->row, current_actor->column) != 0 &&
        __abs__(actor->row - current_actor->row) < 5 &&
        __abs__(actor->column - current_actor->column) < 5) {
        current_actor->flags |= 4;
        record = find_tracking_record(actor->records, 0x88);
        if (record != 0)
            return 1;
        create_tracking_record(actor, 0x88, 0, 0, 0, 0);
        display_tracking_message(tracking_created_message);
        return 1;
    }

    record = find_tracking_record(actor->records, 0x88);
    if (record != 0) {
        found = 0;
        node = current_actor->direct_nodes;
        while (node != 0) {
            if ((node->flags & 4) != 0) {
                found = 1;
                break;
            }
            node = node->next;
        }

        if (found == 0 && current_actor->node_groups != 0) {
            group = current_actor->node_groups;
            for (index = 0; index < 16; ++index) {
                node = *group;
                while (node != 0) {
                    if ((node->flags & 4) != 0) {
                        found = 1;
                        break;
                    }
                    node = node->next;
                }
                if (found != 0)
                    break;
                ++group;
            }
        }

        if (found != 0) {
            if (__abs__(actor->row - current_actor->row) < 6 &&
                __abs__(actor->column - current_actor->column) < 6) {
                copy_tracking_text(tracking_message_buffer,
                                   tracking_subject_prefix);
                append_tracking_text(tracking_message_buffer,
                                     describe_tracking_actor(current_actor));
                append_tracking_text(tracking_message_buffer,
                                     tracking_subject_suffix);
                display_tracking_message(tracking_message_buffer);
                display_tracking_message(tracking_visible_message);
                return 1;
            }

            current_actor->flags &= 0xfb;
            display_tracking_message(tracking_lost_message);
            actor->flags &= 0xfe;
            apply_tracking_record(actor, record);

            cursor = active_actor_head;
            while (cursor != 0) {
                if (cursor->category == 0 && cursor->kind == 0x10) {
                    create_tracking_link(cursor, 1);
                    cursor->owner = current_actor;
                    cursor->flags &= 0xfe;
                }
                cursor = cursor->next;
            }
            repair_tracking_actor(current_actor);
        } else if (__abs__(actor->row - current_actor->row) > 6 ||
                   __abs__(actor->column - current_actor->column) > 6) {
            current_actor->flags &= 0xfb;
            if (record != 0)
                apply_tracking_record(actor, record);
        }
    }
    return 1;
}
