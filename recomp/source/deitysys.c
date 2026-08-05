#include "qapi.h"
#include "qconst.h"
#include "deities.h"
/* Deity, prayer, calendar, and world-tick translation unit, recovered from
   MAJIK.EXE: the deity/prayer system, the deity-favor world tick, the
   calendar clock, and its day-night and full-moon passes. */

#define QMAJIK_DEITY_DATA_OWNER 1

extern char prayer_odin_name[];
extern char prayer_zeus_name[];
extern char prayer_freya_name[];
extern char prayer_crom_name[];
extern char prayer_gaia_name[];
extern char prayer_frigga_name[];
extern char prayer_apollo_name[];
extern char prayer_mars_name[];
extern char prayer_loki_name[];

/* The nine deities, each starting at fifty favor. */
static qmajik_deity shared_deity_events[QMAJIK_DEITY_COUNT] = {
    {prayer_odin_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_zeus_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_freya_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_crom_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_gaia_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_frigga_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_apollo_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_mars_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_loki_name, QMAJIK_INITIAL_DEITY_FAVOR}
};

/* Which deity is in control of the world (Gaia to begin with). */
static int shared_deity_selection = QMAJIK_INITIAL_CONTROLLING_DEITY;

extern char mood_angry[];
extern char mood_irate[];
extern char mood_concerned[];
extern char mood_noncommittal[];
extern char mood_pleased[];
extern char mood_exalted[];

/* Mood text per twenty favor points, angriest first. */
static char far *shared_deity_moods[QMAJIK_DEITY_MOOD_COUNT] = {
    mood_angry, mood_irate, mood_concerned,
    mood_noncommittal, mood_pleased, mood_exalted
};

char prayer_odin_name[] = "Odin";
char prayer_zeus_name[] = "Zeus";
char prayer_freya_name[] = "Freya";
char prayer_crom_name[] = "Crom";
char prayer_gaia_name[] = "Gaia";
char prayer_frigga_name[] = "Frigga";
char prayer_apollo_name[] = "Apollo";
char prayer_mars_name[] = "Mars";
char prayer_loki_name[] = "Loki";

char mood_angry[] = " angry";
char mood_irate[] = " irate";
char mood_concerned[] = " concerned about your lack of piety";
char mood_noncommittal[] = " noncommittal";
char mood_pleased[] = " mostly pleased";
char mood_exalted[] = " exalted";

char event_first_warning[] = "your god is in effect";
char event_first_detail[] = "your god is not in effect";
char event_actor_message[] = " is";
char event_happens_message[] = "a voice booms:";
char event_second_warning[] =
    "YOU HAVE OFFENDED ME FOR THE LAST TIME!!!!";
char event_third_warning[] = "I HEAR YOU, OH PIOUS SOUL";
char event_fourth_warning[] = "you can see again!";
char event_fifth_warning[] = "YOU ARE GRANTED A BOON!!";
char event_sixth_warning[] = "TAKE THE TREASURE I GRANT THEE!";
char event_seventh_warning[] = "...and, from out of nowhere,...";
char event_spawn_warning[] = "MY MINION WILL CRUSH YOUR LIFE!!!";

static char prayer_prefix[] = "you kneel and pray to ";
static char control_suffix[] = " was in control over the world";
static char favor_join[] = " was";
static char sacrifice_prefix[] = "sacrifice an item to ";
static char sacrifice_prompt_suffix[] = "? (y/n)";
static char sacrifice_cursed[] = "A POX ON YOU!!!";
static char sacrifice_vanished[] =
    "the item vanished with a puff of blue smoke";
static char sacrifice_low_value[] = "(a very low value...)";

char deity_message_prefix[] = "the ";
char deity_message_suffix[] = " is praying to ";

#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif

#include "spawn.c"
#include "evtick.c"
#undef creatures
#undef screen_cells
#undef hero
#undef dungeon_level
#undef event_queue
#undef event_output_buffer
#include "praycmd.c"

#define odin_name prayer_odin_name
#define zeus_name prayer_zeus_name
#define freya_name prayer_freya_name
#define crom_name prayer_crom_name
#define gaia_name prayer_gaia_name
#define frigga_name prayer_frigga_name
#define apollo_name prayer_apollo_name
#define mars_name prayer_mars_name
#define loki_name prayer_loki_name
#include "deity.c"
#undef loki_name
#undef mars_name
#undef apollo_name
#undef frigga_name
#undef gaia_name
#undef crom_name
#undef freya_name
#undef zeus_name
#undef odin_name


#define QMAJIK_PART QMAJIK_PART_PRIMARY
#include "clock.c"
#undef QMAJIK_PART

#include "transfrm.c"
#include "sleeps.c"

#define QMAJIK_PART QMAJIK_PART_SECONDARY
#include "clock.c"
#undef QMAJIK_PART
