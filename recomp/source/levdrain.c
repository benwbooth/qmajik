/* Experience-level draining and player-stat loss recovered from MAJIK.EXE. */

struct drain_statistics {
    unsigned char attributes[0x0d];
    char unused_0d;
    int maximum_health;
    int health;
    unsigned char mana;
    char unused_13;
    unsigned long experience;
};

struct drain_actor {
    char unused_00[0x14];
    struct drain_statistics far *statistics;
    char unused_18[0x0e];
    unsigned char class_number;
    char unused_27;
    unsigned char level;
};

struct drain_source {
    char unused_00[0x12];
    int amount;
};

struct drain_shared_state {
    char unused_0000[0x135];
    struct drain_actor far *current_actor;
    char unused_0139[0x0a];
    struct drain_actor far *player_actor;
};

extern struct drain_shared_state drain_shared;
extern unsigned long far experience_thresholds[];
extern char far drain_message_buffer[];

extern void set_drain_message_delay(int delay);
extern char far *describe_drain_actor(struct drain_actor far *actor);
extern void format_drain_message(char far *destination,
                                 char far *format, ...);
extern void display_drain_message(char far *message);
extern int resolve_drain_attack(struct drain_actor far *actor,
                                struct drain_actor far *target);
extern void destroy_drained_actor(struct drain_actor far *actor);
extern int random_drain_value(int limit);
extern void recalculate_drained_actor(struct drain_actor far *actor);
extern void redraw_drained_actor(struct drain_actor far *actor);
extern void refresh_drained_player(struct drain_actor far *actor);

static char drain_attack_format[] = "the %s leans closer!";
static char drain_player_message[] = "your life force fades!";
static char lost_level_message[] = "You lose an experience level!";
static char lost_mana_message[] = "you lose some mana!";
static char weaker_message[] = "you feel weaker!";
static char stupider_message[] = "you feel stupider!";
static char foolish_message[] = "you feel foolish!";
static char clumsier_message[] = "you feel clumsier!";
static char feeble_message[] = "you feel feeble";

int drain_experience_level(struct drain_actor far *actor,
                           struct drain_source far *source)
{
    int finished;
    unsigned long threshold;
    register int class_number;
    register int chance;

    set_drain_message_delay(12);
    format_drain_message(drain_message_buffer, drain_attack_format,
                         describe_drain_actor(drain_shared.current_actor));
    display_drain_message(drain_message_buffer);

    if (resolve_drain_attack(drain_shared.current_actor, actor) == 0)
        return 1;

    if (drain_shared.player_actor == actor)
        display_drain_message(drain_player_message);

    threshold = actor->statistics->experience -
                (source->amount / 10 + 1) * 1000;
    drain_shared.current_actor->statistics->experience +=
        actor->statistics->experience - threshold;
    if (threshold < 0L) {
        destroy_drained_actor(actor);
        return 1;
    }
    actor->statistics->experience = threshold;

    finished = 0;
    class_number = actor->class_number;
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
            if (drain_shared.player_actor == actor) {
                display_drain_message(lost_level_message);
                display_drain_message(lost_mana_message);

                if (class_number == 0x0c || class_number == 0x0e ||
                    class_number == 0x0f || class_number == 6 ||
                    class_number == 0x14) {
                    actor->statistics->mana -=
                        random_drain_value(
                            actor->statistics->attributes[4]) /
                            3 + 1;
                } else {
                    actor->statistics->mana -=
                        random_drain_value(
                            actor->statistics->attributes[3]) /
                            3 + 1;
                }

                if ((class_number == 1 || class_number == 0x15 ||
                     class_number == 4 || class_number == 5 ||
                     class_number == 3 || class_number == 0x0d ||
                     class_number == 0x0f || class_number == 6) &&
                    random_drain_value(20) < 6) {
                    display_drain_message(weaker_message);
                    --actor->statistics->attributes[0];
                    --actor->statistics->attributes[6];
                }

                if ((class_number == 2 || class_number == 7 ||
                     class_number == 8 || class_number == 9 ||
                     class_number == 3 || class_number == 0x15) &&
                    random_drain_value(20) < 6) {
                    display_drain_message(stupider_message);
                    --actor->statistics->attributes[3];
                    --actor->statistics->attributes[9];
                }

                if ((class_number == 0x0c || class_number == 0x0e ||
                     class_number == 0x0f || class_number == 6 ||
                     class_number == 0x14) &&
                    random_drain_value(20) < 6) {
                    display_drain_message(foolish_message);
                    --actor->statistics->attributes[4];
                    --actor->statistics->attributes[0x0a];
                }

                if ((class_number == 6 || class_number == 0x0b ||
                     class_number == 5 || class_number == 0x0d) &&
                    random_drain_value(20) < 6) {
                    display_drain_message(clumsier_message);
                    --actor->statistics->attributes[1];
                    --actor->statistics->attributes[7];
                }

                actor->statistics->maximum_health -=
                    random_drain_value(
                        actor->statistics->attributes[2]) /
                    3;

                if (class_number == 1 || class_number == 0x15 ||
                    class_number == 4 || class_number == 5 ||
                    class_number == 3 || class_number == 0x0d ||
                    class_number == 0x0f || class_number == 6)
                    chance = 6;
                else
                    chance = 3;

                if (random_drain_value(20) < chance) {
                    display_drain_message(feeble_message);
                    --actor->statistics->attributes[2];
                    --actor->statistics->attributes[8];
                }

                recalculate_drained_actor(actor);
                redraw_drained_actor(actor);
            }
        } else {
            finished = 1;
        }
    }

    if (drain_shared.player_actor == actor)
        refresh_drained_player(actor);
    return 1;
}
