/* Food consumption and hunger-state update recovered from MAJIK.EXE. */

struct feeding_item {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
    unsigned char effect_index;
    char unused_10[2];
    unsigned char variant;
    unsigned char group;
};

struct feeding_effect_definition {
    char unused_00[4];
    int hunger_change;
    char unused_06[27];
};

struct feeding_variant {
    char unused_00[5];
    struct feeding_effect_definition far *effects;
    char unused_09[2];
};

struct feeding_actor {
    char unused_00[8];
    void far *effects;
};

struct feeding_record {
    char unused_00[0x12];
    int amount;
};

struct feeding_map_cell {
    unsigned int object_group;
    unsigned int actor_group;
    char unused_04[4];
};

typedef struct feeding_map_cell feeding_map_row[50];

struct feeding_shared_state {
    char unused_0000[0x108];
    feeding_map_row far *map;
    char unused_010c[0x37];
    struct feeding_actor far *focus_actor;
};

extern struct feeding_shared_state feeding_shared;
extern struct feeding_actor far * far *feeding_actor_groups;
extern struct feeding_variant far * far feeding_variant_groups[];
extern struct feeding_record far *find_feeding_record(void far *head,
                                                       int kind);
extern void show_feeding_message(char far *message);
extern void select_feeding_mode(int mode);
extern int random_feeding_below(int limit);
extern void handle_feeding_death(struct feeding_actor far *actor);
extern struct feeding_record far *create_feeding_record(
    struct feeding_actor far *actor, int kind, int first,
    int amount, int type, int class_value);

static char player_less_hungry[] = "you are less hungry";
static char actor_less_hungry[] = "it is less hungry";
static char player_chokes[] = "you choke over your food";
static char actor_chokes[] = "it chokes over its food";
static char heimlich_message[] = "Who's Heimlich...?";
static char player_coughs[] = "you cough up the food";
static char actor_coughs[] = "it coughs up the food";
static char player_bloated[] = "you are bloated from self-indulgence";
static char actor_bloated[] = "it is bloated";
static char player_stuffed[] = "you are stuffed";
static char actor_stuffed[] = "it is stuffed";

int feed_actor(struct feeding_item far *item)
{
    struct feeding_actor far *actor;
    struct feeding_record far *hunger;
    struct feeding_effect_definition far *effect;

    actor = feeding_actor_groups[
        feeding_shared.map[item->row][item->column].actor_group];
    hunger = find_feeding_record(actor->effects, 0x59);
    effect = feeding_variant_groups[item->group][item->variant].effects;
    effect = effect + item->effect_index;
    hunger->amount += effect->hunger_change;

    if (feeding_shared.focus_actor == actor)
        show_feeding_message(player_less_hungry);
    else
        show_feeding_message(actor_less_hungry);

    if (hunger->amount > 600) {
        select_feeding_mode(17);
        if (feeding_shared.focus_actor == actor)
            show_feeding_message(player_chokes);
        else
            show_feeding_message(actor_chokes);

        if (random_feeding_below(10) < 4) {
            show_feeding_message(heimlich_message);
            handle_feeding_death(actor);
            return 1;
        }
        if (feeding_shared.focus_actor == actor)
            show_feeding_message(player_coughs);
        else
            show_feeding_message(actor_coughs);
    } else if (hunger->amount > 500) {
        if (feeding_shared.focus_actor == actor)
            show_feeding_message(player_bloated);
        else
            show_feeding_message(actor_bloated);

        if (find_feeding_record(actor->effects, 0x81) == 0)
            create_feeding_record(actor, 0x81, 0, 1, 0x3fe, 0x86);
        create_feeding_record(actor, 0x81, 0, 1, 0x418, 0);
    } else if (hunger->amount > 400) {
        if (feeding_shared.focus_actor == actor)
            show_feeding_message(player_stuffed);
        else
            show_feeding_message(actor_stuffed);
    }
    return 0;
}
