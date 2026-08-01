/* Actor following and target-link repair recovered from MAJIK.EXE. */

struct follow_actor {
    char unused_00[0x0c];
    struct follow_actor far *owner;
    struct follow_actor far *target;
    char unused_14[0x10];
    int accumulated_action;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char state_flags;
};

struct follow_cell {
    char unused_00[4];
    unsigned int field_group;
    char unused_06[2];
};

typedef struct follow_cell follow_row[50];

struct follow_shared_state {
    char unused_0000[0x108];
    follow_row far *map;
    char unused_010c[0x29];
    struct follow_actor far *active_actor;
    char unused_0139[0x0a];
    struct follow_actor far *focus_actor;
};

extern struct follow_shared_state follow_shared;
extern unsigned long far *follow_field_groups;
extern char far follow_message_buffer[];
extern int follow_random(int limit);
extern void far *find_follow_record(unsigned long records,
                                    unsigned int kind);
extern void set_follow_mode(int mode);
extern void copy_follow_text(char far *destination, char far *source);
extern void format_follow_text(char far *destination, char far *source);
extern void append_follow_text(char far *destination, char far *source);
extern char far *follow_actor_name(struct follow_actor far *actor);
extern void show_follow_message(char far *message);
extern void initialize_follow_actor(struct follow_actor far *actor,
                                    int enabled);
extern void far *follow_line_target(int first_row, int first_column,
                                    int second_row, int second_column);
extern int follow_actor_minimum_value(struct follow_actor far *actor);

static char active_follow_prefix[] = "active follow ";
static char active_follow_suffix[] = " follows";
static char actor_follow_prefix[] = "actor follow ";
static char actor_follow_suffix[] = " moves";

int update_actor_following(struct follow_actor far *actor)
{
    if (follow_shared.active_actor->owner != 0 ||
        follow_random(20) < 11)
        return 0;

    if (find_follow_record(
            follow_field_groups[follow_shared.map[actor->row]
                [actor->column].field_group], 0x98) != 0)
        return 0;

    if (follow_shared.focus_actor == actor &&
        follow_shared.active_actor != follow_shared.focus_actor) {
        set_follow_mode(0x10);
        copy_follow_text(follow_message_buffer, active_follow_prefix);
        append_follow_text(follow_message_buffer,
                           follow_actor_name(follow_shared.active_actor));
        append_follow_text(follow_message_buffer, active_follow_suffix);
        show_follow_message(follow_message_buffer);
    }

    if ((actor->flags & 2) != 0) {
        initialize_follow_actor(actor, 1);
        if (follow_line_target(follow_shared.focus_actor->row,
                               follow_shared.focus_actor->column,
                               actor->row, actor->column) != 0) {
            format_follow_text(follow_message_buffer, actor_follow_prefix);
            append_follow_text(follow_message_buffer,
                               follow_actor_name(actor));
            append_follow_text(follow_message_buffer, actor_follow_suffix);
            show_follow_message(follow_message_buffer);
        }
        if (follow_shared.active_actor == follow_shared.focus_actor)
            return 1;
    }

    if ((actor->state_flags & 1) == 0 &&
        follow_shared.focus_actor != actor &&
        actor->owner != follow_shared.focus_actor &&
        follow_shared.active_actor->target != actor) {
        if (follow_shared.active_actor != follow_shared.focus_actor)
            actor->target = follow_shared.active_actor->target;
        else {
            actor->target = follow_shared.focus_actor;
            return 1;
        }
    }

    if (follow_shared.active_actor != follow_shared.focus_actor)
        follow_shared.active_actor->accumulated_action +=
            follow_actor_minimum_value(follow_shared.active_actor) / 3 + 1;
    return 1;
}
