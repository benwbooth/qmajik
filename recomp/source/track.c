#include "gstate.h"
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

#define current_actor \
    (*(struct tracking_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define active_actor_head \
    (*(struct tracking_active_actor far * far *)(QMAJIK_GAME_DATA_BASE + 319U))
#ifdef QMAJIK_NAV_TRANSLATION_UNIT
#define repair_tracking_actor(actor)                                  \
    clear_node_marks((struct node_groups far *)(actor))
#else
extern void repair_tracking_actor(struct tracking_actor far *actor);
#endif
extern int __abs__(int value);
extern char far shared_message_buffer[];
#define tracking_message_buffer shared_message_buffer

#ifdef QMAJIK_C2844_SHARED_DATA
char tracking_created_message[22];
char tracking_subject_prefix[6];
char tracking_subject_suffix[25];
char tracking_visible_message[38];
char tracking_lost_message[29];
#else
char tracking_created_message[] = "Welcome to my Shoppe!";
char tracking_subject_prefix[] = "Hey! ";
char tracking_subject_suffix[] = ", you have not paid yet!";
char tracking_visible_message[] = "one more step and I call the guards!!";
char tracking_lost_message[] = "You thief!! Guards! Guards!!";
#endif

int update_actor_tracking(struct tracking_actor far *actor)
{
    struct tracking_node far *node;
    struct tracking_node far * far *group;
    void far *record;
    struct tracking_active_actor far *cursor;
    register int found;
    register int index;

    actor->accumulated += actor_minimum_value(actor);

    if (find_visible_actor(actor->row, actor->column,
                           current_actor->row, current_actor->column) != 0 &&
        __abs__(actor->row - current_actor->row) < 5 &&
        __abs__(actor->column - current_actor->column) < 5) {
        current_actor->flags |= 4;
        record = find_record_by_key_8(actor->records, 0x88);
        if (record != 0)
            return 1;
        create_at_head_8(actor, 0x88, 0, 0, 0, 0);
        write_message_line(tracking_created_message);
        return 1;
    }

    record = find_record_by_key_8(actor->records, 0x88);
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
                strcpy(tracking_message_buffer, tracking_subject_prefix);
                strcat(tracking_message_buffer,
                       describe_related_owner(current_actor));
                strcat(tracking_message_buffer, tracking_subject_suffix);
                write_message_line(tracking_message_buffer);
                write_message_line(tracking_visible_message);
                return 1;
            }

            current_actor->flags &= 0xfb;
            write_message_line(tracking_lost_message);
            actor->flags &= 0xfe;
            remove_actor_effect_chain(actor, record);

            cursor = active_actor_head;
            while (cursor != 0) {
                if (cursor->category == 0 && cursor->kind == 0x10) {
                    select_record_mode(cursor, 1);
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
                remove_actor_effect_chain(actor, record);
        }
    }
    return 1;
}
