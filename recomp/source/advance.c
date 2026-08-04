/* Actor advancement and randomized stat growth recovered from MAJIK.EXE. */

/*
 * The 28-byte creature stats block (recomp/NAMING.md), with the six
 * stats identified by the level-up messages below: stronger/nimbler/
 * sturdier/smarter/wiser name slots 0..4; the sixth stays undetermined.
 */
struct advancement_stats {
    unsigned char strength;             /* +0x00: working copies... */
    unsigned char agility;              /* +0x01 */
    unsigned char constitution;         /* +0x02 */
    unsigned char intelligence;         /* +0x03 */
    unsigned char wisdom;               /* +0x04 */
    unsigned char sixth_stat;           /* +0x05: sixth stat, identity undetermined */
    unsigned char base_strength;        /* +0x06: ...over the six base stats */
    unsigned char base_agility;         /* +0x07 */
    unsigned char base_constitution;    /* +0x08 */
    unsigned char base_intelligence;    /* +0x09 */
    unsigned char base_wisdom;          /* +0x0a */
    unsigned char base_sixth_stat;      /* +0x0b */
    unsigned char to_hit;               /* +0x0c: seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d: eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
    unsigned char morale;               /* +0x12: morale/mana pair; the "more mana" line raises it */
    unsigned char mana;                 /* +0x13: the panel's Mana line */
    unsigned long experience;           /* +0x14 */
};

/* Partial creature-record view (recomp/NAMING.md). */
struct advancement_actor {
    struct advancement_actor far *next; /* +0x00 */
    struct advancement_actor far *previous; /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    void far *leader;                   /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct advancement_stats far *stats;/* +0x14: the stats block above */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char character_class;      /* +0x26: variant byte; the hero's class row below */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define advancement_requirements (*(unsigned long near (*)[22])((unsigned char near *)&nd004 + 13626))
#else
unsigned long advancement_requirements[22];
#endif
extern int random_below(int limit);
extern int play_sound_effect(int effect);
extern int write_message_line(char far *message);
extern void draw_level(struct advancement_actor far *actor);
extern void refresh_creature_panel(struct advancement_actor far *actor);

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define advancement_message_1 ((char near *)&nd004 + 16871)
#define advancement_message_2 ((char near *)&nd004 + 16895)
#define advancement_message_3 ((char near *)&nd004 + 16914)
#define advancement_message_4 ((char near *)&nd004 + 16933)
#define advancement_message_5 ((char near *)&nd004 + 16951)
#define advancement_message_6 ((char near *)&nd004 + 16967)
#define advancement_message_7 ((char near *)&nd004 + 16985)
#define advancement_message_8 ((char near *)&nd004 + 17010)
#else
char advancement_message_1[] = "advancement";
char advancement_message_2[] = "you get more mana!";
char advancement_message_3[] = "you feel stronger!";
char advancement_message_4[] = "you feel smarter!";
char advancement_message_5[] = "you feel wiser!";
char advancement_message_6[] = "you feel nimbler!";
char advancement_message_7[] = "ability";
char advancement_message_8[] = "you feel sturdier";
#endif

/* Levels the actor up while its experience clears the threshold: the
   class's base requirement doubles for each level already held (each
   step saturating at +0x40000), capped at level 30.  Every level grants
   morale (from wisdom for classes 12/14/15/6/20, else intelligence) and
   hit points (from constitution), and class-dependent 6-in-20 rolls may
   raise strength, intelligence, wisdom, or agility; constitution rises
   on 6-in-20 for the strength classes, else 3-in-20.  Raising a stat
   bumps both the working copy and the base.  Redraws the level line and
   reruns the stage machinery after each gain. */
int advance_actor_level(struct advancement_actor far *actor)
{
    int done;
    unsigned long requirement;
    register int character_class;
    register int index;

    done = 0;
    character_class = actor->character_class;
    while (done == 0) {
        requirement = advancement_requirements[character_class];
        for (index = 0; index < actor->level - 1; ++index) {
            if (requirement < 0x40000UL)
                requirement += requirement;
            else
                requirement += 0x40000UL;
        }

        if (requirement <= actor->stats->experience) {
            if (actor->level >= 30)
                return 0;
            actor->level++;
            play_sound_effect(8);
            write_message_line(advancement_message_1);
            write_message_line(advancement_message_2);

            if (character_class == 12 || character_class == 14 ||
                character_class == 15 ||
                character_class == 6 || character_class == 20)
                actor->stats->morale +=
                    random_below(actor->stats->wisdom) / 3 + 2;
            else
                actor->stats->morale +=
                    random_below(actor->stats->intelligence) / 3 + 2;

            if ((character_class == 1 || character_class == 21 ||
                 character_class == 4 || character_class == 5 ||
                 character_class == 3 || character_class == 13 ||
                 character_class == 15 || character_class == 6) &&
                random_below(20) < 6) {
                write_message_line(advancement_message_3);
                actor->stats->strength++;
                actor->stats->base_strength++;
            }

            if ((character_class == 2 || character_class == 7 ||
                 character_class == 8 || character_class == 9 ||
                 character_class == 3 || character_class == 21 ||
                 character_class == 20) &&
                random_below(20) < 6) {
                write_message_line(advancement_message_4);
                actor->stats->intelligence++;
                actor->stats->base_intelligence++;
            }

            if ((character_class == 12 || character_class == 14 ||
                 character_class == 15 ||
                 character_class == 6 || character_class == 20) &&
                random_below(20) < 6) {
                write_message_line(advancement_message_5);
                actor->stats->wisdom++;
                actor->stats->base_wisdom++;
            }

            if ((character_class == 6 || character_class == 11 ||
                 character_class == 5 || character_class == 13) &&
                random_below(20) < 6) {
                write_message_line(advancement_message_6);
                actor->stats->agility++;
                actor->stats->base_agility++;
            }

            actor->stats->maximum_hit_points +=
                random_below(actor->stats->constitution) / 3 + 3;
            write_message_line(advancement_message_7);

            if (character_class == 1 || character_class == 21 ||
                character_class == 4 || character_class == 5 ||
                character_class == 3 || character_class == 13 ||
                character_class == 15 || character_class == 6)
                index = 6;
            else
                index = 3;
            if (random_below(20) < index) {
                write_message_line(advancement_message_8);
                actor->stats->constitution++;
                actor->stats->base_constitution++;
            }

            draw_level(actor);
            refresh_creature_panel(actor);
        } else {
            done = 1;
        }
    }
    return 0;
}
