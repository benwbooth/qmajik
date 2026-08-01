/* Two-potion mixing recovered from MAJIK.EXE. */

struct mixed_potion_effect {
    char unused_00[0x12];
    int strength;
};

struct mixed_potion {
    char unused_00[0x14];
    struct mixed_potion_effect far *effects;
};

struct potion_pair {
    struct mixed_potion far *first;
    struct mixed_potion far *second;
};

struct potion_mixer_statistics {
    char unused_00[0x10];
    int health;
};

struct potion_mixer {
    char unused_00[0x14];
    struct potion_mixer_statistics far *statistics;
    char unused_18[4];
    struct potion_pair far *potions;
    char unused_20[4];
    int progress;
    char unused_26[2];
    unsigned char rank;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
    char unused_2d[3];
    unsigned char flags;
};

struct potion_mix_shared_state {
    char unused_0000[0x143];
    struct potion_mixer far *focus_actor;
};

extern struct potion_mix_shared_state potion_mix_shared;
extern char far *potion_mix_blocked_message;
extern void display_potion_mix_message(char far *message);
extern struct mixed_potion_effect far *find_mixed_potion_effect(
    struct mixed_potion_effect far *effect, int kind);
extern void select_potion_mix_mode(int mode);
extern int potion_mix_progress_reward(struct potion_mixer far *actor);
extern int random_below(int limit);
extern void defeat_potion_mixer(struct potion_mixer far *actor);
extern void remove_mixed_potion(int row, int column,
                                struct mixed_potion far *potion);
extern void release_mixed_potion(struct mixed_potion far *potion,
                                 long amount);
extern struct mixed_potion far *create_mixed_potion(
    int first, int second, int third, int fourth, int fifth, int sixth);

static char two_potions_required[] = "you must have two potions!";
static char mixing_message[] = "you mix the potions together";
static char incantation_message[] =
    "you mutter several arcane incantations...";
static char incantation_words[] = "...XOTLY...ZORAMAFUS...DANEEN!";
static char rumbling_message[] = "you hear a rumbling sound...";
static char potion_explosion_message[] = "the potions explode!";

int mix_carried_potions(struct potion_mixer far *actor)
{
    struct mixed_potion far *first;
    struct mixed_potion far *second;
    struct mixed_potion_effect far *first_effect;
    struct mixed_potion_effect far *second_effect;

    if (potion_mix_shared.focus_actor != actor)
        return 0;
    if ((actor->flags & 4) != 0) {
        display_potion_mix_message(potion_mix_blocked_message);
        return 0;
    }

    first = actor->potions->first;
    second = actor->potions->second;
    if (first == 0 || second == 0 ||
        (first_effect = find_mixed_potion_effect(
             first->effects, 0x41c)) == 0 ||
        (second_effect = find_mixed_potion_effect(
             second->effects, 0x41c)) == 0) {
        display_potion_mix_message(two_potions_required);
        return 0;
    }

    display_potion_mix_message(mixing_message);
    display_potion_mix_message(incantation_message);
    display_potion_mix_message(incantation_words);
    select_potion_mix_mode(7);
    actor->progress += potion_mix_progress_reward(actor) * 3;

    if (actor->rank / 3 + actor->rank <= first_effect->strength ||
        actor->rank / 3 + actor->rank <= second_effect->strength) {
        display_potion_mix_message(rumbling_message);
        select_potion_mix_mode(14);
        display_potion_mix_message(potion_explosion_message);
        actor->statistics->health -= random_below(6);
        if (actor->statistics->health < 0) {
            defeat_potion_mixer(actor);
            return 0;
        }
    } else {
        actor->potions->first = 0;
        remove_mixed_potion(actor->row, actor->column, first);
        release_mixed_potion(first, 1L);
        actor->potions->second = 0;
        remove_mixed_potion(actor->row, actor->column, second);
        release_mixed_potion(second, 1L);
        first = create_mixed_potion(
            1, 0x0e, -1, actor->rank + 1, -1, -1);
        actor->potions->first = first;
    }
    return 1;
}
