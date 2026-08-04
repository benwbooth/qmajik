#include "gstate.h"
/* Creature prayer and deity-favor update recovered from MAJIK.EXE. */

/* Creature-record view of the praying creature (recomp/NAMING.md). */
struct deity_actor {
    char before_stored_moves[0x24];     /* record header, effect/stat pointers — unread here */
    int stored_moves;                   /* +0x24 turn counter; praying costs one move */
    unsigned char variant;              /* +0x26 variant template; priestly variants pray harder */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    unsigned char level;                /* +0x28 scales the favor earned */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char deity;                /* +0x2f the chase-ladder rank slot, read here as
                                           the worshipped deity (0..8) */
};

/* Game-state block view: the acting creature and the hero. */
struct deity_shared_state {
    char before_focus[0x135];           /* the game-state block head — unread here */
    struct deity_actor far *focus;      /* +0x135 the creature currently acting */
    char before_hero[0x0a];             /* +0x139 message line, screen grid, creatures */
    struct deity_actor far *hero;       /* +0x143 the hero pointer */
};

/* One deity: its name and the standing favor with it. */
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

/* A non-hero creature's prayer: only creatures worshipping a deity
   other than the hero's pray, seven times in twenty.  When the hero
   can see it, the prayer may be announced; priestly variants earn
   level-scaled favor for their deity (others one point), capped at
   one hundred, and the prayer costs the creature one move. */
int update_deity_prayer(struct deity_actor far *actor)
{
    register int increment;
    char far *deity_name;

    selected_deity = shared_deity_state.focus->deity;
    if (shared_deity_state.hero->deity == selected_deity ||
        random_below(20) < 13)
        return 0;

    if (find_visible_actor(shared_deity_state.hero->row,
                           shared_deity_state.hero->column,
                           shared_deity_state.focus->row,
                           shared_deity_state.focus->column) != 0L &&
        random_below(20) < 8) {
        strcpy(deity_message_buffer, deity_message_prefix);
        strcat(deity_message_buffer,
               describe_related_owner(actor));
        strcat(deity_message_buffer, deity_message_suffix);
        deity_name = deity_records[selected_deity].name;
        strcat(deity_message_buffer, deity_name);
        write_message_line(deity_message_buffer);
    }

    if (actor->variant == 6 || actor->variant == 12 ||
        actor->variant == 14 || actor->variant == 15 ||
        actor->variant == 20 || actor->variant == 22 ||
        actor->variant == 23) {
        increment = actor->level / 10 + 1;
    } else {
        increment = 1;
    }

    deity_records[selected_deity].favor += increment;
    deity_records[selected_deity].favor =
        deity_records[selected_deity].favor > 100
            ? 100 : deity_records[selected_deity].favor;
    actor->stored_moves += actor_minimum_value(actor);
    return 1;
}
