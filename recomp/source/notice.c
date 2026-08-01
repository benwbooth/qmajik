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

struct notice_actor far *notice_current_actor;
struct notice_row far *notice_map;
extern void far * far * far notice_field_groups;
extern char far notice_message[];

extern int notice_random(int upper);
extern void far *find_notice_record(void far *records, int kind);
extern void update_notice_state(struct notice_actor far *actor, int state);
extern struct notice_actor far *select_notice_actor(
    int first_row, int first_column, int second_row, int second_column);
extern char far *describe_notice_actor(struct notice_actor far *actor);
extern int copy_notice_text(char far *destination, char far *source);
extern int append_notice_text(char far *destination, char far *source);
extern int display_notice_text(char far *message);

char notice_blocked_message[1] = {0};
char notice_alert_message[1] = {0};
char notice_target_prefix[1] = {0};
char notice_target_suffix[1] = {0};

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

    if (notice_random(40) < 2 && distance <= 100 &&
        (actor->flags & 2) != 0) {
        if (find_notice_record(
                notice_field_groups[
                    notice_map[notice_current_actor->row]
                        .cells[notice_current_actor->column]
                        .field_group],
                0x98) == 0 &&
            (notice_current_actor->state & 0x10) == 0)
            update_notice_state(actor, 1);
    }

    if (actor->target != 0 && (actor->target->flags & 0x80) == 0)
        update_notice_state(actor, 1);

    if (distance <= 9 && (actor->flags & 2) != 0) {
        if (find_notice_record(
                notice_field_groups[
                    notice_map[notice_current_actor->row]
                        .cells[notice_current_actor->column]
                        .field_group],
                0x98) != 0 ||
            find_notice_record(
                notice_field_groups[
                    notice_map[actor->row]
                        .cells[actor->column]
                        .field_group],
                0x98) != 0) {
            if (select_notice_actor(
                    notice_current_actor->row,
                    notice_current_actor->column,
                    actor->row, actor->column) != 0)
                display_notice_text(notice_blocked_message);
            return 0;
        } else if (select_notice_actor(
                       actor->row, actor->column,
                       notice_current_actor->row,
                       notice_current_actor->column) != 0 &&
                   (notice_current_actor->state & 0x10) == 0) {
            display_notice_text(notice_alert_message);
            update_notice_state(actor, 1);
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
                if (notice_random(20) < 5)
                    return 0;
            } else {
                return 0;
            }
        }
    }

    target_row = notice_current_actor->row;
    target_column = notice_current_actor->column;
    if ((selected = select_notice_actor(
             actor->row, actor->column,
             target_row, target_column)) != 0) {
        actor->target = selected;

        if (select_notice_actor(
                notice_current_actor->row,
                notice_current_actor->column,
                actor->row, actor->column) != 0) {
            copy_notice_text(notice_message, notice_target_prefix);
            append_notice_text(notice_message, describe_notice_actor(actor));
            append_notice_text(notice_message, notice_target_suffix);
            display_notice_text(notice_message);
        }
        return 1;
    }
    return 0;
}
