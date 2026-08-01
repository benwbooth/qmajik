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

extern struct collision_shared_state collision_shared;
extern void select_collision_mode(int mode);
extern void apply_collision_effect(struct collision_actor far *actor,
                                   int kind);
extern void display_collision_message(char far *message);
extern void interrupt_collision_spell(struct collision_actor far *actor,
                                      int mode);
extern struct collision_record far *find_collision_record(
    struct collision_record far *record, int kind);
extern int random_below(int limit);
extern void defeat_collision_actor(struct collision_actor far *actor);
extern void refresh_collision_actor(struct collision_actor far *actor);

static char monster_hits_player[] = "a monster flys into you";
static char spellcast_interrupted[] = "the spellcast is interrupted";
static char player_hits_monster[] = "you fly into a monster";

int resolve_actor_collision(struct collision_actor far *first,
                            struct collision_actor far *second)
{
    select_collision_mode(2);
    apply_collision_effect(second, 0x405);
    apply_collision_effect(first, 0x402);

    if (collision_shared.focus_actor == second) {
        display_collision_message(monster_hits_player);
        if ((second->flags & 4) != 0) {
            interrupt_collision_spell(second, 1);
            display_collision_message(spellcast_interrupted);
        }
    }
    if (collision_shared.focus_actor == first)
        display_collision_message(player_hits_monster);

    if ((first->link == 0 || second->link == 0) &&
        (first->link != 0 || second->link != 0 ||
         collision_shared.focus_actor == second ||
         collision_shared.focus_actor == first) &&
        (first->link == 0 || collision_shared.focus_actor != second)) {
        if (find_collision_record(first->records, 0x0b) != 0) {
            if (random_below(50) < 35) {
                second->statistics->health -=
                    random_below((first->power / 50) << 3);
                if (second->statistics->health < 0)
                    defeat_collision_actor(second);
            }
            if (random_below(50) < 19) {
                first->statistics->health -=
                    random_below((second->power / 50) << 2);
                if (first->statistics->health < 0)
                    defeat_collision_actor(first);
            }
        }
        if (collision_shared.focus_actor == second)
            refresh_collision_actor(second);
        if (collision_shared.focus_actor == first)
            refresh_collision_actor(first);
    }
    return 0;
}
