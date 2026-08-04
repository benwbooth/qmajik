/* Actor awareness and target selection recovered from MAJIK.EXE. */

struct notice_actor {
    char unused_00[16];
    struct notice_actor far *target;
    char unused_14[20];
    unsigned char awareness;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e;
    unsigned char disposition;
    unsigned char state;
};

struct notice_cell {
    char unused_00[4];
    int field_group;
    char unused_06[2];
};

struct notice_row {
    struct notice_cell cells[50];
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define notice_current_actor (*(struct notice_actor far * near *)QMAJIK_ND000_ADDRESS(323))
#define notice_map (*(struct notice_row far * near *)QMAJIK_ND000_ADDRESS(264))
#else
struct notice_actor far *notice_current_actor;
struct notice_row far *notice_map;
#endif
extern unsigned char actor_detach_error;
#define notice_field_groups \
    (*(void far * far * far *)(&actor_detach_error + 8U))
extern char far shared_message_buffer[];
#define notice_message shared_message_buffer

extern int random_below(int upper);
extern void far *find_record_by_key_8();
extern void select_record_mode(struct notice_actor far *actor, int state);
struct sight_actor;
extern struct sight_actor far *find_visible_actor(
    int first_row, int first_column, int second_row, int second_column);
extern char far *describe_related_owner(struct notice_actor far *actor);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int write_message_line(char far *message);

#ifdef QMAJIK_NATIVE_DATA_C041
#define notice_blocked_message ((char near *)QMAJIK_ND000_ADDRESS(383))
#define notice_alert_message ((char near *)QMAJIK_ND000_ADDRESS(408))
#define notice_target_prefix ((char near *)QMAJIK_ND000_ADDRESS(441))
#define notice_target_suffix ((char near *)QMAJIK_ND000_ADDRESS(446))
#else
char notice_blocked_message[] = "it cannot hear your feet";
char notice_alert_message[] = "your footsteps awoke the monster";
char notice_target_prefix[] = "the ";
char notice_target_suffix[] = " sees you.";
#endif

int update_actor_awareness(struct notice_actor far *actor)
{
    int column_difference;
    int target_row;
    int target_column;
    int radius;
    struct notice_actor far *selected;
    register int distance;
    register int row_difference;

    if ((actor->state & 1) != 0)
        return 0;

    radius = actor->awareness / 2 + 10;
    row_difference = notice_current_actor->row - actor->row;
    column_difference = notice_current_actor->column - actor->column;
    distance = row_difference * row_difference +
               column_difference * column_difference;
    if (radius * radius <= distance)
        return 0;

    if (random_below(40) < 2 && distance <= 100 &&
        (actor->flags & 2) != 0) {
        if (find_record_by_key_8(
                notice_field_groups[
                    notice_map[notice_current_actor->row]
                        .cells[notice_current_actor->column]
                        .field_group],
                0x98) == 0 &&
            (notice_current_actor->state & 0x10) == 0)
            select_record_mode(actor, 1);
    }

    if (actor->target != 0 && (actor->target->flags & 0x80) == 0)
        select_record_mode(actor, 1);

    if (distance <= 9 && (actor->flags & 2) != 0) {
        if (find_record_by_key_8(
                notice_field_groups[
                    notice_map[notice_current_actor->row]
                        .cells[notice_current_actor->column]
                        .field_group],
                0x98) != 0 ||
            find_record_by_key_8(
                notice_field_groups[
                    notice_map[actor->row]
                        .cells[actor->column]
                        .field_group],
                0x98) != 0) {
            if (find_visible_actor(
                    notice_current_actor->row,
                    notice_current_actor->column,
                    actor->row, actor->column) != 0)
                write_message_line(notice_blocked_message);
            return 0;
        } else if (find_visible_actor(
                       actor->row, actor->column,
                       notice_current_actor->row,
                       notice_current_actor->column) != 0 &&
                   (notice_current_actor->state & 0x10) == 0) {
            write_message_line(notice_alert_message);
            select_record_mode(actor, 1);
        }
    }

    if ((actor->flags & 2) != 0)
        return 0;

    if (actor->disposition != 7 && actor->disposition != 8 &&
        actor->disposition != 4 && actor->disposition != 5) {
        if ((actor->disposition != 0 ||
             notice_current_actor->disposition <= 5) &&
            (actor->disposition != 6 ||
             notice_current_actor->disposition >= 3)) {
            if (actor->disposition == 2 || actor->disposition == 5) {
                if (random_below(20) < 5)
                    return 0;
            } else {
                return 0;
            }
        }
    }

    target_row = notice_current_actor->row;
    target_column = notice_current_actor->column;
    if ((selected = (struct notice_actor far *)find_visible_actor(
             actor->row, actor->column,
             target_row, target_column)) != 0) {
        actor->target = selected;

        if (find_visible_actor(
                notice_current_actor->row,
                notice_current_actor->column,
                actor->row, actor->column) != 0) {
            strcpy(notice_message, notice_target_prefix);
            strcat(notice_message, describe_related_owner(actor));
            strcat(notice_message, notice_target_suffix);
            write_message_line(notice_message);
        }
        return 1;
    }
    return 0;
}
