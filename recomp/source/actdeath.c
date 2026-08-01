/* Actor death, map removal, corpse creation, and reference cleanup. */

struct death_statistics {
    char unused_00[0x14];
    long experience;
};

struct death_actor {
    char unused_00[0x0c];
    struct death_actor far *owner;
    char unused_10[4];
    struct death_statistics far *statistics;
    void far *direct_object;
    void far * far *object_slots;
    char unused_20[6];
    unsigned char type;
    unsigned char category;
    unsigned char level;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char state_flags;
};

struct death_active_record {
    struct death_active_record far *next;
    char unused_04[4];
    void far *records;
    struct death_actor far *actor;
    struct death_actor far *other_actor;
};

struct death_definition {
    char unused_00[0x21];
    unsigned char flags;
    char unused_22[0x10];
};

struct death_definition_group {
    struct death_definition far *definitions;
    char unused_04[8];
};

struct death_shared_state {
    char unused_0000[0x135];
    struct death_actor far *current_actor;
    char unused_0139[6];
    struct death_active_record far *active_records;
    struct death_actor far *player_actor;
};

extern struct death_shared_state death_shared;
/* These two tables are populated by the recovered game-data initializer. */
struct death_definition_group death_definition_groups[1];
extern char far death_message_buffer[];
char far *death_phrases[7];

extern void display_death_message(char far *message);
extern void set_death_message_delay(int delay);
extern int read_death_key(void);
extern void finish_dead_player(void);
extern void update_death_actor(struct death_actor far *actor);
extern void refresh_death_actor(struct death_actor far *actor);
extern void copy_death_text(char far *destination, char far *source);
extern void append_death_text(char far *destination, char far *source);
extern char far *death_actor_name(struct death_actor far *actor);
extern int random_death_value(int limit);
extern void far *death_line_visible(int first_row, int first_column,
                                    int second_row, int second_column);
extern void detach_death_actor(struct death_actor far *actor);
extern void remove_death_object(int row, int column, void far *object);
extern void create_death_remains(int level, int rank,
                                 int row, int column);
extern void far *create_death_actor(int first, int second, int third,
                                    int level, int fifth, int sixth);
extern void initialize_death_actor(void far *actor, int kind,
                                   int category, int type,
                                   int fifth, int sixth);
extern void place_death_actor(int row, int column, void far *actor);
extern void far *find_death_record(void far *records, int kind);
extern void remove_death_record(void far *owner, void far *record);
extern void release_death_actor(struct death_actor far *actor);
extern void redraw_death_cell(int row, int column);

static char dead_player_message[] =
    "you are dead, hit <esc> to exit game";
static char escape_key_message[] = "press escape key!";
static char pet_death_message[] = "some way to treat your pets!";
static char death_prefix[] = "The ";
static char missing_record_message[] = "km1";

void far *destroy_actor(struct death_actor far *actor)
{
    void far *result;
    void far * far *slot;
    struct death_active_record far *active;
    void far *effect;
    struct death_definition far *definition;
    register int index;

    if ((actor->flags & 0x80) != 0)
        return 0;

    if (death_shared.player_actor == actor) {
        display_death_message(dead_player_message);
        set_death_message_delay(20);
        while (read_death_key() != 0x1b)
            display_death_message(escape_key_message);
        finish_dead_player();
    }

    if (death_shared.current_actor == death_shared.player_actor &&
        actor->owner == 0) {
        death_shared.current_actor->statistics->experience +=
            actor->statistics->experience;
        update_death_actor(death_shared.current_actor);
        refresh_death_actor(death_shared.current_actor);
    }

    if (death_shared.current_actor == death_shared.player_actor &&
        actor->owner != 0)
        display_death_message(pet_death_message);

    copy_death_text(death_message_buffer, death_prefix);
    append_death_text(death_message_buffer, death_actor_name(actor));
    index = random_death_value(7) - 1;
    append_death_text(death_message_buffer, death_phrases[index]);
    if (death_line_visible(death_shared.player_actor->row,
                           death_shared.player_actor->column,
                           actor->row, actor->column) != 0)
        display_death_message(death_message_buffer);

    update_death_actor(death_shared.player_actor);

    if (actor->category == 0 && actor->type == 0x11)
        death_shared.player_actor->state_flags &= 0xfb;

    if (actor->direct_object != 0) {
        remove_death_object(actor->row, actor->column,
                            actor->direct_object);
        actor->direct_object = 0;
    }

    if (actor->object_slots != 0) {
        slot = actor->object_slots;
        for (index = 0; index < 16; ++index) {
            result = *slot;
            if (result != 0) {
                if (index == 0 && actor->object_slots[1] == result)
                    actor->object_slots[1] = 0;
                if (index == 1 && actor->object_slots[2] == result)
                    actor->object_slots[2] = 0;
                remove_death_object(actor->row, actor->column, result);
                *slot = 0;
            }
            ++slot;
        }
    }

    definition = death_definition_groups[actor->category].definitions;
    if ((definition[actor->type].flags & 4) == 0)
        create_death_remains(actor->level, actor->level / 9 + 1,
                             actor->row, actor->column);

    result = 0;
    if (random_death_value(20) < 8) {
        result = create_death_actor(0, 0, 0, actor->level, 0, -1);
        if (result != 0) {
            initialize_death_actor(result, 0x8d,
                                   actor->category, actor->type, 0, 0);
            place_death_actor(actor->row, actor->column, result);
        }
    }

    active = death_shared.active_records;
    while (active != 0) {
        if (active->other_actor == actor)
            active->other_actor = 0;
        if (active->actor == actor) {
            active->actor = 0;
            effect = find_death_record(active->records, 0x58);
            if (effect != 0)
                remove_death_record(active, effect);
            else
                display_death_message(missing_record_message);

            effect = find_death_record(active->records, 0x59);
            if (effect != 0)
                remove_death_record(active, effect);

            effect = find_death_record(active->records, 0x81);
            if (effect != 0)
                remove_death_record(active, effect);
        }
        active = active->next;
    }

    release_death_actor(actor);
    redraw_death_cell(actor->row, actor->column);
    return result;
}
