#include "gstate.h"
/* Actor prayer and deity-favor update recovered from MAJIK.EXE. */

struct deity_actor {
    char unused_00[0x24];
    int action_cost;
    unsigned char actor_class;
    char unused_27;
    unsigned char devotion;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
    char unused_2d[2];
    unsigned char deity;
};

struct deity_shared_state {
    char unused_0000[0x135];
    struct deity_actor far *focus_actor;
    char unused_0139[0x0a];
    struct deity_actor far *current_actor;
};

struct deity_record {
    char far *name;
    int favor;
};

#define shared_deity_state \
    (*(struct deity_shared_state *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int limit);
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern char far *describe_related_owner(struct deity_actor far *actor);

#ifndef QMAJIK_C3AC8_DATA_OWNER
char odin_name[] = "Odin";
char zeus_name[] = "Zeus";
char freya_name[] = "Freya";
char crom_name[] = "Crom";
char gaia_name[] = "Gaia";
char frigga_name[] = "Frigga";
char apollo_name[] = "Apollo";
char mars_name[] = "Mars";
char loki_name[] = "Loki";

struct deity_record deity_records[] = {
    {odin_name, 50},   {zeus_name, 50},  {freya_name, 50},
    {crom_name, 50},   {gaia_name, 50},  {frigga_name, 50},
    {apollo_name, 50}, {mars_name, 50},  {loki_name, 50}
};

int selected_deity;
char deity_message_buffer[157];
char deity_message_prefix[] = "the ";
char deity_message_suffix[] = " is praying to ";
#else
#define deity_records ((struct deity_record near *)shared_deity_events)
#define selected_deity shared_deity_selection
extern char far shared_message_buffer[];
#define deity_message_buffer shared_message_buffer
#endif

int update_deity_prayer(struct deity_actor far *actor)
{
    register int increment;
    char far *deity_name;

    selected_deity = shared_deity_state.focus_actor->deity;
    if (shared_deity_state.current_actor->deity == selected_deity ||
        random_below(20) < 13)
        return 0;

    if (find_visible_actor(shared_deity_state.current_actor->row,
                           shared_deity_state.current_actor->column,
                           shared_deity_state.focus_actor->row,
                           shared_deity_state.focus_actor->column) != 0L &&
        random_below(20) < 8) {
        strcpy(deity_message_buffer, deity_message_prefix);
        strcat(deity_message_buffer,
               describe_related_owner(actor));
        strcat(deity_message_buffer, deity_message_suffix);
        deity_name = deity_records[selected_deity].name;
        strcat(deity_message_buffer, deity_name);
        write_message_line(deity_message_buffer);
    }

    if (actor->actor_class == 6 || actor->actor_class == 12 ||
        actor->actor_class == 14 || actor->actor_class == 15 ||
        actor->actor_class == 20 || actor->actor_class == 22 ||
        actor->actor_class == 23) {
        increment = actor->devotion / 10 + 1;
    } else {
        increment = 1;
    }

    deity_records[selected_deity].favor += increment;
    deity_records[selected_deity].favor =
        deity_records[selected_deity].favor > 100
            ? 100 : deity_records[selected_deity].favor;
    actor->action_cost += actor_minimum_value(actor);
    return 1;
}
