#include "gstate.h"
/* Actor death, map removal, corpse creation, and reference cleanup. */

/*
 * Partial view of the 28-byte creature stats block (recomp/NAMING.md);
 * only the experience total at +0x14 is used here.
 */
struct death_statistics {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[6];         /* +0x06: the six base stats */
    unsigned char to_hit;               /* +0x0c: seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d: eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
    unsigned char morale;               /* +0x12 */
    unsigned char mana;                 /* +0x13 */
    long experience;                    /* +0x14: experience total */
};

/* Full creature-record view (49 bytes; recomp/NAMING.md). */
struct death_actor {
    struct death_actor far *next;       /* +0x00 */
    struct death_actor far *previous;   /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    struct death_actor far *leader;     /* +0x0c: who it follows; null when it serves nobody */
    struct death_actor far *quarry;     /* +0x10: what it has fixed on */
    struct death_statistics far *statistics; /* +0x14: the stats block above */
    void far *inventory;                /* +0x18: pack chain, dropped on death */
    void far * far *equipment_slots;    /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x80 = no longer there */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f: chase-ladder rank */
    unsigned char modes;                /* +0x30: second flags byte */
};

/*
 * Creature view used while walking the creatures-alive chain: survivors'
 * leader (+0x0c) and quarry (+0x10) links back at the dead creature are
 * cleared here.
 */
struct living_creature {
    struct living_creature far *next;   /* +0x00 */
    struct living_creature far *previous; /* +0x04 */
    void far *effects;                  /* +0x08: the survivor's effect chain */
    struct death_actor far *leader;     /* +0x0c: cleared, and its bond effects stripped */
    struct death_actor far *quarry;     /* +0x10: merely cleared */
};

/*
 * Fifty-byte creature template (recomp/NAMING-catalog.md section 5);
 * only the modes byte at +0x21 is read here.
 */
struct death_definition {
    char far *name;                     /* +0x00: name list */
    void far *form_names;               /* +0x04: per-form name-index table */
    int hit_dice_count;                 /* +0x08 */
    int hit_dice_faces;                 /* +0x0a */
    int hit_dice_base;                  /* +0x0c */
    long experience;                    /* +0x0e */
    unsigned char glyph;                /* +0x12 */
    unsigned char armour;               /* +0x13 */
    unsigned char shield;               /* +0x14 */
    unsigned char base_level;           /* +0x15 */
    unsigned char pace;                 /* +0x16 */
    unsigned char strength;             /* +0x17 */
    unsigned char intelligence;         /* +0x18 */
    unsigned char agility;              /* +0x19 */
    unsigned char wisdom;               /* +0x1a */
    unsigned char constitution;         /* +0x1b */
    unsigned char sixth_stat;           /* +0x1c: sixth stat, identity undetermined */
    unsigned char to_hit;               /* +0x1d */
    unsigned char damage;               /* +0x1e */
    unsigned char armour_base;          /* +0x1f */
    unsigned char stealth_base;         /* +0x20 */
    unsigned char modes;                /* +0x21: bit 4 withholds random death loot */
    int first_grants;                   /* +0x22: grant-table flag words */
    int second_grants;                  /* +0x24 */
    int third_grants;                   /* +0x26 */
    int fourth_grants;                  /* +0x28 */
    int fifth_grants;                   /* +0x2a */
    int sixth_grants;                   /* +0x2c */
    int traits;                         /* +0x2e */
    int flags;                          /* +0x30 */
};

/* Twelve-byte bestiary kind entry (nd004+0x3144). */
struct death_definition_group {
    struct death_definition far *definitions; /* +0x00: the kind's templates */
    int template_count;                 /* +0x04 */
    unsigned char undecoded_a[6];       /* +0x06: not yet decoded */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.
 */
struct death_shared_state {
    unsigned char dgroup_prefix[10];    /* DGROUP starts ten bytes before its first C object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[10];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char undecoded_a[0x28];    /* +0x38: not yet decoded */
    unsigned char output_glyph;         /* +0x60: one-character string glyphs are drawn through */
    unsigned char undecoded_b[0x0b];    /* +0x61: not yet decoded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char undecoded_c[0x92];    /* +0x6e: message and glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte squares */
    unsigned char undecoded_d[4];       /* +0x10c: not yet decoded */
    void far *wipe_image;               /* +0x110: saved square image */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    unsigned char undecoded_e[6];       /* +0x118: not yet decoded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    unsigned char undecoded_f[7];       /* +0x122: not yet decoded */
    int shown_top;                      /* +0x129: last-drawn corner */
    int shown_left;                     /* +0x12b */
    unsigned char undecoded_g[4];       /* +0x12d: not yet decoded */
    void far *holders;                  /* +0x131: event queue / holder list head */
    struct death_actor far *acting_creature; /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen;                   /* +0x13b: glyph+attribute cell grid */
    struct living_creature far *creatures_alive; /* +0x13f: head of the creature chain */
    struct death_actor far *hero;       /* +0x143: the hero */
};

#define death_shared \
    (*(struct death_shared_state far *)QMAJIK_GAME_DATA_BASE)
/* These two tables are populated by the recovered game-data initializer. */
#ifdef QMAJIK_NATIVE_DATA_C0F48
#define death_definition_groups (*(struct death_definition_group near (*)[1])((unsigned char near *)&nd004 + 12612))
#define death_phrases (*(char far * near (*)[7])((unsigned char near *)&nd004 + 13714))
#else
struct death_definition_group death_definition_groups[1];
char far *death_phrases[7];
#endif
extern char far shared_message_buffer[];
#define death_message_buffer shared_message_buffer

extern int write_message_line(char far *message);
extern int play_sound_effect(int effect);
extern int read_key_code(void);
extern void draw_six_line_panel(void);
extern void draw_energy_points(struct death_actor far *actor);
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void refresh_death_actor(struct death_actor far *actor);
#endif
extern char far *strcpy(char far *destination, char far *source);
extern char far *strcat(char far *destination, char far *source);
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern char far *death_actor_name(struct death_actor far *actor);
#endif
extern int random_below(int limit);
extern long find_visible_actor();
extern void detach_death_actor(struct death_actor far *actor);
extern void add_object_chain_to_cell(int row, int column, void far *object);
extern int create_random_records();
extern void far *create_generated_actor();
/* Fills the prepare_record slots: kind to +0x08, strength to +0x10,
   magnitude to +0x12, tag to +0x0e, handler to +0x0a. */
extern void add_actor_record(void far *record, int kind,
                                   int strength, int magnitude,
                                   int tag, int handler);
extern int place_map_object();
extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();
extern int purge_actor_effect_95();
extern int update_cell_object_at();

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define dead_player_message ((char near *)&nd004 + 17272)
#define escape_key_message ((char near *)&nd004 + 17309)
#define pet_death_message ((char near *)&nd004 + 17327)
#define death_prefix ((char near *)&nd004 + 17356)
#define missing_record_message ((char near *)&nd004 + 17361)
#else
static char dead_player_message[] =
    "you are dead, hit <esc> to exit game";
static char escape_key_message[] = "press escape key!";
static char pet_death_message[] = "some way to treat your pets!";
static char death_prefix[] = "The ";
static char missing_record_message[] = "km1";
#endif

/* Kills a creature.  The hero's death loops on escape; a leaderless kill
   pays its experience to the hero; the death of a pet (a creature with a
   leader) only draws a scolding.  The victim's pack and equipment drop on
   its square (an item filling two slots is cleared from its twin), loot
   may spawn unless the template's modes bit 4 withholds it, and on a
   7-in-20 roll a corpse item is left carrying a kind-0x8d record with the
   victim's kind and variant (format_corpse_name reads it back).  Every
   survivor that had the victim as leader or quarry is unlinked, the
   leader bonds (effect kinds 0x58, 0x59, 0x81) are stripped, the victim's
   name slot (effect kind 0x95) is released, and the square is redrawn.
   Returns the corpse, if one was made. */
void far *destroy_actor(struct death_actor far *actor)
{
    void far *result;
    void far * far *slot;
    struct living_creature far *survivor;
    void far *effect;
    struct death_definition far *definition;
    register int index;

    if ((actor->state_flags & 0x80) != 0)
        return 0;

    if (death_shared.hero == actor) {
        write_message_line(dead_player_message);
        play_sound_effect(20);
        while (read_key_code() != 0x1b)
            write_message_line(escape_key_message);
        draw_six_line_panel();
    }

    if (death_shared.acting_creature == death_shared.hero &&
        actor->leader == 0) {
        death_shared.acting_creature->statistics->experience +=
            actor->statistics->experience;
        draw_energy_points(death_shared.acting_creature);
        refresh_death_actor(death_shared.acting_creature);
    }

    if (death_shared.acting_creature == death_shared.hero &&
        actor->leader != 0)
        write_message_line(pet_death_message);

    strcpy(death_message_buffer, death_prefix);
    strcat(death_message_buffer, death_actor_name(actor));
    index = random_below(7) - 1;
    strcat(death_message_buffer, death_phrases[index]);
    if (find_visible_actor(death_shared.hero->row,
                           death_shared.hero->column,
                           actor->row, actor->column) != 0)
        write_message_line(death_message_buffer);

    draw_energy_points(death_shared.hero);

    /* Kind 0 variant 0x11 is the creature create_level_cell_entity
       plants; its death clears mode bit 4 on the hero. */
    if (actor->kind_index == 0 && actor->variant == 0x11)
        death_shared.hero->modes &= 0xfb;

    if (actor->inventory != 0) {
        add_object_chain_to_cell(actor->row, actor->column,
                            actor->inventory);
        actor->inventory = 0;
    }

    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (index = 0; index < 16; ++index) {
            result = *slot;
            if (result != 0) {
                if (index == 0 && actor->equipment_slots[1] == result)
                    actor->equipment_slots[1] = 0;
                if (index == 1 && actor->equipment_slots[2] == result)
                    actor->equipment_slots[2] = 0;
                add_object_chain_to_cell(actor->row, actor->column, result);
                *slot = 0;
            }
            ++slot;
        }
    }

    definition = death_definition_groups[actor->kind_index].definitions;
    if ((definition[actor->variant].modes & 4) == 0)
        create_random_records(actor->level, actor->level / 9 + 1,
                             actor->row, actor->column);

    result = 0;
    if (random_below(20) < 8) {
        result = create_generated_actor(0, 0, 0, actor->level, 0, -1);
        if (result != 0) {
            add_actor_record(result, 0x8d,
                                   actor->kind_index, actor->variant, 0, 0);
            place_map_object(actor->row, actor->column, result);
        }
    }

    survivor = death_shared.creatures_alive;
    while (survivor != 0) {
        if (survivor->quarry == actor)
            survivor->quarry = 0;
        if (survivor->leader == actor) {
            survivor->leader = 0;
            effect = find_record_by_key_8(survivor->effects, 0x58);
            if (effect != 0)
                remove_actor_effect_chain(survivor, effect);
            else
                write_message_line(missing_record_message);

            effect = find_record_by_key_8(survivor->effects, 0x59);
            if (effect != 0)
                remove_actor_effect_chain(survivor, effect);

            effect = find_record_by_key_8(survivor->effects, 0x81);
            if (effect != 0)
                remove_actor_effect_chain(survivor, effect);
        }
        survivor = survivor->next;
    }

    purge_actor_effect_95(actor);
    update_cell_object_at(actor->row, actor->column);
    return result;
}
