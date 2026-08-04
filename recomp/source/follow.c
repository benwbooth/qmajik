#include "gstate.h"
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

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define follow_shared \
    (*(struct follow_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define follow_field_groups \
    (*(unsigned long far * far *)(&actor_detach_error + 8U))
#define follow_message_buffer ((char far *)shared_message_buffer)
#else
extern struct follow_shared_state follow_shared;
extern unsigned long far *follow_field_groups;
extern char far follow_message_buffer[];
#endif

static char active_follow_prefix[] = "you hear a ";
static char active_follow_suffix[] = " bellow!";
#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define actor_follow_prefix ((char near *)293)
#else
static char actor_follow_prefix[] = "the ";
#endif
static char actor_follow_suffix[] = " wakes up!!";

int update_actor_following(struct follow_actor far *actor)
{
    if (follow_shared.active_actor->owner != 0 ||
        random_below(20) < 11)
        return 0;

    if (find_record_by_key_8(
            follow_field_groups[follow_shared.map[actor->row]
                [actor->column].field_group], 0x98) != 0)
        return 0;

    if (follow_shared.focus_actor == actor &&
        follow_shared.active_actor != follow_shared.focus_actor) {
        play_sound_effect(0x10);
        strcpy(follow_message_buffer, active_follow_prefix);
        strcat(follow_message_buffer,
               describe_related_owner(follow_shared.active_actor));
        strcat(follow_message_buffer, active_follow_suffix);
        write_message_line(follow_message_buffer);
    }

    if ((actor->flags & 2) != 0) {
        select_record_mode(actor, 1);
        if (find_visible_actor(follow_shared.focus_actor->row,
                               follow_shared.focus_actor->column,
                               actor->row, actor->column) != 0) {
            sprintf(follow_message_buffer,
                    (char far *)actor_follow_prefix);
            strcat(follow_message_buffer,
                   describe_related_owner(actor));
            strcat(follow_message_buffer, actor_follow_suffix);
            write_message_line(follow_message_buffer);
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
            actor_minimum_value(follow_shared.active_actor) / 3 + 1;
    return 1;
}

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#undef follow_message_buffer
#undef follow_field_groups
#undef follow_shared
#endif
