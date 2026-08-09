#include <string.h>

#include "gstate.h"

int clear_blindness_status(qmajik_actor far *actor);
int drain_aura_bearer(qmajik_actor far *actor,
                      qmajik_effect_record far *effect);

qmajik_game_state_record shared_game_state;
char shared_message_buffer[512];

static char messages[8][96];
static int message_count;
static int destroyed_count;

int write_message_line(char far *text)
{
    strcpy(messages[message_count], text);
    ++message_count;
    return 0;
}

int qmajik_far_strcat(char far *destination, char far *source)
{
    strcat(destination, source);
    return 0;
}

void far *find_record_by_kind(qmajik_effect_record far *record, int kind)
{
    while (record != 0) {
        if (record->kind == kind)
            return record;
        record = record->next;
    }
    return 0;
}

int destroy_actor(qmajik_actor far *actor)
{
    (void)actor;
    ++destroyed_count;
    return 0;
}

qmajik_host_int main(void)
{
    qmajik_actor hero;
    qmajik_actor monster;
    qmajik_actor_stats hero_stats;
    qmajik_actor_stats monster_stats;
    qmajik_effect_record aura;
    qmajik_effect_record selector;

    memset(&shared_game_state, 0, sizeof(shared_game_state));
    memset(&hero, 0, sizeof(hero));
    memset(&monster, 0, sizeof(monster));
    memset(&hero_stats, 0, sizeof(hero_stats));
    memset(&monster_stats, 0, sizeof(monster_stats));
    memset(&aura, 0, sizeof(aura));
    memset(&selector, 0, sizeof(selector));
    hero.stats = &hero_stats;
    monster.stats = &monster_stats;
    shared_game_state.hero = &hero;
    shared_game_state.focus_actor = &hero;

    hero.modes = QMAJIK_CREATURE_CANNOT_SEE;
    if (clear_blindness_status(&hero) != 1 || hero.modes != 0 ||
        strcmp(messages[0], "you can see again!") != 0)
        return 1;
    if (clear_blindness_status(&hero) != 0 ||
        strcmp(messages[1], "you were not blind!") != 0)
        return 2;
    monster.modes = QMAJIK_CREATURE_CANNOT_SEE;
    if (clear_blindness_status(&monster) != 1 || monster.modes != 0 ||
        strcmp(messages[2], "the monster can see again") != 0)
        return 3;

    aura.kind = 125;
    monster.effects = &aura;
    monster.stats->hit_points = 12;
    selector.kind = 62;
    if (drain_aura_bearer(&monster, &selector) != 0 ||
        monster.stats->hit_points != 9 ||
        strcmp(messages[3],
               "the monster screams in rage at the holyness") != 0)
        return 4;

    shared_game_state.focus_actor = &monster;
    monster.stats->hit_points = -1;
    if (drain_aura_bearer(&monster, &selector) != 1 ||
        destroyed_count != 1 ||
        strcmp(messages[4], "it is banished!") != 0)
        return 5;
    return 0;
}
