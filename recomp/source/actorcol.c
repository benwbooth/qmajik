#include "gstate.h"
/* Actor-on-actor collision resolution recovered from MAJIK.EXE. */

struct collision_record {
    char unused_00[8];
};

struct collision_statistics {
    char unused_00[0x10];
    int health;
};

struct collision_actor {
    char unused_00[8];
    struct collision_record far *records;
    struct collision_actor far *link;
    char unused_10[4];
    struct collision_statistics far *statistics;
    char unused_18[0x12];
    unsigned char power;
    char unused_2b[2];
    unsigned char flags;
};

struct collision_shared_state {
    char unused_0000[0x143];
    struct collision_actor far *focus_actor;
};

#define collision_shared \
    (*(struct collision_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int play_sound_effect();
extern int visit_owner_actions();
extern int write_message_line();
extern int select_record_mode();
extern void far * find_record_by_key_8();
extern int random_below();
extern void far * destroy_actor();
extern int draw_hit_points();

static char monster_hits_player[] = "a monster flys into you";
static char spellcast_interrupted[] = "the spellcast is interrupted";
static char player_hits_monster[] = "you fly into a monster";

int resolve_actor_collision(struct collision_actor far *first,
                            struct collision_actor far *second)
{
    play_sound_effect(2);
    visit_owner_actions(second, 0x405);
    visit_owner_actions(first, 0x402);

    if (collision_shared.focus_actor == second) {
        write_message_line(monster_hits_player);
        if ((second->flags & 4) != 0) {
            select_record_mode(second, 1);
            write_message_line(spellcast_interrupted);
        }
    }
    if (collision_shared.focus_actor == first)
        write_message_line(player_hits_monster);

    if ((first->link == 0 || second->link == 0) &&
        (first->link != 0 || second->link != 0 ||
         collision_shared.focus_actor == second ||
         collision_shared.focus_actor == first) &&
        (first->link == 0 || collision_shared.focus_actor != second)) {
        if (find_record_by_key_8(first->records, 0x0b) != 0) {
            if (random_below(50) < 35) {
                second->statistics->health -=
                    random_below((first->power / 50) << 3);
                if (second->statistics->health < 0)
                    destroy_actor(second);
            }
            if (random_below(50) < 19) {
                first->statistics->health -=
                    random_below((second->power / 50) << 2);
                if (first->statistics->health < 0)
                    destroy_actor(first);
            }
        }
        if (collision_shared.focus_actor == second)
            draw_hit_points(second);
        if (collision_shared.focus_actor == first)
            draw_hit_points(first);
    }
    return 0;
}
