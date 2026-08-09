#include <string.h>

#include "gstate.h"

int set_record_state(qmajik_actor far *record, int mode);
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int add_scaled_charge(qmajik_actor far *actor,
                      qmajik_effect_record far *effect);

qmajik_game_state_record shared_game_state;
char shared_message_buffer[512];

static char message[96];
static int message_count;

int write_message_line(char far *text)
{
    strcpy(message, text);
    ++message_count;
    return 0;
}

qmajik_host_int main(void)
{
    qmajik_actor hero;
    qmajik_actor monster;
    qmajik_actor_stats hero_stats;
    qmajik_effect_record charge;

    memset(&shared_game_state, 0, sizeof(shared_game_state));
    memset(&hero, 0, sizeof(hero));
    memset(&monster, 0, sizeof(monster));
    memset(&hero_stats, 0, sizeof(hero_stats));
    memset(&charge, 0, sizeof(charge));
    hero.stats = &hero_stats;
    shared_game_state.hero = &hero;

    hero.state_flags = 7;
    if (set_record_state(&hero, QMAJIK_CREATURE_ASLEEP) != 0 ||
        (hero.state_flags & 7) != QMAJIK_CREATURE_ASLEEP)
        return 1;
    if (set_record_state(&hero, QMAJIK_CREATURE_CASTING) != 0 ||
        (hero.state_flags & 7) != QMAJIK_CREATURE_CASTING)
        return 2;

    hero.modes = 0xff;
    if (clear_other_flags(&hero, 0x41) != 1 || hero.modes != 0xbe)
        return 3;
    monster.state_flags = QMAJIK_CREATURE_GONE;
    monster.modes = 0xff;
    if (clear_other_flags(&monster, 0xff) != 1 || monster.modes != 0xff)
        return 4;

    hero_stats.maximum_mana = 60;
    hero_stats.mana = 20;
    charge.magnitude = 15;
    if (add_scaled_charge(&hero, &charge) != 0 || hero_stats.mana != 50 ||
        message_count != 1 || strcmp(message, "your magical energies swell") != 0)
        return 5;
    charge.magnitude = 30;
    if (add_scaled_charge(&hero, &charge) != 0 || hero_stats.mana != 60)
        return 6;
    return 0;
}
