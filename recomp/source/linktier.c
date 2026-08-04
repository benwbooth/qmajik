/* Attack-speed tier from dexterity and held-item weight, recovered from
   MAJIK.EXE. */

/* 28-byte stats block view; base strength at +0x06 pairs with effect
   0x406, base dexterity at +0x07 with 0x41e (the status panel's order). */
struct actor_stats {
    unsigned char stat_copy[6];         /* +0x00 */
    unsigned char strength_base;        /* +0x06 */
    unsigned char dexterity_base;       /* +0x07 */
};

/* Item record view; only the grade byte at +0x0c is read. */
struct linked_target {
    char record_head[0x0c];
    unsigned char grade;                /* +0x0c: stands in for the item's heft */
};

/* The first two of the sixteen equipment slots (right and left hand). */
struct target_links {
    struct linked_target far *right_hand;
    struct linked_target far *left_hand;
};

/* Creature record view: stats block and equipment slots. */
struct actor_record {
    char record_head[0x14];
    struct actor_stats far *stats;      /* +0x14 */
    char pack_pointer[4];               /* +0x18 */
    struct target_links far *slots;     /* +0x1c */
};

/* Tier 1..5 from effective dexterity (breaks at 11/18/25/32), adjusted
   by the held item's grade against effective strength: one tier up when
   twice the grade is under the strength, one down when the grade is
   exactly double it, floored to tier 1 when heavier still. */
int compute_actor_link_tier(struct actor_record far *actor)
{
    int score;
    int divisor;
    struct linked_target far *held;
    register int tier;
    register int held_grade;

    score = total_actor_effect(actor, 0x41e, actor->stats->dexterity_base);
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

    held_grade = 0;
    if (actor->slots != 0) {
        if (actor->slots->right_hand != 0) {
            held = actor->slots->right_hand;
            held_grade = held->grade;
            if (held_grade <= 0)
                held_grade = 10;
        }
        if (actor->slots->left_hand != 0) {
            if (actor->slots->left_hand != actor->slots->right_hand) {
                held = actor->slots->left_hand;
                held_grade = held->grade;
                if (held_grade <= 0)
                    held_grade = 10;
            }
        }
    }

    divisor = total_actor_effect(actor, 0x406, actor->stats->strength_base);
    if (held_grade * 2 / divisor == 0)
        ++tier;
    if (held_grade / divisor == 2)
        --tier;
    if (held_grade / divisor > 2)
        tier = 1;
    tier = tier <= 0 ? 1 : tier;
    return tier;
}
