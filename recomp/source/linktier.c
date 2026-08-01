/* Actor linked-target tier calculation recovered from MAJIK.EXE. */

struct actor_stats {
    char unused_00[6];
    unsigned char first_rank;
    unsigned char second_rank;
};

struct linked_target {
    char unused_00[0x0c];
    unsigned char value;
};

struct target_links {
    struct linked_target far *primary;
    struct linked_target far *secondary;
};

struct actor_record {
    char unused_00[0x14];
    struct actor_stats far *stats;
    char unused_18[4];
    struct target_links far *targets;
};

extern int actor_rank_value(struct actor_record far *actor, int property,
                            int rank);

int compute_actor_link_tier(struct actor_record far *actor)
{
    int score;
    int divisor;
    struct linked_target far *target;
    register int tier;
    register int target_value;

    score = actor_rank_value(actor, 0x41e, actor->stats->second_rank);
    if (score < 11)
        tier = 1;
    else if (score < 18)
        tier = 2;
    else if (score < 25)
        tier = 3;
    else if (score < 32)
        tier = 4;
    else
        tier = 5;

    target_value = 0;
    if (actor->targets != 0) {
        if (actor->targets->primary != 0) {
            target = actor->targets->primary;
            target_value = target->value;
            if (target_value <= 0)
                target_value = 10;
        }
        if (actor->targets->secondary != 0) {
            if (actor->targets->secondary != actor->targets->primary) {
                target = actor->targets->secondary;
                target_value = target->value;
                if (target_value <= 0)
                    target_value = 10;
            }
        }
    }

    divisor = actor_rank_value(actor, 0x406, actor->stats->first_rank);
    if (target_value * 2 / divisor == 0)
        ++tier;
    if (target_value / divisor == 2)
        --tier;
    if (target_value / divisor > 2)
        tier = 1;
    tier = tier <= 0 ? 1 : tier;
    return tier;
}
