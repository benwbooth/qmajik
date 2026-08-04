#include "gstate.h"
/* Thrown-item impact, damage, messaging, and breakage handling,
   recovered from MAJIK.EXE. */

/* Pool record header (recomp/NAMING.md); walked by kind here. */
struct impact_record {
    struct impact_record far *next;
    struct impact_record far *previous; /* +0x04 */
    unsigned int kind;          /* +0x08: 0x1a on the effect stripped by a hit */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int magnitude;              /* +0x12 */
};

/* Stats block at creature+0x14 (catalog 4). */
struct impact_statistics {
    unsigned char stat_copy[6]; /* +0x00: working copies of the six stats */
    unsigned char strength;     /* +0x06 */
    unsigned char dexterity;    /* +0x07 */
    unsigned char constitution; /* +0x08 */
    unsigned char intelligence; /* +0x09 */
    unsigned char wisdom;       /* +0x0a */
    unsigned char charisma;     /* +0x0b */
    unsigned char to_hit;       /* +0x0c */
    unsigned char to_damage;    /* +0x0d */
    int maximum_hit_points;     /* +0x0e */
    int hit_points;             /* +0x10: the impact damage lands here */
    unsigned char morale;       /* +0x12 */
    unsigned char mana;         /* +0x13 */
    long experience;            /* +0x14 */
    unsigned char pace_now;     /* +0x18 */
    unsigned char pace;         /* +0x19 */
    unsigned char stealth;      /* +0x1a */
    unsigned char armour_base;  /* +0x1b: soaks damage via the 0x40a armour total */
};

/* Creature record (catalog 3). */
struct impact_actor {
    struct impact_actor far *next;      /* +0x00 */
    struct impact_actor far *previous;  /* +0x04 */
    struct impact_record far *effects;  /* +0x08: its effect chain */
    struct impact_actor far *owner;     /* +0x0c: master when tame, else null */
    struct impact_actor far *target;    /* +0x10: quarry - what it has fixed on */
    struct impact_statistics far *stats; /* +0x14 */
    void far *pack;                     /* +0x18: pack chain */
    void far *hands;                    /* +0x1c: equipment-slot pointers */
    void far *pending_cast;             /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 1 hunting, 2 asleep, 4 casting,
                                           0x80 no longer there */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: bit 0 (never notices) cleared on a hit */
};

/* Item record (recomp/NAMING.md item family). */
struct impact_item {
    struct impact_item far *next;       /* +0x00 */
    struct impact_item far *previous;   /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char size;                 /* +0x0b: the catalog's appearance byte;
                                           dice-less damage is size/7+1 and only
                                           sizes under 20 break on landing */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10: exactly 0x80 spares it from shattering */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
    struct impact_record far *effects;  /* +0x14: the item's effect chain */
};

/* 33-byte variant descriptor (catalog 7) with the throw-damage dice
   at +0x0a and the flag word at +0x1f (0x100: roll the dice). */
struct impact_variant_definition {
    char undecoded_head[4];     /* +0x00 */
    int armour_count;           /* +0x04: armour dice (catalog 7) */
    int armour_faces;           /* +0x06 */
    int armour_base;            /* +0x08 */
    int dice_count;             /* +0x0a: throw-damage dice */
    int dice_sides;             /* +0x0c */
    int dice_base;              /* +0x0e */
    char undecoded[2];          /* +0x10 */
    unsigned char rank;         /* +0x12 */
    unsigned char grade;        /* +0x13 */
    unsigned char appearance;   /* +0x14 */
    void far *enchantments;     /* +0x15 */
    void far *properties;       /* +0x19 */
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct impact_item_definition {
    char undecoded[5];
    struct impact_variant_definition far *variants; /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

/* Game-state block at DS 4057 (catalog 11). */
struct impact_shared_state {
    char state_before_acting[0x135];    /* game-state head, grid pointer,
                                           view corner, clock, events */
    struct impact_actor far *acting_creature; /* +0x135: whose turn is running (0x4_06A5) */
    char message_and_display[0x0a];     /* +0x139 message line, screen and
                                           creature pointers */
    struct impact_actor far *hero;      /* +0x143: the hero pointer (0x4_06B3) */
};

extern unsigned char nd003a;
extern char far shared_message_buffer[];
#define impact_shared \
    (*(struct impact_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define impact_definition_groups \
    ((struct impact_item_definition far * far *) \
         (&nd003a + 16765U))
#define impact_message_buffer shared_message_buffer

extern int play_sound_effect(int effect);
extern long find_visible_actor(int first_row, int first_column, int second_row, int second_column);
extern char far *format_item_display_name(void far *item);
extern char far *describe_related_owner(void far *actor);
extern int sprintf(char far *destination, char far *format, ...);
extern int strcat(char far *destination, char far *source);
extern int write_message_line(char far *message);
extern int place_map_object();
extern void far *find_record_by_key_8(void far *records, int kind);
extern void remove_actor_effect_chain(struct impact_actor far *actor,
                                 struct impact_record far *record);
extern int add_random_rolls(int base, int count, int sides);
extern int visit_action_nodes(void far *records, int kind, void far *owner);
extern void far *find_record_by_key_14();
extern int intercept_damage_with_shield();
extern int total_actor_effect(void far *actor, int kind, int value);
extern int apply_material_reaction(struct impact_actor far *actor,
                                struct impact_item far *item, int amount);
extern int path_reaches_coordinate(void far *actor, int row, int column);
extern int select_record_mode(void far *record, int mode);
extern void far *destroy_actor(void far *actor);
extern int random_below(int limit);
extern void far *remove_actor_record(void far *actor, void far *source);

#ifdef QMAJIK_NATIVE_DATA_C172
#define other_actor_impact_format ((char near *)&nd006 + 2503)
#define player_impact_format ((char near *)&nd006 + 2519)
#define shattered_impact_message ((char near *)&nd006 + 2534)
#define interrupted_impact_message ((char near *)&nd006 + 2549)
#define waking_impact_format ((char near *)&nd006 + 2574)
#define waking_impact_suffix ((char near *)&nd006 + 2581)
#else
static char other_actor_impact_format[] = "the%s hits the ";
static char player_impact_format[] = "the%s hits you";
static char shattered_impact_message[] = "it shatters!!!";
static char interrupted_impact_message[] = "the spell is interrupted";
static char waking_impact_format[] = "the %s";
static char waking_impact_suffix[] = " wakes up";
#endif

/* Land a flying item on the actor's square. The victim rounds on the
   thrower (and stops never-noticing); a visible hit is announced. The
   item settles on the map and, unless flag-word 0x80 protects it, may
   shatter (11-in-20 with a 0x41c handler present) instead of hurting.
   Damage is the descriptor's dice under flag 0x100, else size/7+1,
   then runs the shield, the 0x40a armour percentage and the material
   reaction before landing on hit points. A hit interrupts the hero's
   casting, wakes a sleeper, can kill, and a small (size under 20)
   item breaks 3-in-10. */
int resolve_item_impact(struct impact_actor far *actor,
                        struct impact_item far *item)
{
    struct impact_variant_definition far *definition;
    struct impact_variant_definition far *variants;
    struct impact_record far *record;
    register int amount;
    register int armour;     /* percent of the damage soaked */

    if ((impact_shared.hero != actor &&
         (impact_shared.acting_creature == impact_shared.hero ||
          impact_shared.acting_creature->owner != 0)) ||
        (impact_shared.acting_creature->owner != 0 && actor->owner == 0)) {
        actor->target = impact_shared.acting_creature;
        actor->modes &= 0xfe;
    }

    play_sound_effect(3);
    if (find_visible_actor(impact_shared.hero->row,
                                impact_shared.hero->column,
                                actor->row, actor->column) != 0) {
        if (impact_shared.hero != actor) {
            sprintf(impact_message_buffer,
                                  other_actor_impact_format,
                                  format_item_display_name(item));
            strcat(impact_message_buffer,
                                  describe_related_owner(actor));
        } else {
            sprintf(impact_message_buffer,
                                  player_impact_format,
                                  format_item_display_name(item));
        }
        write_message_line(impact_message_buffer);
    }

    place_map_object(actor->row, actor->column, item);
    if ((actor->state_flags & 0x80) != 0)
        return 1;

    if ((record = find_record_by_key_8(actor->effects, 0x1a)) != 0)
        remove_actor_effect_chain(actor, record);

    amount = 0;
    variants = impact_definition_groups[item->item_class][item->kind].variants;
    definition = &variants[item->variant];
    if ((definition->flags & 0x100) != 0) {
        amount += add_random_rolls(definition->dice_base,
                                    definition->dice_count,
                                    definition->dice_sides);
    } else {
        amount = item->size / 7 + 1;
    }

    visit_action_nodes(item->effects, 0x402, actor);
    if (item->flags != 0x80 && random_below(20) < 11 &&
        find_record_by_key_14(item->effects, 0x41c) != 0) {
        if (path_reaches_coordinate(impact_shared.hero,
                                       actor->row, actor->column) != 0)
            write_message_line(shattered_impact_message);
        play_sound_effect(4);
        visit_action_nodes(item->effects, 0x41c, item);
        goto damage_item;
    }

    amount = intercept_damage_with_shield(actor, amount);
    armour = total_actor_effect(actor, 0x40a,
                                   actor->stats->armour_base);
    amount = amount - (amount * armour) / 100;
    amount = apply_material_reaction(actor, item, amount);
    actor->stats->hit_points -= amount;

    if ((actor->state_flags & 0x80) == 0 && (actor->state_flags & 1) == 0) {
        if (impact_shared.hero == actor) {
            if ((actor->state_flags & 4) != 0) {
                write_message_line(interrupted_impact_message);
                select_record_mode(actor, 1);
            }
        } else if ((actor->state_flags & 2) != 0) {
            sprintf(impact_message_buffer,
                                  waking_impact_format,
                                  describe_related_owner(actor));
            strcat(impact_message_buffer,
                                  waking_impact_suffix);
            write_message_line(impact_message_buffer);
            select_record_mode(actor, 1);
        }
    }

    if ((actor->state_flags & 0x80) == 0 && actor->stats->hit_points < 0)
        destroy_actor(actor);

    if (random_below(10) < 3 && item->size < 20 &&
        item->flags != 0x80) {
damage_item:
        remove_actor_record(item, 1L);
    }
    return 1;
}

#undef impact_message_buffer
#undef impact_definition_groups
#undef impact_shared
