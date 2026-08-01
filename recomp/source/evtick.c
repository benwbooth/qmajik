/*
 * Byte-exact Turbo C recovery of MAJIK+0x3AD5A (42D8:00DA).
 *
 * Advances the nine timed world events, applies the active event to the
 * player, and replenishes wandering actors.  The executable remains the
 * authority for types, expression ordering, and control flow.
 */

typedef unsigned char byte;

struct timed_event {
    char far *message;
    int timer;
};

#define BYTE_AT(pointer, offset) \
    (*(byte far *)((char far *)(pointer) + (offset)))
#define WORD_AT(pointer, offset) \
    (*(int far *)((char far *)(pointer) + (offset)))
#define FAR_AT(pointer, offset) \
    (*(char far * far *)((char far *)(pointer) + (offset)))

extern char far *current_actor;
extern char far *map_actor_heads;
extern char far *map_cell_flags;
extern char far *actor_head;
extern int current_level;

extern int random_limit(int limit);
extern void display_message(char far *text);
extern void copy_far_text(char far *destination, char far *source);
extern void append_far_text(char far *destination, char far *source);
extern void delay_turn(int amount);
extern char far *find_spatial_record(long coordinates, int kind);
extern void remove_spatial_record(char far *actor, char far *record);
extern char far *create_map_record(int kind, int zero, int subtype,
                                   int zero2, int zero3);
extern void place_map_record(int x, int y, char far *record);
extern void attach_map_record(char far *actor, char far *record);
extern void release_map_record(char far *record);
extern void alter_actor_stat(int stat, int amount, int x, int y);
extern char far *allocate_actor(int first, int second, int third, int level);
extern void choose_nearby_position(int far *x, int far *y);
extern void move_actor_to(int x, int y, char far *actor);
extern long actor_distance(int x1, int y1, int x2, int y2);
extern void update_actor(char far *actor);

char event_actor_message[] = "";
char event_happens_message[] = "";
char event_damage_message[] = "";
char event_first_warning[] = "";
char event_first_detail[] = "";
char event_second_warning[] = "";
char event_third_warning[] = "";
char event_fourth_warning[] = "";
char event_fifth_warning[] = "";
char event_sixth_warning[] = "";
char event_seventh_warning[] = "";
char event_spawn_warning[] = "";
extern char far event_output_buffer[];

struct timed_event timed_events[9];
char far *event_damage_names[6];
int active_timed_event;

int advance_timed_world_events(void)
{
    int far *x_address;
    int far *y_address;
    int x;
    int y;
    char far *record;
    char far *new_actor;
    char far *cursor;
    register int index;
    register int player_event;

    player_event = 0;
    for (index = 0; index < 9; ++index) {
        if (index != active_timed_event) {
            --timed_events[index].timer;
            timed_events[index].timer = timed_events[index].timer < 0
                ? 0 : timed_events[index].timer;
        }
    }

    index = timed_events[active_timed_event].timer;
    if (BYTE_AT(current_actor, 0x2f) == active_timed_event)
        player_event = 1;

    if (random_limit(20) < 11 &&
        (BYTE_AT(current_actor, 0x26) == 6 ||
         BYTE_AT(current_actor, 0x26) == 12 ||
         BYTE_AT(current_actor, 0x26) == 14 ||
         BYTE_AT(current_actor, 0x26) == 15 ||
         BYTE_AT(current_actor, 0x26) == 20 ||
         BYTE_AT(current_actor, 0x26) == 22 ||
         BYTE_AT(current_actor, 0x26) == 23)) {
        if (player_event)
            display_message(event_first_warning);
        else
            display_message(event_first_detail);
        copy_far_text(event_output_buffer,
                      timed_events[active_timed_event].message);
        append_far_text(event_output_buffer, event_actor_message);
        append_far_text(event_output_buffer,
                        event_damage_names[index / 20]);
        display_message(event_output_buffer);
    }

    if (player_event) {
        if (index < 5 && random_limit(20) < 6) {
            delay_turn(16);
            display_message(event_happens_message);
            display_message(event_second_warning);
            while ((BYTE_AT(current_actor, 0x2f) =
                    (byte)(random_limit(9) - 1)) == active_timed_event)
                ;
            WORD_AT(FAR_AT(current_actor, 0x14), 0x0e) -=
                WORD_AT(FAR_AT(current_actor, 0x14), 0x0e) / 8;
            if (WORD_AT(FAR_AT(current_actor, 0x14), 0x10) >
                WORD_AT(FAR_AT(current_actor, 0x14), 0x0e))
                WORD_AT(FAR_AT(current_actor, 0x14), 0x10) =
                    WORD_AT(FAR_AT(current_actor, 0x14), 0x0e);
            update_actor(current_actor);
            timed_events[active_timed_event].timer = 50;
        }
        if (index > 50) {
            delay_turn(16);
            display_message(event_happens_message);
            display_message(event_third_warning);
        }
        if (index > 60 && random_limit(20) < 11) {
            if (BYTE_AT(current_actor, 0x30) & 0x80) {
                display_message(event_fourth_warning);
                BYTE_AT(current_actor, 0x30) &= 0x7f;
            }
            if ((record = find_spatial_record(
                    *(long far *)((char far *)current_actor + 8), 0x30)) != 0)
                remove_spatial_record(current_actor, record);
            timed_events[active_timed_event].timer = 50;
        }
        if (index > 70 && random_limit(20) < 11) {
            record = create_map_record(
                0x804c, 0, BYTE_AT(current_actor, 0x28), 0, 0);
            *((byte far *)map_cell_flags +
              (unsigned)BYTE_AT(current_actor, 0x2b) * 100U +
              (unsigned)BYTE_AT(current_actor, 0x2c) * 2U + 1) |= 2;
            place_map_record(BYTE_AT(current_actor, 0x2b),
                             BYTE_AT(current_actor, 0x2c), record);
            release_map_record(record);
        }
        if (index > 80 && random_limit(20) < 11) {
            delay_turn(16);
            display_message(event_happens_message);
            display_message(event_fifth_warning);
            WORD_AT(FAR_AT(current_actor, 0x14), 0x0e) += 2;
            BYTE_AT(FAR_AT(current_actor, 0x14), 0x12) += 2;
            WORD_AT(FAR_AT(current_actor, 0x14), 0x10) =
                WORD_AT(FAR_AT(current_actor, 0x14), 0x0e);
            update_actor(current_actor);
            timed_events[active_timed_event].timer = 50;
        }
        if (index > 95) {
            if (random_limit(50) < 26) {
                alter_actor_stat(BYTE_AT(current_actor, 0x28),
                                 BYTE_AT(current_actor, 0x28) / 4 + 1,
                                 BYTE_AT(current_actor, 0x2b),
                                 BYTE_AT(current_actor, 0x2c));
                display_message(event_sixth_warning);
            }
            timed_events[active_timed_event].timer = 50;
        }
    }

    if (!player_event) {
        if (index < 20 && random_limit(20) < 15) {
            display_message(event_seventh_warning);
            record = create_map_record(
                0x801c, 0, BYTE_AT(current_actor, 0x28), 0, 0);
            attach_map_record(current_actor, record);
            release_map_record(record);
            timed_events[active_timed_event].timer = 50;
        }
        if (index < 5 && random_limit(20) < 15) {
            new_actor = allocate_actor(0xffff, 0xffff, 0xffff,
                                       current_level / 3 + 1);
            if (new_actor != 0) {
                BYTE_AT(new_actor, 0x30) &= 0xfe;
                BYTE_AT(new_actor, 0x30) |= 2;
                FAR_AT(new_actor, 0x10) = current_actor;
                BYTE_AT(new_actor, 0x2d) |= 1;
                x_address = &x;
                y_address = &y;
                *x_address = BYTE_AT(current_actor, 0x2b);
                *y_address = BYTE_AT(current_actor, 0x2c);
                choose_nearby_position(x_address, y_address);
                move_actor_to(*x_address, *y_address, new_actor);
                WORD_AT(new_actor, 0x24) = current_level + 1;
                cursor = new_actor;
                FAR_AT(cursor, 0) = actor_head;
                if (actor_head != 0)
                    FAR_AT(FAR_AT(cursor, 0), 4) = cursor;
                actor_head = new_actor;
                delay_turn(16);
                display_message(event_happens_message);
                display_message(event_spawn_warning);
                timed_events[active_timed_event].timer = 50;
            }
        }
    }

    active_timed_event = random_limit(9) - 1;
    if (current_level > 2) {
        new_actor = actor_head;
        index = 0;
        while (new_actor != 0) {
            ++index;
            new_actor = FAR_AT(new_actor, 0);
        }
        for (; index < 30; ++index) {
            if (random_limit(50) < 26) {
                new_actor = allocate_actor(0xffff, 0xffff, 0xffff,
                                           current_level / 3 + 1);
                if (new_actor != 0) {
                    BYTE_AT(new_actor, 0x2d) |= 1;
                    WORD_AT(new_actor, 0x24) = current_level + 1;
                    FAR_AT(new_actor, 0) = actor_head;
                    if (actor_head != 0)
                        FAR_AT(FAR_AT(new_actor, 0), 4) = new_actor;
                    actor_head = new_actor;
                    move_actor_to(0, 0, new_actor);
                    if (actor_distance(BYTE_AT(current_actor, 0x2b),
                                       BYTE_AT(current_actor, 0x2c),
                                       BYTE_AT(new_actor, 0x2b),
                                       BYTE_AT(new_actor, 0x2c)) != 0)
                        delay_turn(13);
                }
            }
        }
    }
    return 0;
}
