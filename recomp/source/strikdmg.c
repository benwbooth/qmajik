#include "gstate.h"
/* Definition-driven strike damage and actor cleanup recovered from MAJIK.EXE. */

/* Effect record, chain link only. */
struct strike_record {
    struct strike_record far *next;
};

/* Creature stats block (28 bytes at creature+0x14, see recomp/NAMING.md). */
struct strike_statistics {
    unsigned char stat_copy[6];           /* +0x00 working copies of the six stats */
    unsigned char stats_base[6];          /* +0x06 the six base stats */
    unsigned char to_hit_stat;            /* +0x0c the seventh stat (to-hit) */
    unsigned char damage_stat;            /* +0x0d the eighth stat (damage) */
    int maximum_health;                   /* +0x0e maximum hit points */
    int health;                           /* +0x10 current hit points */
};

/* Item record carried in the pack. */
struct strike_item {
    struct strike_item far *next;         /* +0x00 chain link */
    struct strike_item far *previous;     /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f */
    unsigned int flags;                   /* +0x10 item flags */
    unsigned char type;                   /* +0x12 kind within the class table */
    unsigned char group;                  /* +0x13 which class table */
};

/* Creature record (partial view, see recomp/NAMING.md). */
struct strike_actor {
    struct strike_actor far *next;        /* +0x00 chain link */
    struct strike_actor far *previous;    /* +0x04 backward link */
    struct strike_record far *records;    /* +0x08 the creature's effect chain */
    struct strike_actor far *owner;       /* +0x0c */
    struct strike_actor far *target;      /* +0x10 what it has fixed on */
    struct strike_statistics far *statistics; /* +0x14 stats block */
    struct strike_item far *inventory;    /* +0x18 carried-item list */
    void far *slots;                      /* +0x1c equipment-slot pointers */
    char before_stored_moves[4];          /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                     /* +0x24 banked turn credit */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d 0x02 = asleep */
};

/* The striking effect record; its kind word indexes the definitions. */
struct strike_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low 15 bits index the definitions */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Master variant table entry (33 bytes, table at image 0x4CA50). */
struct strike_definition {
    char before_glyph[4];                 /* +0x00 leading bytes, unread here */
    unsigned char glyph;                  /* +0x04 display glyph */
    char far *name;                       /* +0x05 the strike's name */
    unsigned int flags;                   /* +0x09 behaviour flags */
    unsigned int strength;                /* +0x0b */
    unsigned int handler;                 /* +0x0d handler number */
    unsigned int map_object_handler;      /* +0x0f run while lying on the map */
    unsigned int actor_handler;           /* +0x11 run while on a creature */
    unsigned int direct_handler;          /* +0x13 always run */
    int resistance_kind;                  /* +0x15 effect kind the victim resists with */
    unsigned int clear_mask;              /* +0x17 state bits its expiry clears */
    int roll_bonus;                       /* +0x19 flat bonus on the damage roll */
    char far *description;                /* +0x1b condition text */
    unsigned int record_handler;          /* +0x1f handler stored into created records */
};

/* Kind entry (11 bytes) inside a class table; the variants pointer is
   compared by address to spot burnable and burstable kinds. */
struct strike_item_definition {
    unsigned char glyph;                  /* +0x00 the kind's ground glyph */
    char far *kind_name;                  /* +0x01 the kind's name */
    char far *variants;                   /* +0x05 the kind's variant table */
    unsigned int rank_flags;              /* +0x09 */
};

struct strike_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct strike_display_cell strike_display_row[50];

/* Game-state block view (DGROUP, flat 0x40570). */
struct strike_shared_state {
    char before_current[0x135];           /* view metrics, tables, pointers — unread here */
    struct strike_actor far *current_actor; /* +0x135 the creature currently acting */
    int message_line;                     /* +0x139 which message line is next */
    strike_display_row far *display_map;  /* +0x13b screen/terrain grid pointer */
    void far *creatures;                  /* +0x13f head of the creature list */
    struct strike_actor far *player_actor;/* +0x143 the hero pointer */
};

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#define strike_shared \
    (*(struct strike_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define strike_definitions \
    ((struct strike_definition far *)(&master_variant_table_end - 4257U))
#define strike_item_groups \
    ((struct strike_item_definition far * far *)(&nd003a + 16765U))
#define burnable_kind_variants ((char far *)(&nd003a + 9846U))
#define burstable_kind_variants ((char far *)(&nd003a + 10869U))
#else
extern struct strike_shared_state strike_shared;
extern struct strike_definition far strike_definitions[];
extern struct strike_item_definition far *strike_item_groups[];
extern char far burnable_kind_variants[];
extern char far burstable_kind_variants[];
#endif
#ifndef strike_message_buffer
extern char far strike_message_buffer[];
#endif
extern int count_effect_amount();
extern int roll_dice_total();
extern int draw_hit_points();
#ifdef QMAJIK_STRIKE_ITEM_TRANSLATION_UNIT
#define unlink_strike_item(actor, item, status)                         \
    unlink_inventory_node((struct inventory_owner far *)(actor),        \
                          (struct inventory_node far *)(item), (status))
#else
extern int unlink_strike_item(struct strike_actor far *actor,
                              struct strike_item far *item,
                              char far *status_text);
#endif
extern int visible_actor_reaction();

static char strike_message_prefix[] = "a";
static char strike_player_suffix[] = " hits you!";
static char strike_observer_separator[] = " hits the ";
#ifndef strike_message_suffix
static char strike_message_suffix[] = "!";
#endif
#ifndef strike_observer_prefix
static char strike_observer_prefix[] = "the ";
#endif
static char strike_player_resisted[] = "you resist the effect!";
static char strike_observer_resisted[] = " resists the effect!";
static char burned_item_status[] = "burned";
static char burst_item_status[] = "burst";
static char strike_wake_message[] = "it wakes up....";

/* Resolve an elemental strike on a creature: report the hit (sound 15)
   when the hero is the victim or can see it, turn a struck bystander
   against an acting hero, then roll damage — d(amount/7+1) plus the
   definition's bonus plus two — cut by the victim's resistance_kind
   effects (tripled for non-heroes, capped at 90%).  A struck hero may
   have a burnable pack item burned (definitions 0x26/0x4f/0x12/0x38/
   0x3e) or a burstable one burst (0x51/0x14/0x37/0x3d), each 34% per
   candidate.  Victims below zero hits die; sleepers wake; any kind-0x1a
   record is cleared. */
int resolve_strike_damage(struct strike_actor far *actor,
                          struct strike_source far *source)
{
    struct strike_record far *record;
    struct strike_item far *item;
    int resistance;
    register unsigned int definition;
    register int damage;

    definition = source->definition & 0x7fff;
    strike_shared.display_map[actor->row][actor->column].flags |= 1;

    if (strike_shared.player_actor == actor) {
        play_sound_effect(15);
        strcpy(strike_message_buffer, strike_message_prefix);
        strcat(strike_message_buffer,
               strike_definitions[definition].name);
        strcat(strike_message_buffer, strike_player_suffix);
        write_message_line(strike_message_buffer);
        goto strike_message_done;
    }
    if (find_visible_actor(
                   strike_shared.player_actor->row,
                   strike_shared.player_actor->column,
                   actor->row, actor->column) != 0) {
        play_sound_effect(15);
        strcpy(strike_message_buffer, strike_message_prefix);
        strcat(strike_message_buffer,
               strike_definitions[definition].name);
        strcat(strike_message_buffer, strike_observer_separator);
        strcat(strike_message_buffer, describe_related_owner(actor));
        strcat(strike_message_buffer, strike_message_suffix);
        write_message_line(strike_message_buffer);
    }

    if (strike_shared.current_actor != actor && actor->owner == 0 &&
        strike_shared.current_actor == strike_shared.player_actor)
        actor->target = strike_shared.current_actor;

strike_message_done:
    resistance = count_effect_amount(
        actor, strike_definitions[definition].resistance_kind);
    if (strike_shared.player_actor != actor)
        resistance = resistance * 3;
    resistance = resistance > 90 ? 90 : resistance;

    damage = roll_dice_total(
        1, source->amount / 7 + 1,
        strike_definitions[definition].roll_bonus);
    damage += 2;
    damage -= (damage * resistance) / 100;
    damage = damage < 0 ? 0 : damage;

    if (damage == 0) {
        if (strike_shared.player_actor == actor) {
            write_message_line(strike_player_resisted);
        } else if (find_visible_actor(
                       strike_shared.player_actor->row,
                       strike_shared.player_actor->column,
                       actor->row, actor->column) != 0) {
            strcpy(strike_message_buffer, strike_observer_prefix);
            strcat(strike_message_buffer, describe_related_owner(actor));
            strcat(strike_message_buffer, strike_observer_resisted);
            write_message_line(strike_message_buffer);
        }
    }

    actor->statistics->health -= damage;
    if (strike_shared.player_actor == actor)
        draw_hit_points(actor);

    if (strike_shared.player_actor == actor) {
        if ((definition == 0x26 || definition == 0x4f ||
             definition == 0x12 || definition == 0x38 ||
             definition == 0x3e) &&
            random_below(100) < source->amount) {
            item = actor->inventory;
            while (item != 0) {
                if (strike_item_groups[item->group][item->type].variants ==
                        burnable_kind_variants &&
                    random_below(100) < 34) {
                    unlink_strike_item(actor, item, burned_item_status);
                    break;
                }
                item = item->next;
            }
        }

        if ((definition == 0x51 || definition == 0x14 ||
             definition == 0x37 || definition == 0x3d) &&
            random_below(100) < source->amount) {
            item = actor->inventory;
            while (item != 0) {
                if (strike_item_groups[item->group][item->type].variants ==
                        burstable_kind_variants &&
                    random_below(100) < 34) {
                    unlink_strike_item(actor, item, burst_item_status);
                    break;
                }
                item = item->next;
            }
        }
    }

    if (actor->statistics->health < 0) {
        destroy_actor(actor);
        return 1;
    }

    if ((actor->state_flags & 2) != 0) {
        set_record_state(actor, 1);
        if (find_visible_actor(
                strike_shared.player_actor->row,
                strike_shared.player_actor->column,
                actor->row, actor->column) != 0)
            write_message_line(strike_wake_message);
    }

    visible_actor_reaction(actor);
    if ((record = find_record_by_kind(actor->records, 0x1a)) != 0)
        detach_and_free_effect(actor, record);
    return 0;
}

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#undef burstable_kind_variants
#undef burnable_kind_variants
#undef strike_item_groups
#undef strike_definitions
#undef strike_shared
#endif
