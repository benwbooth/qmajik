#include "gstate.h"
#include "itemdata.h"
#include "deities.h"

int advance_calendar_clock(int unused_game_clock);
int deity_favor_tick(void);
int ensure_level_events(void);
int object_tell_time_effect(void);
int pray_or_sacrifice(qmajik_actor *actor);
int put_matching_actors_to_sleep(void);
int transform_random_actors(void);
int update_deity_prayer(qmajik_actor *actor);

qmajik_game_state_record shared_game_state;
qmajik_item_catalog item_catalog;
char shared_message_buffer[512];

extern qmajik_deity shared_deity_events[];
extern int shared_deity_selection;

static int random_values[64];
static int random_count;
static int random_index;
static char written_messages[32][160];
static int written_message_count;
static int played_sounds[16];
static int played_sound_count;
static int event_periods[4];
static int event_delays[4];
static int event_callbacks[4];
static int created_event_count;
static int fixed_pace;
static int visible_result;
static char actor_description[] = "owl";
static qmajik_effect_record generated_effects[16];
static int generated_effect_count;

static void clear_host_bytes(void *address, unsigned long count)
{
    unsigned char *bytes = address;
    while (count != 0) {
        *bytes++ = 0;
        --count;
    }
}

static int same_text(char *left, char *right)
{
    while (*left != 0 && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

static void copy_text(char *destination, char *source)
{
    while ((*destination++ = *source++) != 0)
        ;
}

static void append_text(char *destination, char *source)
{
    while (*destination != 0)
        ++destination;
    copy_text(destination, source);
}

static void reset_captures(void)
{
    random_count = 0;
    random_index = 0;
    written_message_count = 0;
    played_sound_count = 0;
    created_event_count = 0;
    fixed_pace = 0;
    visible_result = 0;
    generated_effect_count = 0;
    clear_host_bytes(shared_message_buffer, sizeof(shared_message_buffer));
}

static void set_random_values(int first, int second)
{
    random_values[0] = first;
    random_values[1] = second;
    random_count = 2;
    random_index = 0;
}

int random_below(int upper)
{
    int value;
    if (random_index >= random_count)
        return upper;
    value = random_values[random_index++];
    return value <= upper ? value : upper;
}

int write_message_line(char *text)
{
    if (written_message_count < 32)
        copy_text(written_messages[written_message_count], text);
    ++written_message_count;
    return 0;
}

int play_sound_effect(int effect)
{
    if (played_sound_count < 16)
        played_sounds[played_sound_count] = effect;
    ++played_sound_count;
    return 0;
}

int create_event_record(int repeat_period, void *first_argument,
                        void *second_argument, void *third_argument,
                        int delay, int callback, int integer_argument)
{
    if (created_event_count < 4) {
        event_periods[created_event_count] = repeat_period;
        event_delays[created_event_count] = delay;
        event_callbacks[created_event_count] = callback;
    }
    ++created_event_count;
    return 0;
}

int qmajik_far_strcpy(char *destination, char *source)
{
    copy_text(destination, source);
    return 0;
}

int qmajik_far_strcat(char *destination, char *source)
{
    append_text(destination, source);
    return 0;
}

qmajik_actor *find_visible_actor(int start_row, int start_column,
                                 int target_row, int target_column)
{
    return visible_result ? shared_game_state.hero : 0;
}

char *describe_related_owner(qmajik_actor *actor)
{
    return actor_description;
}

int set_record_state(qmajik_actor *actor, int mode)
{
    if (mode == QMAJIK_CREATURE_HUNTING) {
        actor->state_flags |= QMAJIK_CREATURE_HUNTING;
        actor->state_flags &= ~QMAJIK_CREATURE_ASLEEP;
        actor->state_flags &= ~QMAJIK_CREATURE_CASTING;
    } else if (mode == QMAJIK_CREATURE_ASLEEP) {
        actor->state_flags |= QMAJIK_CREATURE_ASLEEP;
        actor->state_flags &= ~QMAJIK_CREATURE_HUNTING;
        actor->state_flags &= ~QMAJIK_CREATURE_CASTING;
    }
    return 0;
}

void *find_record_by_kind(qmajik_effect_record *record, int kind)
{
    while (record != 0) {
        if (record->kind == kind)
            return record;
        record = record->next;
    }
    return 0;
}

qmajik_effect_record *prepend_effect_record(qmajik_actor *actor,
                                             int kind, int strength,
                                             int magnitude, int tag,
                                             int handler)
{
    qmajik_effect_record *record = &generated_effects[generated_effect_count++];
    clear_host_bytes(record, sizeof(*record));
    record->kind = kind;
    record->strength = strength;
    record->magnitude = magnitude;
    record->tag = tag;
    record->handler = handler;
    record->next = actor->effects;
    if (record->next != 0)
        record->next->previous = record;
    actor->effects = record;
    return record;
}

int pace_after_effects(qmajik_actor *actor)
{
    return fixed_pace;
}

unsigned int read_key_code(void)
{
    return 'n';
}

qmajik_actor *create_creature(int kind_index, int variant, int form, int level)
{
    return 0;
}

void *make_record(int kind, int strength, int magnitude, int tag, int handler)
{
    qmajik_effect_record *record = &generated_effects[generated_effect_count++];
    clear_host_bytes(record, sizeof(*record));
    record->kind = kind;
    record->strength = strength;
    record->magnitude = magnitude;
    record->tag = tag;
    record->handler = handler;
    return record;
}

int detach_and_free_effect(qmajik_actor *actor, qmajik_effect_record *record)
{
    if (actor->effects == record)
        actor->effects = record->next;
    return 0;
}

int drop_hoard(int item_class, int count, int row, int column)
{
    return 0;
}

int execute_cell_position_callbacks(int row, int column,
                                    qmajik_effect_record *record)
{
    return 0;
}

int find_open_position(int *row, int *column)
{
    ++*row;
    return 0;
}

int free_record_chain(qmajik_effect_record *record)
{
    return 0;
}

void *notify_matching_items(qmajik_actor *actor, int first, int second)
{
    return 0;
}

int place_cell_payload(int row, int column, qmajik_actor *payload)
{
    payload->row = row;
    payload->column = column;
    return 0;
}

int place_on_map(int row, int column, qmajik_item *item)
{
    return 0;
}

int refresh_creature_panel(qmajik_actor *actor)
{
    return 0;
}

void *remove_actor_record(qmajik_item *item, int announce)
{
    return 0;
}

int resolve_strike_damage(qmajik_actor *actor, qmajik_effect_record *record)
{
    return 0;
}

int run_tag_items(void *item, int tag)
{
    return 0;
}

int unlink_actor_node(qmajik_actor *actor, qmajik_item *item)
{
    return 0;
}

qmajik_host_int main(void)
{
    qmajik_event_record existing_event = {0};
    qmajik_actor hero = {0};
    qmajik_actor sleeper = {0};
    qmajik_actor transformed = {0};
    qmajik_actor priest = {0};
    qmajik_actor_stats hero_stats = {0};
    qmajik_actor_stats transformed_stats = {0};
    int index;

    reset_captures();
    shared_game_state.event_queue = 0;
    shared_game_state.dungeon_level = 51;
    ensure_level_events();
    if (created_event_count != 2 || event_periods[0] != 547 ||
        event_delays[0] != 547 || event_callbacks[0] != 155 ||
        event_periods[1] != 167 || event_delays[1] != 167 ||
        event_callbacks[1] != 173)
        return 1;
    existing_event.callback = 155;
    shared_game_state.event_queue = &existing_event;
    created_event_count = 0;
    ensure_level_events();
    if (created_event_count != 0)
        return 2;

    reset_captures();
    shared_game_state.hero = &hero;
    shared_game_state.focus_actor = &hero;
    shared_game_state.calendar_ticks = 40;
    shared_game_state.calendar_hour = 13;
    shared_game_state.calendar_day = 5;
    shared_game_state.calendar_month = 3;
    shared_game_state.calendar_year = 1991;
    object_tell_time_effect();
    if (written_message_count != 2 ||
        !same_text(written_messages[0], "at the tone, the time and date is:") ||
        !same_text(written_messages[1], "13:2 4-6-1991") ||
        played_sound_count != 1 || played_sounds[0] != 6)
        return 3;

    reset_captures();
    clear_host_bytes(&hero, sizeof(hero));
    clear_host_bytes(&sleeper, sizeof(sleeper));
    hero.stats = &hero_stats;
    sleeper.kind_index = 5;
    sleeper.state_flags = QMAJIK_CREATURE_ASLEEP;
    sleeper.next = &hero;
    shared_game_state.hero = &hero;
    shared_game_state.creature_list = &sleeper;
    shared_game_state.calendar_ticks = 1200;
    shared_game_state.calendar_hour = 18;
    visible_result = 1;
    advance_calendar_clock(0);
    if (shared_game_state.calendar_hour != 19 || sleeper.quarry != &hero ||
        sleeper.state_flags != QMAJIK_CREATURE_HUNTING ||
        written_message_count != 2 ||
        !same_text(written_messages[0], "it is night") ||
        !same_text(written_messages[1], "the owl opens his eyes!"))
        return 4;

    reset_captures();
    sleeper.state_flags = QMAJIK_CREATURE_HUNTING | QMAJIK_CREATURE_CASTING;
    sleeper.quarry = &hero;
    visible_result = 1;
    put_matching_actors_to_sleep();
    if (sleeper.quarry != 0 || sleeper.state_flags != QMAJIK_CREATURE_ASLEEP ||
        written_message_count != 1 ||
        !same_text(written_messages[0], "the owl falls asleep!"))
        return 5;

    reset_captures();
    clear_host_bytes(&transformed, sizeof(transformed));
    clear_host_bytes(&transformed_stats, sizeof(transformed_stats));
    transformed.stats = &transformed_stats;
    transformed.kind_index = 2;
    transformed.next = &hero;
    transformed_stats.pace = 9;
    transformed_stats.damage = 4;
    transformed_stats.base_stats[0] = 7;
    transformed_stats.to_hit = 6;
    shared_game_state.creature_list = &transformed;
    shared_game_state.dungeon_level = 20;
    visible_result = 1;
    random_values[0] = 20;
    random_count = 1;
    transform_random_actors();
    if (transformed.glyph != 'a' || transformed_stats.pace != 4 ||
        transformed_stats.damage != 8 || transformed_stats.base_stats[0] != 14 ||
        transformed_stats.to_hit != 12 || transformed.quarry != &hero ||
        transformed.state_flags != QMAJIK_CREATURE_HUNTING ||
        generated_effect_count != 2 || transformed.effects != &generated_effects[1] ||
        generated_effects[1].kind != 156 || generated_effects[0].kind != 28 ||
        written_message_count != 1 ||
        !same_text(written_messages[0],
                   "the owl gets hairier, faster and stronger!"))
        return 6;

    reset_captures();
    clear_host_bytes(&priest, sizeof(priest));
    priest.variant = 6;
    priest.level = 25;
    priest.temperament = 0;
    shared_game_state.focus_actor = &priest;
    hero.temperament = 4;
    shared_deity_events[0].favor = 99;
    set_random_values(20, 1);
    fixed_pace = 7;
    visible_result = 1;
    update_deity_prayer(&priest);
    if (shared_deity_selection != 0 || shared_deity_events[0].favor != 100 ||
        priest.stored_moves != 7 || written_message_count != 1 ||
        !same_text(written_messages[0], "the owl is praying to Odin"))
        return 7;

    reset_captures();
    clear_host_bytes(&hero, sizeof(hero));
    hero.stats = &hero_stats;
    hero.temperament = 4;
    shared_game_state.hero = &hero;
    shared_game_state.focus_actor = &hero;
    shared_deity_selection = 4;
    shared_deity_events[4].favor = 50;
    random_values[0] = 1;
    random_count = 1;
    fixed_pace = 4;
    pray_or_sacrifice(&hero);
    if (shared_deity_events[4].favor != 51 || hero.stored_moves != 12 ||
        written_message_count != 2 ||
        !same_text(written_messages[0], "you kneel and pray to Gaia") ||
        !same_text(written_messages[1], "sacrifice an item to Gaia? (y/n)"))
        return 8;

    reset_captures();
    for (index = 0; index < 9; ++index)
        shared_deity_events[index].favor = 50;
    shared_deity_selection = 4;
    hero.temperament = 4;
    hero.variant = 0;
    hero.next = 0;
    shared_game_state.hero = &hero;
    shared_game_state.creature_list = &hero;
    shared_game_state.dungeon_level = 0;
    set_random_values(20, 1);
    deity_favor_tick();
    if (shared_deity_events[4].favor != 50 ||
        shared_deity_events[0].favor != 49 || shared_deity_selection != 0 ||
        written_message_count != 0)
        return 9;

    return 0;
}
