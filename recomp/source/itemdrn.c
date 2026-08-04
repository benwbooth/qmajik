#include "gstate.h"
/* Holy/unholy aura vitality drain recovered from MAJIK.EXE. */

/* Stats-block view (catalog 4). */
struct actor_status {
    char stat_copies[6];            /* +0x00 working copies of the six stats */
    char stats_base[6];             /* +0x06 the six base stats */
    char to_hit;                    /* +0x0c */
    char damage;                    /* +0x0d */
    int maximum_hit_points;         /* +0x0e */
    int hit_points;                 /* +0x10 current hit points */
};

/* Creature record view (catalog 3). */
struct item_drain_actor {
    struct item_drain_actor far *next;
    struct item_drain_actor far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
    void far *owner;                /* +0x0c */
    void far *quarry;               /* +0x10 */
    struct actor_status far *stats; /* +0x14 */
};

struct item_drain_effect {
    struct item_drain_effect far *next;
    struct item_drain_effect far *previous;
    int kind;                       /* +0x08 selects which aura is sought */
};

/* Game-state view (catalog 11). */
struct item_drain_shared_state {
    char game_state_head[0x135];
    struct item_drain_actor far *acting_creature;  /* +0x135 */
    int message_line;                              /* +0x139 */
    void far *screen_cells;                        /* +0x13b */
    void far *creature_list;                       /* +0x13f */
    struct item_drain_actor far *hero;             /* +0x143 the hero pointer */
};

#define item_drain_shared \
    (*(struct item_drain_shared_state *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define shared_message_buffer shared_message_buffer
extern void far *find_record_by_key_8(void far *records, int kind);
extern int strcat();

char item_drain_prefix[] = "the monster screams in rage at the ";
char item_drain_first[] = "holyness";
char item_drain_second[] = "unholyness";
char item_drain_death[] = "it is banished!";

/* Drain a creature bearing a holy (kind 0x7d, sought when the effect's
   kind is 0x3e) or unholy (kind 0xa4) aura effect: it loses a sixth of
   its hit points plus one and is banished below zero; the scream is
   reported only when the hero is the acting creature. */
int apply_item_vitality_drain(struct item_drain_actor far *actor,
                              struct item_drain_effect far *effect)
{
    register int aura_kind;

    if (effect->kind == 0x3e)
        aura_kind = 0x7d;
    else
        aura_kind = 0xa4;

    if (find_record_by_key_8(actor->effects, aura_kind) != 0) {
        if (item_drain_shared.acting_creature == item_drain_shared.hero) {
            sprintf(shared_message_buffer, item_drain_prefix);
            if (aura_kind == 0x7d)
                strcat(shared_message_buffer, item_drain_first);
            else
                strcat(shared_message_buffer, item_drain_second);
            write_message_line(shared_message_buffer);
        }
        actor->stats->hit_points -= actor->stats->hit_points / 6 + 1;
        if (actor->stats->hit_points < 0) {
            write_message_line(item_drain_death);
            destroy_actor(actor);
            return 1;
        }
    }
    return 0;
}
