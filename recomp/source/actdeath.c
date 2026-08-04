#include "gstate.h"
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

#define death_shared \
    (*(struct death_shared_state far *)QMAJIK_GAME_DATA_BASE)
/* These two tables are populated by the recovered game-data initializer. */
#ifdef QMAJIK_NATIVE_DATA_C0F48
#define death_definition_groups (*(struct death_definition_group near (*)[1])((unsigned char near *)&nd004 + 12612))
#define death_phrases (*(char far * near (*)[7])((unsigned char near *)&nd004 + 13714))
#else
struct death_definition_group death_definition_groups[1];
char far *death_phrases[7];
#endif
extern char far shared_message_buffer[];
#define death_message_buffer shared_message_buffer

extern int write_message_line(char far *message);
extern int play_sound_effect(int effect);
extern int read_key_code(void);
extern void draw_six_line_panel(void);
extern void draw_energy_points(struct death_actor far *actor);
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void refresh_death_actor(struct death_actor far *actor);
#endif
extern char far *strcpy(char far *destination, char far *source);
extern char far *strcat(char far *destination, char far *source);
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern char far *death_actor_name(struct death_actor far *actor);
#endif
extern int random_below(int limit);
extern long find_visible_actor();
extern void detach_death_actor(struct death_actor far *actor);
extern void add_object_chain_to_cell(int row, int column, void far *object);
extern int create_random_records();
extern void far *create_generated_actor();
extern void add_actor_record(void far *actor, int kind,
                                   int category, int type,
                                   int fifth, int sixth);
extern int place_map_object();
extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();
extern int purge_actor_effect_95();
extern int update_cell_object_at();

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define dead_player_message ((char near *)&nd004 + 17272)
#define escape_key_message ((char near *)&nd004 + 17309)
#define pet_death_message ((char near *)&nd004 + 17327)
#define death_prefix ((char near *)&nd004 + 17356)
#define missing_record_message ((char near *)&nd004 + 17361)
#else
static char dead_player_message[] =
    "you are dead, hit <esc> to exit game";
static char escape_key_message[] = "press escape key!";
static char pet_death_message[] = "some way to treat your pets!";
static char death_prefix[] = "The ";
static char missing_record_message[] = "km1";
#endif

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
        write_message_line(dead_player_message);
        play_sound_effect(20);
        while (read_key_code() != 0x1b)
            write_message_line(escape_key_message);
        draw_six_line_panel();
    }

    if (death_shared.current_actor == death_shared.player_actor &&
        actor->owner == 0) {
        death_shared.current_actor->statistics->experience +=
            actor->statistics->experience;
        draw_energy_points(death_shared.current_actor);
        refresh_death_actor(death_shared.current_actor);
    }

    if (death_shared.current_actor == death_shared.player_actor &&
        actor->owner != 0)
        write_message_line(pet_death_message);

    strcpy(death_message_buffer, death_prefix);
    strcat(death_message_buffer, death_actor_name(actor));
    index = random_below(7) - 1;
    strcat(death_message_buffer, death_phrases[index]);
    if (find_visible_actor(death_shared.player_actor->row,
                           death_shared.player_actor->column,
                           actor->row, actor->column) != 0)
        write_message_line(death_message_buffer);

    draw_energy_points(death_shared.player_actor);

    if (actor->category == 0 && actor->type == 0x11)
        death_shared.player_actor->state_flags &= 0xfb;

    if (actor->direct_object != 0) {
        add_object_chain_to_cell(actor->row, actor->column,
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
                add_object_chain_to_cell(actor->row, actor->column, result);
                *slot = 0;
            }
            ++slot;
        }
    }

    definition = death_definition_groups[actor->category].definitions;
    if ((definition[actor->type].flags & 4) == 0)
        create_random_records(actor->level, actor->level / 9 + 1,
                             actor->row, actor->column);

    result = 0;
    if (random_below(20) < 8) {
        result = create_generated_actor(0, 0, 0, actor->level, 0, -1);
        if (result != 0) {
            add_actor_record(result, 0x8d,
                                   actor->category, actor->type, 0, 0);
            place_map_object(actor->row, actor->column, result);
        }
    }

    active = death_shared.active_records;
    while (active != 0) {
        if (active->other_actor == actor)
            active->other_actor = 0;
        if (active->actor == actor) {
            active->actor = 0;
            effect = find_record_by_key_8(active->records, 0x58);
            if (effect != 0)
                remove_actor_effect_chain(active, effect);
            else
                write_message_line(missing_record_message);

            effect = find_record_by_key_8(active->records, 0x59);
            if (effect != 0)
                remove_actor_effect_chain(active, effect);

            effect = find_record_by_key_8(active->records, 0x81);
            if (effect != 0)
                remove_actor_effect_chain(active, effect);
        }
        active = active->next;
    }

    purge_actor_effect_95(actor);
    update_cell_object_at(actor->row, actor->column);
    return result;
}
