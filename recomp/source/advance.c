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

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define advancement_requirements (*(unsigned long near (*)[22])((unsigned char near *)&nd004 + 13626))
#else
unsigned long advancement_requirements[22];
#endif
extern int random_below(int limit);
extern int play_sound_effect(int effect);
extern int write_message_line(char far *message);
extern void draw_level(struct advancement_actor far *actor);
extern void process_all_stages(struct advancement_actor far *actor);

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
            play_sound_effect(8);
            write_message_line(advancement_message_1);
            write_message_line(advancement_message_2);

            if (kind == 12 || kind == 14 || kind == 15 ||
                kind == 6 || kind == 20)
                actor->stats->primary_growth +=
                    random_below(actor->stats->attribute_4) / 3 + 2;
            else
                actor->stats->primary_growth +=
                    random_below(actor->stats->attribute_3) / 3 + 2;

            if ((kind == 1 || kind == 21 || kind == 4 || kind == 5 ||
                 kind == 3 || kind == 13 || kind == 15 || kind == 6) &&
                random_below(20) < 6) {
                write_message_line(advancement_message_3);
                actor->stats->attribute_0++;
                actor->stats->growth_0++;
            }

            if ((kind == 2 || kind == 7 || kind == 8 || kind == 9 ||
                 kind == 3 || kind == 21 || kind == 20) &&
                random_below(20) < 6) {
                write_message_line(advancement_message_4);
                actor->stats->attribute_3++;
                actor->stats->growth_3++;
            }

            if ((kind == 12 || kind == 14 || kind == 15 ||
                 kind == 6 || kind == 20) &&
                random_below(20) < 6) {
                write_message_line(advancement_message_5);
                actor->stats->attribute_4++;
                actor->stats->growth_4++;
            }

            if ((kind == 6 || kind == 11 || kind == 5 || kind == 13) &&
                random_below(20) < 6) {
                write_message_line(advancement_message_6);
                actor->stats->attribute_1++;
                actor->stats->growth_1++;
            }

            actor->stats->capacity +=
                random_below(actor->stats->attribute_2) / 3 + 3;
            write_message_line(advancement_message_7);

            if (kind == 1 || kind == 21 || kind == 4 || kind == 5 ||
                kind == 3 || kind == 13 || kind == 15 || kind == 6)
                index = 6;
            else
                index = 3;
            if (random_below(20) < index) {
                write_message_line(advancement_message_8);
                actor->stats->attribute_2++;
                actor->stats->growth_2++;
            }

            draw_level(actor);
            process_all_stages(actor);
        } else {
            done = 1;
        }
    }
    return 0;
}
