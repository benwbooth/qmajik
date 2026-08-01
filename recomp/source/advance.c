/* Actor advancement and randomized stat growth recovered from MAJIK.EXE. */

struct advancement_stats {
    unsigned char attribute_0;
    unsigned char attribute_1;
    unsigned char attribute_2;
    unsigned char attribute_3;
    unsigned char attribute_4;
    unsigned char unused_05;
    unsigned char growth_0;
    unsigned char growth_1;
    unsigned char growth_2;
    unsigned char growth_3;
    unsigned char growth_4;
    char unused_0b[3];
    int capacity;
    char unused_10[2];
    unsigned char primary_growth;
    unsigned char unused_13;
    unsigned long experience;
};

struct advancement_actor {
    char unused_00[0x14];
    struct advancement_stats far *stats;
    char unused_18[0x0e];
    unsigned char kind;
    unsigned char unused_27;
    unsigned char level;
};

unsigned long advancement_requirements[22];
extern int advancement_random(int limit);
extern void advancement_wait(int ticks);
extern void show_advancement_message(char far *message);
extern void refresh_advanced_actor(struct advancement_actor far *actor);
extern void finish_actor_advancement(struct advancement_actor far *actor);

char advancement_message_1[] = "advancement";
char advancement_message_2[] = "experience";
char advancement_message_3[] = "strength";
char advancement_message_4[] = "speed";
char advancement_message_5[] = "agility";
char advancement_message_6[] = "power";
char advancement_message_7[] = "ability";

int advance_actor_level(struct advancement_actor far *actor)
{
    int done;
    unsigned long requirement;
    register int kind;
    register int index;

    done = 0;
    kind = actor->kind;
    while (done == 0) {
        requirement = advancement_requirements[kind];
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
            advancement_wait(8);
            show_advancement_message(advancement_message_1);
            show_advancement_message(advancement_message_2);

            if (kind == 12 || kind == 14 || kind == 15 ||
                kind == 6 || kind == 20)
                actor->stats->primary_growth +=
                    advancement_random(actor->stats->attribute_4) / 3 + 2;
            else
                actor->stats->primary_growth +=
                    advancement_random(actor->stats->attribute_3) / 3 + 2;

            if ((kind == 1 || kind == 21 || kind == 4 || kind == 5 ||
                 kind == 3 || kind == 13 || kind == 15 || kind == 6) &&
                advancement_random(20) < 6) {
                show_advancement_message(advancement_message_3);
                actor->stats->attribute_0++;
                actor->stats->growth_0++;
            }

            if ((kind == 2 || kind == 7 || kind == 8 || kind == 9 ||
                 kind == 3 || kind == 21 || kind == 20) &&
                advancement_random(20) < 6) {
                show_advancement_message(advancement_message_4);
                actor->stats->attribute_3++;
                actor->stats->growth_3++;
            }

            if ((kind == 12 || kind == 14 || kind == 15 ||
                 kind == 6 || kind == 20) &&
                advancement_random(20) < 6) {
                show_advancement_message(advancement_message_5);
                actor->stats->attribute_4++;
                actor->stats->growth_4++;
            }

            if ((kind == 6 || kind == 11 || kind == 5 || kind == 13) &&
                advancement_random(20) < 6) {
                show_advancement_message(advancement_message_6);
                actor->stats->attribute_1++;
                actor->stats->growth_1++;
            }

            actor->stats->capacity +=
                advancement_random(actor->stats->attribute_2) / 3 + 3;
            show_advancement_message(advancement_message_7);

            if (kind == 1 || kind == 21 || kind == 4 || kind == 5 ||
                kind == 3 || kind == 13 || kind == 15 || kind == 6)
                index = 6;
            else
                index = 3;
            if (advancement_random(20) < index) {
                show_advancement_message(advancement_message_1);
                actor->stats->attribute_2++;
                actor->stats->growth_2++;
            }

            refresh_advanced_actor(actor);
            finish_actor_advancement(actor);
        } else {
            done = 1;
        }
    }
    return 0;
}
