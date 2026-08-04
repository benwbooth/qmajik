#include "gstate.h"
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

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
#define feeding_shared \
    (*(struct feeding_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define feeding_actor_groups \
    (*(struct feeding_actor far * far * far *)(&actor_detach_error + 4U))
#define feeding_variant_groups \
    ((struct feeding_variant far * far *)(&nd003a + 16765U))
extern void far *find_record_by_key_8();
extern int write_message_line(char far *message);
extern int play_sound_effect(int mode);
extern int random_below(int limit);
extern int destroy_actor();
extern void far *create_at_head_8();

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define player_less_hungry ((char near *)&nd007 + 179)
#define actor_less_hungry ((char near *)&nd007 + 199)
#define player_chokes ((char near *)&nd007 + 217)
#define actor_chokes ((char near *)&nd007 + 242)
#define heimlich_message ((char near *)&nd007 + 266)
#define player_coughs ((char near *)&nd007 + 285)
#define actor_coughs ((char near *)&nd007 + 307)
#define player_bloated ((char near *)&nd007 + 329)
#define actor_bloated ((char near *)&nd007 + 366)
#define player_stuffed ((char near *)&nd007 + 380)
#define actor_stuffed ((char near *)&nd007 + 396)
#else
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
#endif

int feed_actor(struct feeding_item far *item)
{
    struct feeding_actor far *actor;
    struct feeding_record far *hunger;
    struct feeding_effect_definition far *effect;

    actor = feeding_actor_groups[
        feeding_shared.map[item->row][item->column].actor_group];
    hunger = find_record_by_key_8(actor->effects, 0x59);
    effect = feeding_variant_groups[item->group][item->variant].effects;
    effect = effect + item->effect_index;
    hunger->amount += effect->hunger_change;

    if (feeding_shared.focus_actor == actor)
        write_message_line(player_less_hungry);
    else
        write_message_line(actor_less_hungry);

    if (hunger->amount > 600) {
        play_sound_effect(17);
        if (feeding_shared.focus_actor == actor)
            write_message_line(player_chokes);
        else
            write_message_line(actor_chokes);

        if (random_below(10) < 4) {
            write_message_line(heimlich_message);
            destroy_actor(actor);
            return 1;
        }
        if (feeding_shared.focus_actor == actor)
            write_message_line(player_coughs);
        else
            write_message_line(actor_coughs);
    } else if (hunger->amount > 500) {
        if (feeding_shared.focus_actor == actor)
            write_message_line(player_bloated);
        else
            write_message_line(actor_bloated);

        if (find_record_by_key_8(actor->effects, 0x81) == 0)
            create_at_head_8(actor, 0x81, 0, 1, 0x3fe, 0x86);
        create_at_head_8(actor, 0x81, 0, 1, 0x418, 0);
    } else if (hunger->amount > 400) {
        if (feeding_shared.focus_actor == actor)
            write_message_line(player_stuffed);
        else
            write_message_line(actor_stuffed);
    }
    return 0;
}
