#include "gstate.h"
/* Experience-level draining and player-stat loss recovered from MAJIK.EXE. */

/* Stats block, 28 bytes at creature+0x14 (catalog 4). The drains pair
   each working stat (+0x00..) with its base copy (+0x06..): weaker
   hits 0/6, clumsier 1/7, feeble 2/8, stupider 3/9, foolish 4/10. */
struct drain_statistics {
    unsigned char strength;             /* +0x00 the six working stats */
    unsigned char dexterity;
    unsigned char constitution;
    unsigned char intelligence;
    unsigned char wisdom;
    unsigned char sixth_stat;           /* +0x05 never drained here */
    unsigned char base_strength;        /* +0x06 the six base stats */
    unsigned char base_dexterity;
    unsigned char base_constitution;
    unsigned char base_intelligence;
    unsigned char base_wisdom;
    unsigned char base_sixth_stat;
    unsigned char to_hit;               /* +0x0c seventh stat: to-hit */
    char damage;                        /* +0x0d eighth stat: damage */
    int maximum_health;                 /* +0x0e the hit-point pair's maximum */
    int health;                         /* +0x10 current hit points */
    unsigned char mana;                 /* +0x12 drained with "you lose some mana!";
                                           the shims read this pair as morale */
    char panel_mana;                    /* +0x13 the byte the panel's Mana line
                                           shows (catalog 4) */
    unsigned long experience;           /* +0x14 */
};

/* Creature record view (catalog 3). */
struct drain_actor {
    struct drain_actor far *next;
    struct drain_actor far *previous;
    void far *effects;                  /* +0x08 */
    void far *owner;                    /* +0x0c */
    void far *quarry;                   /* +0x10 */
    struct drain_statistics far *statistics;  /* +0x14 */
    void far *spare_pointer_a;          /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                    /* +0x1c */
    void far *spare_pointer_b;          /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 */
    unsigned char variant;              /* +0x26 the hero's variant byte is his
                                           character class */
    char kind_index;                    /* +0x27 */
    unsigned char level;                /* +0x28 */
};

/* The draining effect; only its magnitude word at +0x12 is read. */
struct drain_source {
    struct drain_source far *next;
    struct drain_source far *previous;
    int kind;
    int handler;
    int flags;
    int tag;
    int strength;
    int magnitude;                      /* +0x12 drain strength */
};

/* Game-state view (catalog 11). */
struct drain_shared_state {
    char game_state_head[0x135];
    struct drain_actor far *acting_creature;  /* +0x135 the draining monster */
    int message_line;                         /* +0x139 */
    void far *screen_cells;                   /* +0x13b */
    void far *creature_list;                  /* +0x13f */
    struct drain_actor far *hero;             /* +0x143 the hero pointer */
};

#define drain_shared \
    (*(struct drain_shared_state *)QMAJIK_GAME_DATA_BASE)
#ifdef QMAJIK_NATIVE_DATA_C0F48_EXTERNAL
extern unsigned char far nd004;
#define experience_thresholds \
    ((unsigned long far *)(&nd004 + 13626))
#else
extern unsigned long far experience_thresholds[];
#endif
extern char far shared_message_buffer[];
#define drain_message_buffer shared_message_buffer

extern int play_sound_effect();
extern char far *describe_related_owner();
extern int sprintf();
extern int write_message_line();
extern int resolve_actor_attack(struct drain_actor far *actor,
                                struct drain_actor far *target);
extern void destroy_actor();
extern int random_below(int limit);
extern void draw_level(struct drain_actor far *actor);
extern int refresh_creature_panel();
extern void draw_experience(struct drain_actor far *actor);

static char drain_attack_format[] = "the %s leans closer!";
static char drain_player_message[] = "your life force fades!";
static char lost_level_message[] = "You lose an experience level!";
static char lost_mana_message[] = "you lose some mana!";
static char weaker_message[] = "you feel weaker!";
static char stupider_message[] = "you feel stupider!";
static char foolish_message[] = "you feel foolish!";
static char clumsier_message[] = "you feel clumsier!";
static char feeble_message[] = "you feel feeble";

/* The acting monster drains experience from its victim (transferring
   the loss to itself), then walks the victim down through every level
   its remaining experience no longer covers -- each lost level costing
   the hero mana (rolled on wisdom for the caster classes, otherwise on
   intelligence), a slice of maximum health rolled on constitution, and
   class-dependent 30% chances of losing a stat pair. Per-class
   thresholds double each level, clamped to +0x40000 a step. */
int drain_experience_level(struct drain_actor far *actor,
                           struct drain_source far *source)
{
    int finished;
    unsigned long threshold;
    register int class_number;
    register int chance;

    play_sound_effect(12);
    sprintf(drain_message_buffer, drain_attack_format,
            describe_related_owner(drain_shared.acting_creature));
    write_message_line(drain_message_buffer);

    if (resolve_actor_attack(drain_shared.acting_creature, actor) == 0)
        return 1;

    if (drain_shared.hero == actor)
        write_message_line(drain_player_message);

    threshold = actor->statistics->experience -
                (source->magnitude / 10 + 1) * 1000;
    drain_shared.acting_creature->statistics->experience +=
        actor->statistics->experience - threshold;
    /* threshold is unsigned long here, exactly as recovered. */
    if (threshold < 0L) {
        destroy_actor(actor);
        return 1;
    }
    actor->statistics->experience = threshold;

    finished = 0;
    class_number = actor->variant;
    while (finished == 0) {
        if (actor->level == 1) {
            threshold = 0L;
        } else {
            threshold = experience_thresholds[class_number];
            for (chance = 0; chance < actor->level - 2; ++chance) {
                if (threshold < 0x40000L)
                    threshold += threshold;
                else
                    threshold += 0x40000L;
            }
        }

        if (actor->statistics->experience < threshold) {
            --actor->level;
            if (drain_shared.hero == actor) {
                write_message_line(lost_level_message);
                write_message_line(lost_mana_message);

                /* Caster classes roll the mana loss on wisdom. */
                if (class_number == 0x0c || class_number == 0x0e ||
                    class_number == 0x0f || class_number == 6 ||
                    class_number == 0x14) {
                    actor->statistics->mana -=
                        random_below(
                            actor->statistics->wisdom) /
                            3 + 1;
                } else {
                    actor->statistics->mana -=
                        random_below(
                            actor->statistics->intelligence) /
                            3 + 1;
                }

                if ((class_number == 1 || class_number == 0x15 ||
                     class_number == 4 || class_number == 5 ||
                     class_number == 3 || class_number == 0x0d ||
                     class_number == 0x0f || class_number == 6) &&
                    random_below(20) < 6) {
                    write_message_line(weaker_message);
                    --actor->statistics->strength;
                    --actor->statistics->base_strength;
                }

                if ((class_number == 2 || class_number == 7 ||
                     class_number == 8 || class_number == 9 ||
                     class_number == 3 || class_number == 0x15) &&
                    random_below(20) < 6) {
                    write_message_line(stupider_message);
                    --actor->statistics->intelligence;
                    --actor->statistics->base_intelligence;
                }

                if ((class_number == 0x0c || class_number == 0x0e ||
                     class_number == 0x0f || class_number == 6 ||
                     class_number == 0x14) &&
                    random_below(20) < 6) {
                    write_message_line(foolish_message);
                    --actor->statistics->wisdom;
                    --actor->statistics->base_wisdom;
                }

                if ((class_number == 6 || class_number == 0x0b ||
                     class_number == 5 || class_number == 0x0d) &&
                    random_below(20) < 6) {
                    write_message_line(clumsier_message);
                    --actor->statistics->dexterity;
                    --actor->statistics->base_dexterity;
                }

                actor->statistics->maximum_health -=
                    random_below(
                        actor->statistics->constitution) /
                    3;

                if (class_number == 1 || class_number == 0x15 ||
                    class_number == 4 || class_number == 5 ||
                    class_number == 3 || class_number == 0x0d ||
                    class_number == 0x0f || class_number == 6)
                    chance = 6;
                else
                    chance = 3;

                if (random_below(20) < chance) {
                    write_message_line(feeble_message);
                    --actor->statistics->constitution;
                    --actor->statistics->base_constitution;
                }

                draw_level(actor);
                refresh_creature_panel(actor);
            }
        } else {
            finished = 1;
        }
    }

    if (drain_shared.hero == actor)
        draw_experience(actor);
    return 1;
}
